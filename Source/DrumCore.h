// DrumCore.h — standard-name resolution for Midi Detour.
// Plain C++17, no JUCE, so it can be unit-tested anywhere.
// Mirrors section 2 of drum-names-spec.md and resolveStd() in the Drum Name Assistant.
#pragma once
#include <algorithm>
#include <array>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace dc
{
struct Art  { std::string id, name; std::vector<std::string> fb; };
struct Part { std::string id, name, group; std::vector<std::string> fb; std::vector<Art> arts; };
struct Row  { int note = 0; std::string name, std; bool main = false; };
struct Kit  { std::string id, name, vendor; std::vector<Row> rows; };

struct Project
{
    std::vector<Part> parts;
    std::vector<Kit> kits;
    // "<srcKitId>><tgtKitId>" -> standard ID -> target standard ID, or "-" for silent
    std::map<std::string, std::map<std::string, std::string>> ovr;
    std::string src, tgt;

    const Part* part (const std::string& id) const
    {
        for (auto& p : parts) if (p.id == id) return &p;
        return nullptr;
    }
    const Kit* kit (const std::string& id) const
    {
        for (auto& k : kits) if (k.id == id) return &k;
        return nullptr;
    }
    int kitIndex (const std::string& id) const
    {
        for (size_t i = 0; i < kits.size(); ++i) if (kits[i].id == id) return (int) i;
        return -1;
    }
    std::vector<std::string> groups() const
    {
        std::vector<std::string> g;
        for (auto& p : parts)
            if (std::find (g.begin(), g.end(), p.group) == g.end()) g.push_back (p.group);
        return g;
    }
};

enum class How { exact, fallback, chosen, silent, none };

inline const char* howName (How h)
{
    switch (h)
    {
        case How::exact:    return "exact";
        case How::fallback: return "fallback";
        case How::chosen:   return "chosen";
        case How::silent:   return "silent";
        default:            return "none";
    }
}

struct Resolved { std::string to; How how = How::none; };

template <typename Next>
std::vector<std::string> bfs (const std::string& start, Next next)
{
    std::vector<std::string> out;
    std::set<std::string> seen { start };
    std::deque<std::string> q { start };
    while (! q.empty())
    {
        auto x = q.front(); q.pop_front();
        out.push_back (x);
        for (auto& y : next (x))
            if (seen.insert (y).second) q.push_back (y);
    }
    return out;
}

inline std::set<std::string> namesIn (const Kit& k)
{
    std::set<std::string> s;
    for (auto& r : k.rows) if (! r.std.empty()) s.insert (r.std);
    return s;
}

// Steps 1-3 of the spec: exact, then same drum other articulations, then fallback drums.
inline Resolved resolveStd (const Project& pr, const std::string& id, const std::set<std::string>& has)
{
    if (has.count (id)) return { id, How::exact };
    auto c = id.find (':');
    if (c == std::string::npos) return {};
    auto pi = id.substr (0, c), ai = id.substr (c + 1);
    auto* P = pr.part (pi);
    if (P == nullptr) return {};

    static const std::vector<std::string> empty;
    auto partFb = [&] (const std::string& x) -> const std::vector<std::string>& {
        auto* p = pr.part (x); return p ? p->fb : empty; };

    for (auto& q : bfs (pi, partFb))
    {
        auto* Q = pr.part (q);
        if (Q == nullptr) continue;
        bool qHas = std::any_of (Q->arts.begin(), Q->arts.end(), [&] (const Art& a) { return a.id == ai; });
        const Part* def = qHas ? Q : P;
        auto artFb = [&] (const std::string& y) -> const std::vector<std::string>& {
            for (auto& a : def->arts) if (a.id == y) return a.fb;
            return empty; };
        for (auto& x : bfs (ai, artFb))
        {
            auto cand = q + ":" + x;
            if (cand != id && has.count (cand)) return { cand, How::fallback };
        }
    }
    return {};
}

// Step 4: user override from the merge plan beats everything.
inline Resolved resolveWithOverride (const Project& pr, const Kit& src, const Kit& tgt,
                                     const std::string& id, const std::set<std::string>& has)
{
    auto it = pr.ovr.find (src.id + ">" + tgt.id);
    if (it != pr.ovr.end())
    {
        auto o = it->second.find (id);
        if (o != it->second.end())
        {
            if (o->second == "-") return { "", How::silent };
            if (has.count (o->second)) return { o->second, How::chosen };
        }
    }
    return resolveStd (pr, id, has);
}

inline int mainNote (const Kit& k, const std::string& std)
{
    for (auto& r : k.rows) if (r.std == std && r.main) return r.note;
    for (auto& r : k.rows) if (r.std == std) return r.note;
    return -1;
}

// One entry per incoming MIDI note. out < 0 means drop.
struct Route { int out = -1; int channel = 0; How how = How::none; std::string std, playsAs; };
using Table = std::array<Route, 128>;

// groupTarget: drum group name -> kit id. Missing or empty -> defaultTarget.
// Output channel (0-15) = the target kit's position in the project's kit list.
inline Table buildTable (const Project& pr, const std::string& srcId, const std::string& defaultTarget,
                         const std::map<std::string, std::string>& groupTarget)
{
    Table t;
    auto* src = pr.kit (srcId);
    if (src == nullptr) return t;

    std::map<std::string, std::set<std::string>> hasCache;
    for (auto& r : src->rows)
    {
        if (r.note < 0 || r.note > 127 || r.std.empty()) continue;
        auto pi = r.std.substr (0, r.std.find (':'));
        auto* P = pr.part (pi);
        std::string tgtId = defaultTarget;
        if (P != nullptr)
        {
            auto g = groupTarget.find (P->group);
            if (g != groupTarget.end() && ! g->second.empty() && pr.kit (g->second)) tgtId = g->second;
        }
        auto* tgt = pr.kit (tgtId);
        if (tgt == nullptr) continue;
        if (! hasCache.count (tgtId)) hasCache[tgtId] = namesIn (*tgt);

        if (tgtId == srcId)   // same kit: play the original note untouched
        {
            Route rt; rt.std = r.std; rt.how = How::exact; rt.playsAs = r.std;
            rt.channel = std::min (15, std::max (0, pr.kitIndex (tgtId)));
            rt.out = r.note;
            t[(size_t) r.note] = rt;
            continue;
        }
        auto res = resolveWithOverride (pr, *src, *tgt, r.std, hasCache[tgtId]);
        Route rt;
        rt.std = r.std;
        rt.how = res.how;
        rt.playsAs = res.to;
        rt.channel = std::min (15, std::max (0, pr.kitIndex (tgtId)));
        rt.out = res.to.empty() ? -1 : mainNote (*tgt, res.to);
        t[(size_t) r.note] = rt;
    }
    return t;
}
} // namespace dc

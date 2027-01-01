// DrumCore.h — standard-name resolution for Midi Detour.
// Plain C++17, no JUCE, so it can be unit-tested anywhere.
// Mirrors section 2 of drum-names-spec.md and mergePlan() in the Drum Name Assistant.
#pragma once
#include <algorithm>
#include <array>
#include <cstdlib>
#include <deque>
#include <initializer_list>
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

// The smart merge: decides what each drum of one kit plays on another, looking at both kits together.
// Mirrors mergePlan() in the Drum Name Assistant. Change both, then run test/make-cases.sh and test/run.sh.
using Names = std::set<std::string>;
using Plan  = std::map<std::string, Resolved>;

inline bool isOneOf (const std::string& s, std::initializer_list<const char*> l)
{
    return std::any_of (l.begin(), l.end(), [&] (const char* x) { return s == x; });
}
inline bool isFoot (const std::string& a) { return isOneOf (a, { "pedal", "foot-splash" }); }
inline bool endsInNumber (const std::string& p)
{
    return p.size() > 2 && p[p.size() - 2] == '-' && p.back() >= '0' && p.back() <= '9';
}
inline int numOf (const std::string& p) { return endsInNumber (p) ? p.back() - '0' : 1; }
inline std::string familyOf (const std::string& p)
{
    if (endsInNumber (p))
    {
        auto base = p.substr (0, p.size() - 2);
        if (isOneOf (base, { "tom-rack", "floor-tom" })) return "tom";
        if (base == "aux-hat") return "hihat";
        if (isOneOf (base, { "crash", "china", "splash", "stack", "bell", "ride", "conga", "bongo", "timbale", "agogo", "woodblock" })) return base;
    }
    return isOneOf (p, { "ride", "hihat", "cowbell", "tambourine", "shaker", "clap", "sticks", "claves", "triangle", "guiro", "vibraslap" }) ? p : std::string();
}

// What to try when a kit has none of that drum: a family of drums, or one exact sound.
inline const std::vector<std::string>& standIns (const std::string& family)
{
    static const std::map<std::string, std::vector<std::string>> m {
        { "crash",      { "crash", "ride:edge", "china", "splash", "stack", "ride", "hihat:open-4", "hihat:open-3", "hihat:open-5", "hihat:open-2", "hihat:open-1", "hihat:open", "hihat:half-open" } },
        { "china",      { "china", "stack", "crash", "splash", "ride:edge", "ride", "hihat:open-4", "hihat:open-3", "hihat:open-5", "hihat:open-2", "hihat:open-1", "hihat:open", "hihat:half-open" } },
        { "splash",     { "splash", "crash", "china", "stack", "ride:edge", "ride", "hihat:open-4", "hihat:open-3", "hihat:open-5", "hihat:open-2", "hihat:open-1", "hihat:open", "hihat:half-open" } },
        { "stack",      { "stack", "china", "splash", "crash", "ride:edge", "ride", "hihat:open-4", "hihat:open-3", "hihat:open-5", "hihat:open-2", "hihat:open-1", "hihat:open", "hihat:half-open" } },
        { "ride",       { "ride", "hihat:closed-tip", "hihat:closed-edge", "hihat", "crash" } },
        { "hihat",      { "hihat", "ride" } },
        { "cowbell",    { "ride:bell", "snare:sidestick", "snare:rim-only", "ride" } },
        { "tambourine", { "shaker", "hihat:closed-tip", "hihat:closed-edge", "hihat" } },
        { "shaker",     { "tambourine", "hihat:closed-tip", "hihat:closed-edge", "hihat" } },
        { "bell",       { "bell", "ride:bell", "cowbell", "splash", "ride" } },
        { "clap",       { "snare:rimshot", "snare:center" } },
        { "sticks",     { "claves", "woodblock", "snare:sidestick", "snare:rim-only", "hihat:closed-tip" } },
        { "claves",     { "woodblock", "sticks", "snare:sidestick", "snare:rim-only", "hihat:closed-tip" } },
        { "conga",      { "conga", "bongo", "timbale", "tom" } },
        { "bongo",      { "bongo", "conga", "timbale", "tom" } },
        { "timbale",    { "timbale", "conga", "bongo", "tom" } },
        { "agogo",      { "agogo", "cowbell", "woodblock", "ride:bell", "ride" } },
        { "woodblock",  { "woodblock", "claves", "sticks", "snare:sidestick", "snare:rim-only", "cowbell", "hihat:closed-tip" } },
        { "triangle",   { "ride:bell", "ride" } },
        { "guiro",      { "vibraslap", "shaker", "hihat:closed-tip", "hihat" } },
        { "vibraslap",  { "guiro", "shaker", "hihat:closed-tip", "hihat" } } };
    static const std::vector<std::string> none;
    auto it = m.find (family);
    return it == m.end() ? none : it->second;
}

// How open a hi-hat sound is, 0 closed to 1000 fully open. The same number on two plugins counts as equally open.
struct HatSpot { bool known = false; int v = 0; char zone = 0; bool open = false; };
inline HatSpot hatSpot (const std::string& a)
{
    if (a.rfind ("open-", 0) == 0 && endsInNumber (a) && a.back() <= '6')
    {
        auto base = a.substr (0, a.size() - 2);
        if (isOneOf (base, { "open", "open-tip", "open-edge", "open-bell" }))
            return { true, 100 + 180 * (a.back() - '0'),
                     base == "open" ? (char) 0 : base[5], true };
    }
    if (a == "tight-tip")   return { true, -150, 't', false };
    if (a == "tight-edge")  return { true, -150, 'e', false };
    if (a == "tight-bell")  return { true, -150, 'b', false };
    if (a == "closed-bell") return { true, 0, 'b', false };
    if (a == "closed-tip")  return { true, 0, 't', false };
    if (a == "closed-edge") return { true, 0, 'e', false };
    if (a == "half-open")   return { true, 400, 0, true };
    if (a == "open")        return { true, 820, 0, true };
    if (a == "foot-splash") return { true, 350, 0, true };
    return {};
}

inline Plan mergePlan (const Project& pr, const Names& src, const Names& has)
{
    auto isSound = [] (const std::string& s) { return s.find (':') != std::string::npos; };
    auto kitHas = [&] (const std::string& p) {
        auto* P = pr.part (p);
        return P != nullptr && std::any_of (P->arts.begin(), P->arts.end(), [&] (const Art& a) {
            return a.id != "choke" && ! (p == "hihat" && isFoot (a.id)) && has.count (p + ":" + a.id); }); };

    std::vector<std::string> srcParts, have;
    for (auto& P : pr.parts)
    {
        if (std::any_of (P.arts.begin(), P.arts.end(), [&] (const Art& a) { return src.count (P.id + ":" + a.id) > 0; }))
            srcParts.push_back (P.id);
        if (kitHas (P.id)) have.push_back (P.id);
    }
    std::map<std::string, std::string> to;
    std::map<std::string, int> load;

    // Drums both kits have stay as they are.
    for (auto& p : srcParts) if (kitHas (p)) { to[p] = p; ++load[p]; }

    // Toms: keep high to low in order, and share a tom only when there are too few.
    auto pos = [] (const std::string& p) -> double { int n = numOf (p); return p[0] == 'f' ? 4 + n : n > 4 ? 4 + (n - 4) / 8.0 : n; };
    auto toms = [&] (const std::vector<std::string>& from) {
        std::vector<std::string> v;
        for (auto& p : from) if (familyOf (p) == "tom") v.push_back (p);
        std::stable_sort (v.begin(), v.end(), [&] (auto& x, auto& y) { return pos (x) < pos (y); });
        return v; };
    auto T = toms (srcParts), U = toms (have);
    if (! T.empty() && ! U.empty())
    {
        const double inf = 1e9;
        std::vector<std::vector<double>> best (T.size(), std::vector<double> (U.size(), 0));
        std::vector<std::vector<size_t>> from (T.size(), std::vector<size_t> (U.size(), 0));
        for (size_t i = 0; i < T.size(); ++i)
            for (size_t j = 0; j < U.size(); ++j)
            {
                double b = i ? inf * 9 : 0; size_t f = 0;
                if (i) for (size_t k = 0; k <= j; ++k)
                {
                    auto c = best[i - 1][k] + (k == j ? 6 : 0);
                    if (c < b) { b = c; f = k; }
                }
                double cost = to.count (T[i]) ? (T[i] == U[j] ? 0 : inf)
                                                 : 2 * std::abs (pos (T[i]) - pos (U[j])) + (T[i][0] != U[j][0] ? 1 : 0);
                best[i][j] = b + cost; from[i][j] = f;
            }
        size_t j = 0;
        for (size_t k = 0; k < U.size(); ++k) if (best.back()[k] < best.back()[j]) j = k;
        for (size_t i = T.size(); i-- > 0;) { to[T[i]] = U[j]; j = from[i][j]; }
    }

    // Cymbals: one of the same kind that nobody else is using, or else the least used one.
    for (auto& p : srcParts)
    {
        if (to.count (p)) continue;
        for (auto& s : standIns (familyOf (p)))
        {
            if (isSound (s)) { if (has.count (s)) { to[p] = s; break; } continue; }
            std::string b;
            for (auto& q : have)
            {
                if (familyOf (q) != s) continue;
                if (b.empty()) { b = q; continue; }
                int d = load[q] - load[b];
                if (d < 0 || (d == 0 && std::abs (numOf (q) - numOf (p)) < std::abs (numOf (b) - numOf (p)))) b = q;
            }
            if (b.empty()) continue;
            to[p] = b; ++load[b];
            break;
        }
    }

    auto any = [&] (const std::string& q) -> std::string {
        for (auto& a : pr.part (q)->arts)
            if (a.id != "choke" && ! isFoot (a.id) && has.count (q + ":" + a.id)) return q + ":" + a.id;
        return {}; };
    auto hat = [&] (const std::string& a, const std::string& q) -> std::string {
        auto s = hatSpot (a);
        std::string b; int bc = 1000000000;
        if (! s.known) return b;
        for (auto& x : pr.part (q)->arts)
        {
            if (x.id == "foot-splash" || ! has.count (q + ":" + x.id)) continue;
            auto t = hatSpot (x.id);
            if (! t.known) continue;
            int c = std::abs (s.v - t.v) + (s.open != t.open ? 300 : 0) + (s.zone == t.zone ? 0 : s.zone && t.zone ? 50 : t.zone == 't' ? 21 : 20);
            if (c < bc) { bc = c; b = q + ":" + x.id; }
        }
        return b; };

    static const std::vector<std::string> empty;
    auto one = [&] (const std::string& id) -> std::string {
        if (has.count (id)) return id;
        auto c = id.find (':');
        if (c == std::string::npos) return {};
        auto p = id.substr (0, c), a = id.substr (c + 1);
        auto* P = pr.part (p);
        if (P == nullptr) return {};
        auto found = to.find (p);
        std::string q = found == to.end() ? std::string() : found->second;
        // Muting a cymbal only makes sense on the cymbal that was hit, so without a mute sound there it stays silent.
        if (a == "choke") return ! q.empty() && ! isSound (q) && has.count (q + ":choke") ? q + ":choke" : std::string();
        if (p == "hihat" && isFoot (a))
        {
            if (a == "foot-splash")
            {
                auto h = hat (a, "hihat");
                if (! h.empty() && hatSpot (h.substr (6)).open) return h;
                if (has.count ("hihat:pedal")) return "hihat:pedal";
            }
            for (auto* x : { "hihat:tight-tip", "hihat:closed-tip", "hihat:tight-edge", "hihat:closed-edge" })
                if (has.count (x)) return x;
            return {};
        }
        if (isSound (q)) return q;
        if (q.empty())
        {
            for (auto& x : bfs (p, [&] (const std::string& y) -> const std::vector<std::string>& {
                     auto* k = pr.part (y); return k ? k->fb : empty; }))
                if (kitHas (x)) { q = x; break; }
            if (q.empty()) return {};
        }
        if (familyOf (p) == "hihat" && familyOf (q) == "hihat") { auto h = hat (a, q); if (! h.empty()) return h; }
        if (familyOf (p) == "hihat" && q == "ride") return has.count ("ride:edge") && hatSpot (a).open ? "ride:edge" : any (q);
        auto* Q = pr.part (q);
        bool qKnows = std::any_of (Q->arts.begin(), Q->arts.end(), [&] (const Art& x) { return x.id == a; });
        const Part* def = qKnows ? Q : P;
        for (auto& x : bfs (a, [&] (const std::string& y) -> const std::vector<std::string>& {
                 for (auto& z : def->arts) if (z.id == y) return z.fb;
                 return empty; }))
            if (x != "choke" && has.count (q + ":" + x)) return q + ":" + x;
        return any (q); };

    Plan out;
    for (auto& id : src)
    {
        auto t = one (id);
        out[id] = { t, t.empty() ? How::none : t == id ? How::exact : How::fallback };
    }
    return out;
}

// Step 4: user override from the merge plan beats everything.
inline Resolved resolveWithOverride (const Project& pr, const Kit& src, const Kit& tgt,
                                     const std::string& id, const Names& has, const Plan& plan)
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
    auto p = plan.find (id);
    return p == plan.end() ? Resolved {} : p->second;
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

// Output channel (0-15) of each kit in use. A kit among the first 16 of the project's list keeps its
// position. Later ones take the lowest channel no other kit in use has.
inline std::map<std::string, int> kitChannels (const Project& pr, const std::string& defaultTarget,
                                               const std::map<std::string, std::string>& groupTarget)
{
    std::vector<std::string> use { defaultTarget };
    for (auto& g : groupTarget) use.push_back (g.second);
    std::map<std::string, int> out;
    std::array<bool, 16> taken {};
    for (auto& id : use)
    {
        const int i = pr.kitIndex (id);
        if (i >= 0 && i < 16) { out[id] = i; taken[(size_t) i] = true; }
    }
    for (auto& id : use)
    {
        if (pr.kitIndex (id) < 16 || out.count (id)) continue;
        int c = 0;
        while (c < 15 && taken[(size_t) c]) ++c;
        out[id] = c;
        taken[(size_t) c] = true;
    }
    return out;
}

// groupTarget: drum group name -> kit id. Missing or empty -> defaultTarget.
inline Table buildTable (const Project& pr, const std::string& srcId, const std::string& defaultTarget,
                         const std::map<std::string, std::string>& groupTarget)
{
    Table t;
    auto* src = pr.kit (srcId);
    if (src == nullptr) return t;

    const auto channels = kitChannels (pr, defaultTarget, groupTarget);
    std::map<std::string, Names> hasCache;
    std::map<std::string, Plan> plans;
    const auto srcNames = namesIn (*src);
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
        if (! hasCache.count (tgtId)) 
        {
            hasCache[tgtId] = namesIn (*tgt);
            plans[tgtId] = mergePlan (pr, srcNames, hasCache[tgtId]);
        }

        if (tgtId == srcId)   // same kit: play the original note untouched
        {
            Route rt; rt.std = r.std; rt.how = How::exact; rt.playsAs = r.std;
            rt.channel = channels.at (tgtId);
            rt.out = r.note;
            t[(size_t) r.note] = rt;
            continue;
        }
        auto res = resolveWithOverride (pr, *src, *tgt, r.std, hasCache[tgtId], plans[tgtId]);
        Route rt;
        rt.std = r.std;
        rt.how = res.how;
        rt.playsAs = res.to;
        rt.channel = channels.at (tgtId);
        rt.out = res.to.empty() ? -1 : mainNote (*tgt, res.to);
        t[(size_t) r.note] = rt;
    }
    return t;
}
} // namespace dc

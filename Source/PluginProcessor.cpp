#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BuiltInMaps.h"

namespace
{
std::string str (const juce::var& v) { return v.toString().toStdString(); }

std::vector<std::string> strList (const juce::var& v)
{
    std::vector<std::string> out;
    if (auto* a = v.getArray())
        for (auto& x : *a) out.push_back (str (x));
    return out;
}

// Reads a "drum-names-project" file saved from the Drum Name Assistant.
bool parseProject (const juce::String& json, dc::Project& pr, juce::String& name, juce::String& error)
{
    juce::var root;
    auto result = juce::JSON::parse (json, root);
    if (result.failed()) { error = "Not valid JSON: " + result.getErrorMessage(); return false; }
    if (root["format"].toString() != "drum-names-project")
    {
        error = "This isn't a Drum Name Assistant project file. In the app, press Save project, "
                "copy the text and save it as a .json file.";
        return false;
    }

    pr = {};
    if (auto* parts = root["std"].getArray())
        for (auto& p : *parts)
        {
            dc::Part P { str (p["id"]), str (p["name"]), str (p["group"]), strList (p["fb"]), {} };
            if (auto* arts = p["arts"].getArray())
                for (auto& a : *arts)
                    P.arts.push_back ({ str (a["id"]), str (a["name"]), strList (a["fb"]) });
            pr.parts.push_back (std::move (P));
        }

    if (auto* kits = root["kits"].getArray())
        for (auto& k : *kits)
        {
            dc::Kit K { str (k["id"]), str (k["name"]), str (k["vendor"]), {} };
            if (auto* rows = k["rows"].getArray())
                for (auto& r : *rows)
                    K.rows.push_back ({ (int) r["note"], str (r["name"]), str (r["std"]), (bool) r["main"] });
            pr.kits.push_back (std::move (K));
        }

    if (auto* ovr = root["ovr"].getDynamicObject())
        for (auto& pair : ovr->getProperties())
            if (auto* inner = pair.value.getDynamicObject())
                for (auto& o : inner->getProperties())
                    pr.ovr[pair.name.toString().toStdString()][o.name.toString().toStdString()] = str (o.value);

    pr.src = str (root["src"]);
    pr.tgt = str (root["tgt"]);

    if (pr.parts.empty() || pr.kits.empty()) { error = "The project has no standard names or no kits."; return false; }

    juce::StringArray names;
    for (auto& k : pr.kits) names.add (k.name);
    name = names.size() > 4 ? juce::String (names.size()) + " kits" : names.joinIntoString (", ");
    return true;
}
} // namespace

MidiDetourProcessor::MidiDetourProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    loadBuiltInMaps();
}

bool MidiDetourProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void MidiDetourProcessor::prepareToPlay (double, int)
{
    for (auto& ch : held) ch.fill ({});
}

bool MidiDetourProcessor::loadProjectJson (const juce::String& json, juce::String& error)
{
    dc::Project pr;
    juce::String name;
    if (! parseProject (json, pr, name, error)) return false;

    project = std::move (pr);
    projectJson = json;
    projectName = name;

    // keep earlier choices if those kits still exist, otherwise use the project's own source/target
    auto valid = [this] (const juce::String& id) { return project.kit (id.toStdString()) != nullptr; };
    if (! valid (srcId)) srcId = project.src;
    if (! valid (srcId)) srcId = project.kits.front().id;
    if (! valid (tgtId)) tgtId = project.tgt;
    if (! valid (tgtId)) tgtId = srcId;
    for (auto it = groupTargets.begin(); it != groupTargets.end();)
        it = project.kit (it->second) ? std::next (it) : groupTargets.erase (it);

    rebuild();
    return true;
}

void MidiDetourProcessor::loadBuiltInMaps()
{
    juce::String error;
    const bool ok = loadProjectJson (juce::String::fromUTF8 (BuiltInMaps::presets_project_json, BuiltInMaps::presets_project_jsonSize), error);
    jassertquiet (ok);
    projectJson = {};   // kept out of the DAW project, which then only stores the choices
}

void MidiDetourProcessor::setSource (const juce::String& id)        { srcId = id; rebuild(); }
void MidiDetourProcessor::setDefaultTarget (const juce::String& id) { tgtId = id; rebuild(); }

void MidiDetourProcessor::setGroupTarget (const juce::String& group, const juce::String& id)
{
    if (id.isEmpty()) groupTargets.erase (group.toStdString());
    else groupTargets[group.toStdString()] = id.toStdString();
    rebuild();
}

juce::String MidiDetourProcessor::getGroupTarget (const juce::String& group) const
{
    auto it = groupTargets.find (group.toStdString());
    return it == groupTargets.end() ? juce::String() : juce::String (it->second);
}

void MidiDetourProcessor::rebuild()
{
    fullTable = dc::buildTable (project, srcId.toStdString(), tgtId.toStdString(), groupTargets);

    RtTable t;
    t.active = project.kit (srcId.toStdString()) != nullptr;
    for (size_t n = 0; n < 128; ++n)
    {
        auto& r = fullTable[n];
        t.notes[n] = { (int8_t) r.out, (int8_t) r.channel };
        if (r.out >= 0) t.usedChannels |= (uint16_t) (1u << r.channel);
    }
    if (t.usedChannels == 0) t.usedChannels = 1;

    {
        const juce::SpinLock::ScopedLockType lock (tableLock);
        pendingTable = t;
    }
    tablePending = true;
    ++changeCount;
}

void MidiDetourProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    audio.clear();

    if (tablePending.load())
    {
        const juce::SpinLock::ScopedTryLockType lock (tableLock);
        if (lock.isLocked()) { liveTable = pendingTable; tablePending = false; }
    }

    if (! liveTable.active) return;   // nothing loaded yet: pass MIDI through untouched

    juce::MidiBuffer out;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int pos = meta.samplePosition;
        const int inCh = juce::jlimit (1, 16, m.getChannel()) - 1;

        if (m.isNoteOn())
        {
            const int n = m.getNoteNumber();
            const auto r = liveTable.notes[(size_t) n];
            held[(size_t) inCh][(size_t) n] = r;
            if (r.out < 0) continue;   // dropped or silenced
            out.addEvent (juce::MidiMessage::noteOn (r.channel + 1, r.out, m.getVelocity()), pos);
            lastIn = n; lastOut = r.out; lastChannel = r.channel + 1;
        }
        else if (m.isNoteOff())
        {
            const int n = m.getNoteNumber();
            const auto r = held[(size_t) inCh][(size_t) n];   // same mapping as its note-on, even if routing changed
            held[(size_t) inCh][(size_t) n] = {};
            if (r.out >= 0)
                out.addEvent (juce::MidiMessage::noteOff (r.channel + 1, r.out, m.getVelocity()), pos);
        }
        else if (m.isAftertouch())   // polyphonic aftertouch: some drum plugins use it for cymbal chokes
        {
            const auto r = liveTable.notes[(size_t) m.getNoteNumber()];
            if (r.out >= 0)
                out.addEvent (juce::MidiMessage::aftertouchChange (r.channel + 1, r.out, m.getAfterTouchValue()), pos);
        }
        else if (m.getChannel() > 0)
        {
            // controllers, pitch bend etc.: copy to every kit channel in use
            for (int c = 0; c < 16; ++c)
                if (liveTable.usedChannels & (1u << c))
                {
                    auto copy = m;
                    copy.setChannel (c + 1);
                    out.addEvent (copy, pos);
                }
        }
        else
        {
            out.addEvent (m, pos);   // system messages unchanged
        }
    }
    midi.swapWith (out);
}

juce::String MidiDetourProcessor::describeRouting() const
{
    if (project.kits.empty()) return "No project loaded.";
    auto* src = project.kit (srcId.toStdString());
    if (src == nullptr) return "Pick the kit the MIDI was written for.";

    juce::String s;
    s << "Output MIDI channels:\n";
    std::set<int> used;
    for (auto& r : fullTable) if (r.out >= 0) used.insert (r.channel);
    for (int c : used)
        for (auto& [id, ch] : dc::kitChannels (project, tgtId.toStdString(), groupTargets))
            if (ch == c) s << "  Ch " << (c + 1) << " = " << project.kit (id)->name << "\n";

    int counts[5] = {}, unnamed = 0;
    std::map<std::string, std::vector<int>> byName;
    for (auto& r : src->rows)
    {
        if (r.std.empty()) { ++unnamed; continue; }
        byName[r.std].push_back (r.note);
    }
    juce::String detail;
    for (auto& [std, notes] : byName)
    {
        auto& r = fullTable[(size_t) notes.front()];
        counts[(int) r.how] += (int) notes.size();
        if (r.how == dc::How::exact) continue;
        juce::StringArray ns;
        for (int n : notes) ns.add (juce::String (n));
        detail << "  " << std << " (" << ns.joinIntoString (", ") << ") -> ";
        if (r.out < 0) detail << (r.how == dc::How::silent ? "silent" : "dropped");
        else detail << r.playsAs << " = " << r.out << " on ch " << (r.channel + 1)
                    << (r.how == dc::How::chosen ? "  [your choice]" : "  [stand-in]");
        detail << "\n";
    }
    s << "\n" << counts[(int) dc::How::exact] << " exact, " << counts[(int) dc::How::fallback] << " stand-ins, "
      << counts[(int) dc::How::chosen] << " your choice, " << counts[(int) dc::How::silent] << " silenced, "
      << counts[(int) dc::How::none] << " dropped";
    if (unnamed) s << ", " << unnamed << " source notes with no standard name (dropped)";
    s << "\n";
    if (detail.isNotEmpty()) s << "\nNot exact:\n" << detail;
    return s;
}

void MidiDetourProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::ValueTree st ("MidiDetour");
    st.setProperty ("project", projectJson, nullptr);
    st.setProperty ("src", srcId, nullptr);
    st.setProperty ("tgt", tgtId, nullptr);
    juce::ValueTree g ("groups");
    for (auto& [group, kitId] : groupTargets)
    {
        juce::ValueTree e ("group");
        e.setProperty ("name", juce::String (group), nullptr);
        e.setProperty ("kit", juce::String (kitId), nullptr);
        g.appendChild (e, nullptr);
    }
    st.appendChild (g, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void MidiDetourProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;
    auto st = juce::ValueTree::fromXml (*xml);
    if (! st.hasType ("MidiDetour")) return;

    srcId = st["src"].toString();
    tgtId = st["tgt"].toString();
    groupTargets.clear();
    for (auto e : st.getChildWithName ("groups"))
        groupTargets[e["name"].toString().toStdString()] = e["kit"].toString().toStdString();

    juce::String error;
    auto json = st["project"].toString();
    if (json.isEmpty() || ! loadProjectJson (json, error)) loadBuiltInMaps();
}

juce::AudioProcessorEditor* MidiDetourProcessor::createEditor() { return new MidiDetourEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MidiDetourProcessor(); }

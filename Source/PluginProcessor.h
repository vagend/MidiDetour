#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "DrumCore.h"

// Midi Detour: translates drum MIDI from one kit to others by standard name.
// Built as a VST3 "instrument" with MIDI in and out, because VST3 has no MIDI-effect type.
// It makes no sound: the audio output is cleared every block.
class MidiDetourProcessor : public juce::AudioProcessor
{
public:
    MidiDetourProcessor();

    // --- set up from the editor (message thread only) ---
    bool loadProjectJson (const juce::String& json, juce::String& error);
    void loadBuiltInMaps();
    bool usesBuiltInMaps() const { return projectJson.isEmpty(); }
    void setSource (const juce::String& kitId);
    void setDefaultTarget (const juce::String& kitId);
    void setGroupTarget (const juce::String& group, const juce::String& kitId); // "" = use default

    const dc::Project& getProject() const { return project; }
    juce::String getSource() const { return srcId; }
    juce::String getDefaultTarget() const { return tgtId; }
    juce::String getGroupTarget (const juce::String& group) const;
    juce::String getProjectName() const { return projectName; }
    juce::String describeRouting() const;

    // last translated note, for the editor's activity line
    std::atomic<int> lastIn { -1 }, lastOut { -1 }, lastChannel { 0 };
    std::atomic<int> changeCount { 0 };

    // --- AudioProcessor ---
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

private:
    // Small, allocation-free table the audio thread uses.
    struct RtRoute { int8_t out = -1; int8_t channel = 0; };
    struct RtTable { std::array<RtRoute, 128> notes {}; uint16_t usedChannels = 0; bool active = false; };

    void rebuild();

    dc::Project project;
    juce::String projectJson /* empty = the built-in maps */, projectName, srcId, tgtId;
    std::map<std::string, std::string> groupTargets;
    dc::Table fullTable;

    juce::SpinLock tableLock;
    RtTable pendingTable;            // written on the message thread under tableLock
    std::atomic<bool> tablePending { false };

    // audio thread only
    RtTable liveTable;
    std::array<std::array<RtRoute, 128>, 16> held {};   // what each sounding input note was sent as

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiDetourProcessor)
};

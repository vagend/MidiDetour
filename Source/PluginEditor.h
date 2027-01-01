#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class MidiDetourEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MidiDetourEditor (MidiDetourProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void loadFile();
    void refresh();
    void fillKitBox (juce::ComboBox&, const juce::String& selected, bool withDefault);
    juce::String kitIdFor (const juce::ComboBox&) const;

    MidiDetourProcessor& proc;
    juce::TextButton loadButton { "Load project..." }, builtInButton { "Use built-in maps" };
    juce::Label status, activity, srcLabel { {}, "MIDI written for" }, tgtLabel { {}, "Plays on" };
    juce::ComboBox srcBox, tgtBox;
    juce::OwnedArray<juce::Label> groupLabels;
    juce::OwnedArray<juce::ComboBox> groupBoxes;
    juce::StringArray groupNames;
    juce::TextEditor summary;
    std::unique_ptr<juce::FileChooser> chooser;
    int seenChange = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiDetourEditor)
};

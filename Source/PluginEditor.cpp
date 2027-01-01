#include "PluginEditor.h"

namespace
{
const juce::Colour bg (0xffedf0f3), fg (0xff16212b), mut (0xff5d6b78), acc (0xff1b6f8c);
}

MidiDetourEditor::MidiDetourEditor (MidiDetourProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    addAndMakeVisible (loadButton);
    loadButton.onClick = [this] { loadFile(); };
    addAndMakeVisible (builtInButton);
    builtInButton.onClick = [this] { proc.loadBuiltInMaps(); };

    for (auto* l : { &status, &activity, &srcLabel, &tgtLabel })
    {
        l->setColour (juce::Label::textColourId, fg);
        addAndMakeVisible (*l);
    }
    activity.setColour (juce::Label::textColourId, mut);

    addAndMakeVisible (srcBox);
    addAndMakeVisible (tgtBox);
    srcBox.onChange = [this] { proc.setSource (kitIdFor (srcBox)); };
    tgtBox.onChange = [this] { proc.setDefaultTarget (kitIdFor (tgtBox)); };

    summary.setMultiLine (true);
    summary.setReadOnly (true);
    summary.setScrollbarsShown (true);
    summary.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::plain));
    addAndMakeVisible (summary);

    setSize (620, 600);
    refresh();
    startTimerHz (10);
}

juce::String MidiDetourEditor::kitIdFor (const juce::ComboBox& box) const
{
    const int id = box.getSelectedId();          // item id = kit index + 1; 1000 = "same as Plays on"
    auto& kits = proc.getProject().kits;
    if (id >= 1 && id <= (int) kits.size()) return kits[(size_t) id - 1].id;
    return {};
}

void MidiDetourEditor::fillKitBox (juce::ComboBox& box, const juce::String& selected, bool withDefault)
{
    box.clear (juce::dontSendNotification);
    if (withDefault) box.addItem ("Same as Plays on", 1000);
    auto& kits = proc.getProject().kits;
    std::vector<size_t> order;
    for (size_t i = 0; i < kits.size(); ++i) order.push_back (i);
    std::sort (order.begin(), order.end(), [&kits] (size_t a, size_t b)
               { return juce::String (kits[a].name).compareNatural (juce::String (kits[b].name)) < 0; });
    for (auto i : order)
    {
        box.addItem (kits[i].name, (int) i + 1);
        if (selected == juce::String (kits[i].id)) box.setSelectedId ((int) i + 1, juce::dontSendNotification);
    }
    if (box.getSelectedId() == 0 && withDefault) box.setSelectedId (1000, juce::dontSendNotification);
}

void MidiDetourEditor::refresh()
{
    auto& pr = proc.getProject();
    status.setText ((proc.usesBuiltInMaps() ? "Built-in maps: " : "Loaded project: ") + proc.getProjectName(),
                    juce::dontSendNotification);

    fillKitBox (srcBox, proc.getSource(), false);
    fillKitBox (tgtBox, proc.getDefaultTarget(), false);

    groupLabels.clear();
    groupBoxes.clear();
    groupNames.clear();
    for (auto& g : pr.groups())
    {
        auto name = juce::String (g);
        groupNames.add (name);
        auto* l = groupLabels.add (new juce::Label ({}, name));
        l->setColour (juce::Label::textColourId, fg);
        addAndMakeVisible (l);
        auto* b = groupBoxes.add (new juce::ComboBox());
        fillKitBox (*b, proc.getGroupTarget (name), true);
        b->onChange = [this, b, name] { proc.setGroupTarget (name, kitIdFor (*b)); };
        addAndMakeVisible (b);
    }

    summary.setText (proc.describeRouting(), false);
    resized();
}

void MidiDetourEditor::loadFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Load a Drum Name Assistant project", juce::File(), "*.json");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (! f.existsAsFile()) return;
                              juce::String error;
                              if (! proc.loadProjectJson (f.loadFileAsString(), error))
                                  juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                                          "Couldn't load project", error);
                          });
}

void MidiDetourEditor::timerCallback()
{
    const int c = proc.changeCount.load();
    if (c != seenChange) { seenChange = c; refresh(); }

    const int in = proc.lastIn.load();
    if (in >= 0)
        activity.setText ("Last note: " + juce::String (in) + " -> " + juce::String (proc.lastOut.load())
                              + " on ch " + juce::String (proc.lastChannel.load()),
                          juce::dontSendNotification);
}

void MidiDetourEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (fg);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("Midi Detour", 16, 10, 300, 28, juce::Justification::centredLeft);
    g.setColour (acc);
    g.fillRect (16, 40, 60, 3);
    if (! groupNames.isEmpty())
    {
        g.setColour (mut);
        g.setFont (juce::FontOptions (13.0f));
        g.drawText ("Send each drum group to:", 16, 150, 300, 20, juce::Justification::centredLeft);
    }
}

void MidiDetourEditor::resized()
{
    loadButton.setBounds (getWidth() - 156, 12, 140, 26);
    builtInButton.setBounds (getWidth() - 306, 12, 142, 26);
    builtInButton.setEnabled (! proc.usesBuiltInMaps());
    status.setBounds (16, 50, getWidth() - 32, 22);
    srcLabel.setBounds (16, 80, 130, 24);
    srcBox.setBounds (150, 80, 260, 24);
    tgtLabel.setBounds (16, 112, 130, 24);
    tgtBox.setBounds (150, 112, 260, 24);

    int y = 174;
    for (int i = 0; i < groupBoxes.size(); ++i)
    {
        const int col = i % 2, x = 16 + col * 300;
        groupLabels[i]->setBounds (x, y, 100, 24);
        groupBoxes[i]->setBounds (x + 100, y, 190, 24);
        if (col == 1 || i == groupBoxes.size() - 1) y += 30;
    }
    activity.setBounds (16, y + 4, getWidth() - 32, 22);
    summary.setBounds (16, y + 30, getWidth() - 32, getHeight() - y - 46);
}

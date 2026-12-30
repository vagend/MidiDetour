# Midi Detour (VST3) — version 0.1, untested

Translates drum MIDI from one kit to others using the standard names from the Drum Name Assistant.

## Build (once)
1. Open Terminal, `cd` into this folder, run `./build.sh`.
2. First build downloads JUCE 9.0.5 from GitHub and takes a few minutes.
3. The plugin is copied to ~/Library/Audio/Plug-Ins/VST3/Midi Detour.vst3. Re-scan plug-ins in Reaper.

If the build fails, send Claude the last 30 or so lines of the Terminal output.

## Set up
1. In the Drum Name Assistant, press **Save project**, copy the text, and save it as a `.json` file.
2. In Reaper, add **Midi Detour** (it lists as an instrument) as the first FX on the track holding the groove MIDI.
3. Press **Load project...** and pick the .json file. The plugin stores it inside your Reaper project.
4. Pick **MIDI written for** (e.g. EZdrummer 3) and **Plays on** (default kit).
5. Optional: send a drum group elsewhere (e.g. Cymbals -> GGD).

## Output channels
Each kit plays on its own MIDI channel: channel = the kit's position in the project's kit list
(the plugin window lists them). With one target kit, put that drum plugin after Midi Detour on the
same track. With several, send the track's MIDI to one track per kit and set each send to the
channel listed for that kit.

## What it does with MIDI
- Note on: looked up by standard name; exact match, stand-in, your override, or dropped.
- Note off: always matches its note-on, even if you change routing while a note is held.
- Polyphonic aftertouch (used by some kits for cymbal chokes): translated like notes.
- Controllers / pitch bend: copied to every kit channel in use.
- Same kit as the source: notes pass through unchanged.
- No project loaded: MIDI passes through untouched. The plugin outputs silence.

## Make and share drum maps
Open the [Drum Name Assistant](https://vagend.github.io/MidiDetour/) in a browser. There is nothing to install.
- **Copy link** (Kit files tab) puts your map in a link. Send it to anyone; nobody needs an account.
- **Share with everyone** puts your map on the public list. Nobody needs an account. You can remove it later from the same browser.
- **Shared maps** lists what people have shared. Press **Add to my kits** to use one.

## Files
- app/: the Drum Name Assistant. kits/: its built-in presets. docs/: the naming scheme and file formats.
- Source/DrumCore.h: the matching logic (plain C++, no JUCE). test/ checks it against the app.
- Source/PluginProcessor.*, Source/PluginEditor.*: the JUCE plugin.
- server/: the shared maps service. It checks each map and keeps a daily count per scrambled address to limit spam, never the address itself.

# Midi Detour (VST3) — version 0.1, early test version

Translates drum MIDI from one kit to others using the standard names from the Drum Name Assistant.

## Build (once)
1. Open Terminal, `cd` into this folder, run `./build.sh`.
2. First build downloads JUCE 9.0.5 from GitHub and takes a few minutes.
3. The plugin is copied to ~/Library/Audio/Plug-Ins/VST3/Midi Detour.vst3. Re-scan plug-ins in Reaper.

If the build fails, send Claude the last 30 or so lines of the Terminal output.

## Set up
1. In Reaper, add **Midi Detour** (it lists as an instrument) as the first FX on the track holding the groove MIDI.
2. Pick **MIDI written for** (e.g. EZdrummer 3) and **Plays on** (default kit). Maps for 160 drum programs and devices are built in.
3. Optional: send a drum group elsewhere (e.g. Cymbals -> GGD).

To use maps you made or changed: in the Drum Name Assistant, open **Advanced**, press **Save project**, save the text as a `.json` file, and pick it with **Load project...** in the plugin. It is stored inside your Reaper project. **Use built-in maps** goes back.

## Output channels
Each kit in use plays on its own MIDI channel, and the plugin window lists them. The first 16 kits
in the project's list use their position; later ones take the lowest free channel. With one target kit, put that drum plugin after Midi Detour on the
same track. With several, send the track's MIDI to one track per kit and set each send to the
channel listed for that kit.

## What it does with MIDI
- Note on: looked up by standard name; exact match, stand-in, your override, or dropped.
- Note off: always matches its note-on, even if you change routing while a note is held.
- Polyphonic aftertouch (used by some kits for cymbal chokes): translated like notes.
- Controllers / pitch bend: copied to every kit channel in use.
- Same kit as the source: notes pass through unchanged.
- The plugin itself outputs silence.

## Make and share drum maps
Open the [Drum Name Assistant](https://vagend.github.io/MidiDetour/) in a browser. There is nothing to install.
- **Make a map** can read a plugin's note chart from a PDF, a screenshot, a text file or a CSV. The file is read in the browser and never uploaded.
- **Copy a link instead** (last step of Make a map) puts your map in a link. Send it to anyone; nobody needs an account.
- **Share with everyone** puts your map on the public list. Nobody needs an account. You can remove it later from the same browser.
- **Find a map** lists what people have shared. Press **Add to my maps** to use one.

## Files
- app/: the Drum Name Assistant. app/pdfjs/ (pdf.js) and app/tesseract/ (Tesseract.js) read PDFs and pictures; both are Apache-2.0, and their licenses are in their folders. app/maps.js: the built-in maps besides EZdrummer 3 and GGD Metal. kits/: all the built-in maps as files. docs/: the naming scheme and file formats.
- Source/DrumCore.h: the matching logic (plain C++, no JUCE). test/ checks it against the app.
- Source/PluginProcessor.*, Source/PluginEditor.*: the JUCE plugin.
- server/: the shared maps service. It checks each map and keeps a daily count per scrambled address to limit spam, never the address itself.

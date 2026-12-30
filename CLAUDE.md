# Midi Detour

Routes drum MIDI live between drum plugins by standard hit name instead of note number. Example: play an EZdrummer 3 groove with its cymbals sent to GGD One Kit Wonder: Metal.

Moved here on 2026-12-29 from the claude.ai Project "Midi Detour".

## What the user wants

- One standard naming scheme for drum hits and articulations. Each drum program's map is assigned to those names, saved, and reused.
- A plugin that lets them pick which kit parts play on which drum software, using the saved maps.
- Live use, meaning playing back EZdrummer grooves from a DAW. Not an e-drum kit, and not converting .mid files.
- Not tailored to one DAW. They use Reaper on an M5 MacBook Pro.
- A GUI for importing, saving and editing maps.
- Verify things before claiming they are true: check sources, build, or run it. Say plainly what is untested.

## Layout

- `Source/DrumCore.h`: matching logic. Plain C++, no JUCE.
- `Source/PluginProcessor.*`, `Source/PluginEditor.*`: the JUCE plugin.
- `CMakeLists.txt`, `build.sh`: build and install the VST3. JUCE 9.0.5 is downloaded on the first build.
- `test/`: checks DrumCore.h against the app's results. `test/run.sh` runs it.
- `app/drum-name-assistant.html`: the map editor. One self-contained page; open it in a browser.
- `kits/`: the built-in presets in the app's file formats.
- `docs/drum-names-spec.md`: naming scheme, fallback rules and file formats. Read it before changing matching or file formats.
- `archive/drum-map-studio.html`: the first version of the app, replaced by Drum Name Assistant. Reference only.

## Commands

- `test/run.sh`: run after any change to DrumCore.h. Running the test binary from another folder reads no expected results and still exits 0, so use the script.
- `Build Midi Detour (Mac).command`: double-click build. Uses JUCE and CMake from the folder named in `local-build-path.txt` (ignored by git) when present. Log: `build/build.log`.
- `./build.sh`: the same from Terminal, without the shared copies. macOS only. Needs Apple's command line tools and CMake. Installs to `~/Library/Audio/Plug-Ins/VST3/Midi Detour.vst3`.

## Rules

- Use only GitHub features that are free for a public repo on a free personal account: Discussions, Pages, the public API without a login, and standard Actions runners. The repo must stay public for Pages to work.
- This project is meant for the public repo github.com/vagend/MidiDetour. Keep private details out of it.
- Opened files may come from strangers. The app checks IDs in `cleanRows` and `cleanStd` before showing them; keep that when adding file types.
- The matching logic exists twice: `resolveStd` in the app and `Source/DrumCore.h`. Change both together, and update the spec.
- Standard IDs (`snare:rimshot`) never change once created. Display names can.
- The app is the editor. The plugin only reads its project file.

## Decisions

- VST3 only. VST3 has no MIDI-effect type, so the plugin is an instrument with silent audio output. No AU, because Reaper doesn't pass MIDI out of AU plugins.
- Each kit's output channel is its position in the project's kit list.
- A browser-based live router was dropped, because grooves play back from a DAW track.
- Drumverter.com is a similar tool. It converts whole kits in files, with no per-part routing.

- Sharing must be as close to frictionless as possible; the user calls it a critical feature and sees a required GitHub account as real friction. Two ways, neither needs a server:
  - **Copy link**: the whole map is packed into the link after `#`. No account needed to send or open it.
  - **Share with everyone**: opens a filled-in Discussions post (Show and tell). The user presses Start discussion. GitHub requires an account to post. Browsing and adding maps needs none.
- Maps in links and posts are packed as `DM1.` text (docs, section 8). `readText` reads packed text, plain JSON, or a whole post. Older browsers fall back to copy and paste.
- **Shared maps** tab: reads this repo's Discussions from GitHub's public API, signed out (60 reads an hour per internet address). It lists Show and tell posts that contain a kit file. Everything in a post is untrusted: `readPost` cleans it.
- Hosting: GitHub Pages from `main`, root folder, at https://vagend.github.io/MidiDetour/. `index.html` forwards to the app. The user has to turn Pages on in the repo settings.

## Status

- Matching logic: 117 of 117 EZdrummer 3 to GGD notes match the app.
- Plugin source: compile-checked against JUCE 8.0.13 in November 2026 on Linux (syntax only).
- First full Mac build: 2026-12-29, against a local copy of JUCE 9.0.5. It installed to the VST3 folder. Not yet run in Reaper.
- `CMakeLists.txt` was moved from JUCE 8.0.13 to 9.0.5 on 2026-12-29, so both build routes use the same version. A clean build with the downloaded copy also worked.

## Next steps

1. Try it in Reaper: groove on a track, Midi Detour first in the FX chain, one kit, then cymbals split to GGD.
2. Confirm EZdrummer grooves can be dragged to a DAW track as MIDI. The workflow depends on it.
3. Split the grouped EZdrummer 3 notes (snare edge, ruff and flam sit under `snare:center`) using the EZdrummer 3 MIDI chart PDF. The PDF is not in this folder; ask the user for it.
4. Test the app's Listen button. It needs Web MIDI (Chrome or Edge, not Safari).
5. Add a per-group routing view to the app. Today that is set only in the plugin.

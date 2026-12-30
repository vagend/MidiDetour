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
- `server/`: the shared maps service (`worker.js`) and its Cloudflare settings. `server/test/` runs it on this computer.
- `test/`: checks DrumCore.h against the app's results. `test/run.sh` runs it.
- `app/drum-name-assistant.html`: the map editor. One self-contained page; open it in a browser.
- `kits/`: the built-in presets in the app's file formats.
- `docs/drum-names-spec.md`: naming scheme, fallback rules and file formats. Read it before changing matching or file formats.
- `archive/drum-map-studio.html`: the first version of the app, replaced by Drum Name Assistant. Reference only.

## Commands

- `test/run.sh`: run after any change to DrumCore.h. Running the test binary from another folder reads no expected results and still exits 0, so use the script.
- `python3 server/test/dev.py`: run after any change to `server/` or sharing in the app. Open http://localhost:8787/test.html for the checks, or http://localhost:8787/ for the editor with a practice list. Needs nothing installed.
- `Build Midi Detour (Mac).command`: double-click build. Uses JUCE and CMake from the folder named in `local-build-path.txt` (ignored by git) when present. Log: `build/build.log`.
- `./build.sh`: the same from Terminal, without the shared copies. macOS only. Needs Apple's command line tools and CMake. Installs to `~/Library/Audio/Plug-Ins/VST3/Midi Detour.vst3`.

## Rules

- Use only free services, and only ones with high limits. The GitHub repo must stay public for Pages to work.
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

- Sharing must be as close to frictionless as possible; the user calls it a critical feature. Other people posting their own maps is the most important part, and it must need no account from them and no work from the user. Two ways:
  - **Copy link**: the whole map is packed into the link after `#`. No server is involved.
  - **Share with everyone**: posts to the public list through `server/worker.js`, a Cloudflare Worker with a D1 database. It checks each map, limits new maps to 20 a day per address and 2,000 in total, and keeps no addresses. This replaced GitHub Discussions, because GitHub requires an account to post.
- Sharers can remove their own maps from the browser they used. The owner can remove any map: open the editor with `#owner` and enter the `ADMIN_KEY` secret set on Cloudflare. Maps the owner removes can't be posted again.
- Maps in links and on the list are packed as `DM1.` text (docs, section 8). Suggested names that weren't checked stay marked (`sug`) in links, kit files and the list.
- Everything from the service is untrusted: `readShared` cleans it. Check it in `checkMap` on the server too.
- Hosting: GitHub Pages from `main`, root folder, at https://vagend.github.io/MidiDetour/. `index.html` forwards to the app. The user has to turn Pages on in the repo settings.

## Status

- Matching logic: 117 of 117 EZdrummer 3 to GGD notes match the app.
- Plugin source: compile-checked against JUCE 8.0.13 in November 2026 on Linux (syntax only).
- First full Mac build: 2026-12-29, against a local copy of JUCE 9.0.5. It installed to the VST3 folder. Not yet run in Reaper.
- `CMakeLists.txt` was moved from JUCE 8.0.13 to 9.0.5 on 2026-12-29, so both build routes use the same version. A clean build with the downloaded copy also worked.

- Shared maps service: written and checked on 2026-12-30 in a browser with SQLite standing in for D1. Not yet run on Cloudflare. `MAPS_API` in the app is empty until it is online.

## Next steps

The user wants the map editor going well before any plugin work.

0. Put the shared list online: the Worker (deploy from GitHub with root directory `server`, name `midi-detour-maps`), set `ADMIN_KEY` (16 characters or more), put the Worker's address in `MAPS_API`, and test a real post.
1. Try it in Reaper: groove on a track, Midi Detour first in the FX chain, one kit, then cymbals split to GGD.
2. Confirm EZdrummer grooves can be dragged to a DAW track as MIDI. The workflow depends on it.
3. Split the grouped EZdrummer 3 notes (snare edge, ruff and flam sit under `snare:center`) using the EZdrummer 3 MIDI chart PDF. The PDF is not in this folder; ask the user for it.
4. Test the app's Listen button. It needs Web MIDI (Chrome or Edge, not Safari).
5. Add a per-group routing view to the app. Today that is set only in the plugin.

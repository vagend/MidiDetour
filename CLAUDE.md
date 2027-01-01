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
- `app/drum-name-assistant.html`: the map editor. One page plus `app/maps.js`; open it in a browser. Home, Find a map, Make a map and Compare are for everyone and use plain words ("map", "drum"). The older detailed screens are under Advanced.
- `app/maps.js`: 158 of the 160 built-in maps. EZdrummer 3 and GGD Metal are in the page itself. Each browser gets them once, so deleted maps stay deleted.
- `app/pdfjs/` (pdf.js 6.5.438, legacy build) and `app/tesseract/` (tesseract.js 7.0.0, core 7.0.0, English data 4.0.0_best_int): unmodified copies from npm. The page loads them only when someone drops in a PDF or picture, so that part needs a web server, not a page opened as a file.
- `kits/`: the built-in maps in the app's file formats. `presets.project.json` holds all 160 and is compiled into the plugin, so rebuild the plugin after it changes.
- `docs/drum-names-spec.md`: naming scheme, fallback rules and file formats. Read it before changing matching or file formats.
- `archive/drum-map-studio.html`: the first version of the app, replaced by Drum Name Assistant. Reference only.

## Commands

- `test/make-cases.sh`: rebuilds `test/` data and `kits/` from the app. Run it after changing the names, the built-in maps or the merge. macOS only.
- `test/run.sh`: run after any change to DrumCore.h. Running the test binary from another folder reads no expected results and still exits 0, so use the script.
- `python3 server/test/dev.py`: run after any change to `server/` or sharing in the app. Open http://localhost:8787/test.html for the service checks, http://localhost:8787/lists.html for the checks of reading lists and PDFs (run those after changing `readList`, `pageRows` or `suggest`), or http://localhost:8787/ for the editor with a practice list. Needs nothing installed.
- `Build Midi Detour (Mac).command`: double-click build. Uses JUCE and CMake from the folder named in `local-build-path.txt` (ignored by git) when present. Log: `build/build.log`.
- `./build.sh`: the same from Terminal, without the shared copies. macOS only. Needs Apple's command line tools and CMake. Installs to `~/Library/Audio/Plug-Ins/VST3/Midi Detour.vst3`.

## Rules

- Use only free services, and only ones with high limits. The GitHub repo must stay public for Pages to work.
- This project is meant for the public repo github.com/vagend/MidiDetour. Keep private details out of it.
- Opened files may come from strangers. The app checks IDs in `cleanRows` and `cleanStd` before showing them; keep that when adding file types.
- The smart merge exists twice: `mergePlan` in the app and in `Source/DrumCore.h`. Change both together, update the spec, then run `test/make-cases.sh` and `test/run.sh`.
- One complete map per kit, saved once and reused with any other kit. Never merge articulations inside a map to suit one pairing; that is the smart merge's job when two kits are chosen.
- The app must work with as little typing and checking as possible. Every mismatch gets an automatic answer; changing it is optional. Ask only about names the app can't understand (`sure`).
- Standard IDs (`snare:rimshot`) never change once created. Display names can.
- The app is the editor. The plugin has the built-in maps and can load the app's project file; it never edits maps.

## Decisions

- VST3 only. VST3 has no MIDI-effect type, so the plugin is an instrument with silent audio output. No AU, because Reaper doesn't pass MIDI out of AU plugins.
- Each kit's output channel is its position in the project's kit list, for the first 16. Later kits in use take the lowest free channel (`kitChannels`).
- A browser-based live router was dropped, because grooves play back from a DAW track.

- Sharing must be as close to frictionless as possible; the user calls it a critical feature. Other people posting their own maps is the most important part, and it must need no account from them and no work from the user. Two ways:
  - **Copy link**: the whole map is packed into the link after `#`. No server is involved.
  - **Share with everyone**: posts to the public list through `server/worker.js`, a Cloudflare Worker with a D1 database. It checks each map, limits new maps to 20 a day per address and 2,000 in total, and keeps no addresses. This replaced GitHub Discussions, because GitHub requires an account to post.
- Sharers can remove their own maps from the browser they used. The owner can remove any map: open the editor with `#owner` and enter the `ADMIN_KEY` secret set on Cloudflare. Maps the owner removes can't be posted again.
- Maps in links and on the list are packed as `DM1.` text (docs, section 8). Suggested names that weren't checked stay marked (`sug`) in links, kit files and the list.
- Note charts are read in the visitor's browser and never uploaded. EZdrummer 3 prints its charts as pictures, so text recognition is needed, not only PDF text. Plugin makers' charts must not be added to this repo.
- Everything from the service is untrusted: `readShared` cleans it. Check it in `checkMap` on the server too.
- Hosting: GitHub Pages from `main`, root folder, at https://vagend.github.io/MidiDetour/. `index.html` forwards to the app. The user has to turn Pages on in the repo settings.

## Status

- Smart merge: the app and DrumCore.h agree on 600 made-up kit pairs and on real pairs with all 160 built-in maps (January 2027). EZdrummer 3 on GGD Metal sounded good to the user; other pairs have not been judged by ear.
- Plugin source: compile-checked against JUCE 8.0.13 in November 2026 on Linux (syntax only).
- Built-in maps in the plugin: checked on 2027-01-01 by running the plugin's code in a small test program, not yet in Reaper.
- Mac build works against JUCE 9.0.5. Run in Reaper on 2027-01-01: five test items went through the plugin with its map loaded, and every note came out as expected. Not yet judged by ear.
- `CMakeLists.txt` was moved from JUCE 8.0.13 to 9.0.5 on 2026-12-29, so both build routes use the same version. A clean build with the downloaded copy also worked.

- Shared maps service: written and checked on 2026-12-30 in a browser with SQLite standing in for D1. Put on Cloudflare the same day at https://midi-detour-maps.mididetour.workers.dev, which redeploys by itself on each push to `main`.

## Next steps

The user wants the map editor going well before any plugin work.

0. Set the `ADMIN_KEY` secret on Cloudflare (16 characters or more), so the owner can remove bad maps, and check that it survives a redeploy.
1. Try it in Reaper: groove on a track, Midi Detour first in the FX chain, one kit, then cymbals split to GGD.
2. EZdrummer's grooves are ordinary .mid files in `/Library/Application Support/EZDrummer/Midi`. All 5,095 on the user's Mac were run through the EZdrummer 3 to GGD merge: only shaker and one-shot hits had no drum. Never copy them into this repo.
3. Listen to an EZdrummer 3 groove on GGD and adjust the smart merge's choices by ear.
4. Test the app's Listen button. It needs Web MIDI (Chrome or Edge, not Safari).
5. Add a per-group routing view to the app. Today that is set only in the plugin.

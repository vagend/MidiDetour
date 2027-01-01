# Drum Names: naming scheme and file formats

The spec for the files the Drum Name Assistant writes and the Midi Detour routing plugin (VST3) reads.
App: https://claude.ai/artifact/2azeBoYs4P1nQ2NS3W4UNr

## 1. Standard names

Every drum hit has one standard ID:

```
<drum-id>:<articulation-id>
```

IDs are lowercase with hyphens. Examples: `kick:hit`, `snare:rimshot`, `hihat:half-open`, `tom-rack-3:center`, `floor-tom-1:rimshot`, `crash-2:choke`, `ride:bell`.

IDs never change once created. Display names such as "Rack tom 3 · Rimshot" can be renamed freely. Kit files store only IDs, so renaming a display name breaks nothing.

### Built-in drums and articulations

The merge in section 2 goes further than the last column, which it uses only for drums outside its own rules.

| Drum ID | Articulations | If drum missing, use |
|---|---|---|
| kick | hit | — |
| snare | center, edge, rimshot, rim-only, sidestick, flam, ruff, zone-trigger | — |
| hihat | closed-tip, closed-edge, tight-tip, tight-edge, half-open, open, open-1 … open-5, open-tip-0 … open-tip-5, open-edge-0 … open-edge-5, pedal, foot-splash, tip-trigger, edge-trigger | — |
| tom-rack-1 … tom-rack-4 | center, rimshot, rim-only | the next lower rack tom, then the next one down |
| floor-tom-1 … floor-tom-3 | center, rimshot, rim-only | the next lower floor tom, then the next one down |
| ride | bow, edge, bell, choke | — |
| crash-1 … crash-4 | hit, bow, choke | the next lower crash, then the next one down |
| china-1, china-2 | hit, bow, choke | china-2 → china-1 |
| splash-1, splash-2 | hit, bow, choke | splash-2 → splash-1 |
| stack-1 | hit, bow, choke | china-1 |
| cowbell, tambourine, shaker, one-shot | hit | — |

Articulation fallbacks (within the same drum):
- snare: edge, rimshot, flam and ruff → center. rim-only → sidestick, then rimshot, then center. sidestick → rim-only, then rimshot, then center.
- hihat: closed-edge → closed-tip. tight-tip → closed-tip. tight-edge → closed-edge, then tight-tip, then closed-tip. half-open → open, then closed-edge. open → half-open. foot-splash → open, then pedal. pedal has no fallback.
- toms: rimshot → center. rim-only → rimshot, then center.
- ride: edge and bell → bow. choke has no fallback.
- hi-hat levels: 0 is barely open and 5 is fully open. `open-3` is for plugins that don't tell tip and edge apart. Their `fb` is open, but the merge goes by openness (section 2).
- cymbal choke has no fallback, so it stays silent rather than crashing.

### One map per kit

A map describes one kit completely and never mentions another. Name every note the plugin has with its own articulation, even when the kits at hand can't play it: merging two articulations in a map loses them for every other kit. Fitting one kit to another happens only in section 2, when two maps are paired, and changes neither map.

- `tip-trigger` and `edge-trigger` are hi-hat hits whose openness follows the pedal controller. `zone-trigger` is a snare hit placed by a controller.

## 2. The smart merge

Decides what every name in one kit plays on another, looking at both kits together, with no input needed. `mergePlan` in the app and `mergePlan` in `Source/DrumCore.h` are the same logic. For each name the source kit uses:

0. A user's own choice (from the merge plan) beats everything below. `-` means silent.
1. **Same name:** if the target has the exact ID, use it.
2. **Same drum:** a drum both kits have stays itself. Only the articulation changes (step 4).
3. **Missing drum:** pick one for the whole drum, so all its articulations go to the same place.
   - **Toms** keep their order from high to low (rack 1-4, then floor 1-3). Each missing tom goes to the nearest one. A tom is shared only when that beats using a more distant free one.
   - **Crash, china, splash, stack** go to a cymbal of the same kind, then to other kinds in a set order. Within a kind, the least used cymbal wins, then the nearest number.
   - **Ride** goes to the closed hi-hat, then a crash. **Hi-hat** goes to the ride. **Cowbell** goes to the ride bell, then a sidestick. **Tambourine** and **shaker** go to each other, then to the closed hi-hat. A **one-shot** can be any sound, so it stays silent unless the other kit has one.
   - Any other drum uses its `fb` list.
4. **Missing articulation:**
   - **Open hi-hats** go to the nearest openness. The same number counts as equally open, so Open 2 plays Open 2, and anything above the kit's highest level plays the highest. Tip or edge breaks ties.
   - **Hi-hat pedal** goes to a tight or closed hit. **Foot splash** goes to a slightly open hit, then the pedal.
   - **Everything else** uses the articulation's `fb` list, then any other hit on that drum.
   - **Mutes** (`choke`) only go to the mute of the cymbal that plays the hit. Without one they stay silent, because a full hit would ring out.

When the target kit has several notes for the resolved ID, play its **main** note. When the target kit is the source kit, the original note passes through unchanged.

## 3. Kit file (`*.drumnames.json`)

```json
{
 "format": "drum-names-kit",
 "version": 1,
 "name": "GGD One Kit Wonder: Metal",
 "vendor": "GetGood Drums",
 "notes": [
  {"note": 24, "name": "Kick", "std": "kick:hit", "main": true},
  {"note": 22, "name": "Kick Alt", "std": "kick:hit", "main": false}
 ]
}
```

- `note`: MIDI note number, 0–127.
- `name`: the plugin's own name for the note.
- `std`: the standard ID, or `""` if not yet named. Notes without a name are dropped when routing.
- `sug` (optional): `true` if the standard name is a guess nobody has checked yet. Left out otherwise, including when the plugin's own name says plainly which drum it is, such as "Snare Rimshot" (`sure` in the app).
- `main`: exactly one note per `std` is main, and that is the note other kits trigger. All notes with the same `std` are accepted as input.

## 4. Standard file

```json
{"format": "drum-names-standard", "version": 1,
 "parts": [{"id": "snare", "name": "Snare", "group": "Snare", "fb": [],
   "arts": [{"id": "rimshot", "name": "Rimshot", "fb": ["center"]}]}]}
```

`fb` on a part lists drum IDs. `fb` on an articulation lists articulation IDs within that drum. Both are in order.

## 5. Merge plan (export from Merge check)

```json
{"format": "drum-names-merge", "version": 1,
 "source": "EZdrummer 3 Main Room", "target": "GGD One Kit Wonder: Metal",
 "notes": [{"in": 40, "std": "snare:rimshot", "out": 26, "playsAs": "snare:center", "how": "fallback"}]}
```

`how` is one of: `exact`, `fallback`, `chosen` (user override), `silent`, `none` (dropped), `unnamed` (source note had no standard name). `out` is `null` when nothing plays.

## 6. Project file

`drum-names-project` (version 1) holds `std` (parts), `kits` (each with `rows`: note, name, std, main), `src`, `tgt`, `ovr` and `oct`. Overrides are keyed `"<srcKitId>><tgtKitId>"`, then by standard ID, with a value of a target standard ID or `-` for silent. `oct` is the note-name convention: `C3` (C3 = 60) or `C4` (C4 = 60).

## 7. Midi Detour plugin (v0.1)

- Format: VST3 only, built with JUCE 9.0.5 via CMake. VST3 has no MIDI-effect type, so it is an "instrument" with MIDI in, MIDI out and a silent stereo output. No AU: Reaper doesn't pass MIDI out of AU plugins.
- Input: one project file (section 6), loaded from the plugin window and saved inside the DAW project.
- Choices in the plugin: source kit, default target kit, and a target kit per drum group (Kick, Snare, Hi-hat, Toms, Cymbals, Percussion).
- Output channel for each kit = its position in the project's kit list (1-based, max 16).
- Note-offs always follow their note-on's mapping. Polyphonic aftertouch is translated like notes. Controllers and pitch bend are copied to every kit channel in use.
- The matching logic (Source/DrumCore.h) is plain C++ and is checked against the app by `test/run.sh`, on the built-in maps and on made-up kits.

## 8. Packed kit (links and shared posts)

`DM1.` followed by base64url (no padding) of raw-deflated UTF-8 JSON: `{"n": name, "d": vendor, "r": [[note, name, std, main, sug], ...]}`, with `main` as 1 or 0. `sug` is 1 for an unchecked suggestion and left out otherwise. It holds the same data as a kit file (section 3).

- Link: `https://vagend.github.io/MidiDetour/#DM1.…`
- Shared list: the `map` field in the service's requests and replies (server/worker.js).
- Readers must cap the unpacked size (the app stops at 1 MB, the service at 200 KB) and check every ID, because the text can come from anyone.

## Open items

- The plugin builds and installs on an M5 MacBook Pro but has not been run in Reaper.
- The ▶ Listen button in the app (sends MIDI out to audition notes) is untested.
- The app has no per-group routing view yet. Routing to several kits is set in the plugin only.

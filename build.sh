#!/bin/bash
# Builds the Midi Detour VST3 and installs it for Reaper. Run from Terminal:  ./build.sh
set -e
cd "$(dirname "$0")"
if ! xcode-select -p >/dev/null 2>&1; then
  echo "Apple's command line tools are missing. Run:  xcode-select --install   then run this again."; exit 1
fi
if ! command -v cmake >/dev/null 2>&1; then
  echo "CMake is missing. Install it with Homebrew:  brew install cmake   (or from cmake.org), then run this again."; exit 1
fi
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 8
plugin="$HOME/Library/Audio/Plug-Ins/VST3/Midi Detour.vst3"
if [ -d "$plugin" ]; then
  codesign --force --deep -s - "$plugin"
  echo; echo "Installed: $plugin"; echo "In Reaper: Options > Preferences > Plug-ins > VST > Re-scan."
else
  echo "Built, but it wasn't copied to $plugin. Look in build/MidiDetour_artefacts/Release/VST3."
fi

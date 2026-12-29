#!/bin/bash
# Double-click to build the Midi Detour plugin on this Mac and install it for Reaper.
# JUCE is downloaded the first time, and CMake must be installed.
# Optional: to reuse copies you already have, put one line in a file named local-build-path.txt
# next to this one: the path of a folder holding JUCE/ and cmake/CMake.app. Git ignores that file,
# and nothing in that folder is changed.
set -uo pipefail
cd "$(dirname "$0")" || exit 1

SHARED=""
[ -f local-build-path.txt ] && IFS= read -r SHARED < local-build-path.txt
LOG="build/build.log"
PLUGIN="$HOME/Library/Audio/Plug-Ins/VST3/Midi Detour.vst3"

say() { printf '\n== %s\n' "$*"; }
finish() { [ -t 0 ] && read -r -p "Press Return to close." _; exit "$1"; }
fail() { printf '\n!! %s\n' "$*"; finish 1; }

xcode-select -p >/dev/null 2>&1 || fail "Apple's command line tools are missing. Install Xcode, then run this again."
if command -v cmake >/dev/null 2>&1; then CMAKE="cmake"; else CMAKE="$SHARED/cmake/CMake.app/Contents/bin/cmake"; fi
[ -x "$(command -v "$CMAKE")" ] || fail "CMake not found. Install it from cmake.org, then run this again."

mkdir -p build
ARGS=(-S . -B build -DCMAKE_BUILD_TYPE=Release)
if [ -n "$SHARED" ] && [ -f "$SHARED/JUCE/CMakeLists.txt" ]; then
  say "Using the JUCE copy in $SHARED."
  ARGS+=("-DFETCHCONTENT_SOURCE_DIR_JUCE=$SHARED/JUCE")
else
  say "JUCE will be downloaded the first time."
fi

say "Setting up..."
"$CMAKE" "${ARGS[@]}" >"$LOG" 2>&1 || { tail -30 "$LOG"; fail "Setup failed. The details are in $LOG."; }

say "Building. The first build takes a few minutes..."
"$CMAKE" --build build --config Release --parallel "$(sysctl -n hw.ncpu)" >>"$LOG" 2>&1 \
  || { grep -iE "error" "$LOG" | head -30; fail "Build failed. The details are in $LOG."; }

[ -d "$PLUGIN" ] || fail "It built, but the plugin wasn't found at $PLUGIN. The details are in $LOG."
codesign --force --deep --sign - "$PLUGIN" >>"$LOG" 2>&1 || fail "Couldn't sign the plugin. The details are in $LOG."
echo "INSTALLED OK" >>"$LOG"

say "Done. Installed: $PLUGIN"
echo "In Reaper: Options > Preferences > Plug-ins > VST > Re-scan. It's listed as an instrument."
finish 0

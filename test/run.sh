#!/bin/bash
# Checks Source/DrumCore.h against the app's saved results. Needs only a C++ compiler, not JUCE.
set -e
cd "$(dirname "$0")/.."
out="$(mktemp -d)"
c++ -std=c++17 -Wall -o "$out/test" test/test.cpp
result="$("$out/test")" || { echo "$result"; exit 1; }
echo "$result"
if echo "$result" | grep -q ": 0 notes compared"; then echo "FAILED: test/expected.json was not read"; exit 1; fi

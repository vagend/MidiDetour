#!/bin/bash
# Rebuilds the test data and kits/ from the app, after a change to the names, the built-in maps or the smart merge. macOS only.
set -e
cd "$(dirname "$0")/.."
osascript -l JavaScript test/make-cases.js

#!/bin/bash
# Builds the TamaPoke desktop emulator from the real firmware sources.
#
#   bash tools/emu/build.sh && tools/emu/tamapoke-emu
#
# Needs SDL2 (brew install sdl2 / apt install libsdl2-dev). Nothing else: the
# hardware is stubbed, so the Arduino toolchain is not required.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
cd "$HERE"

if ! command -v sdl2-config >/dev/null 2>&1; then
  echo "SDL2 not found. macOS: brew install sdl2   Debian: apt install libsdl2-dev" >&2
  exit 1
fi

# The Arduino build generates function prototypes for the .ino automatically;
# a plain g++ build does not, and the sketch calls plenty of functions before
# defining them. Regenerated every build so it can never go stale.
source "$HERE/sources.sh"
prepareSketch
g++ "${CXXFLAGS_COMMON[@]}" \
  $(sdl2-config --cflags) \
  -o tamapoke-emu \
  "${EMU_SOURCES[@]}" \
  $(sdl2-config --libs)

echo "built: $HERE/tamapoke-emu"

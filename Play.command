#!/bin/bash
# Finder starts a shell outside the checkout. Keep assets and saves with the game.
set -e
cd "$(dirname "$0")"
export PATH="$PATH:/opt/homebrew/bin:/usr/local/bin"
if [[ ! -s tools/sdcard/mons/thumbs.bin ]]; then
  python3 tools/unpack_sd.py
fi
if [[ ! -x tools/emu/tamapoke-emu ]]; then
  bash tools/emu/build.sh
fi
exec tools/emu/tamapoke-emu --scale 2

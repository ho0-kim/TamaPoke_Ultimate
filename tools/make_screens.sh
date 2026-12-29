#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
python3 tools/unpack_sd.py
bash tools/emu/build.sh
python3 tools/guide_screens.py

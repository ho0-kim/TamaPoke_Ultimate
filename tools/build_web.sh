#!/usr/bin/env bash
# Build the round 1.75" or the experimental 2.06" target into the local installer.
set -euo pipefail
cd "$(dirname "$0")/.."
board="${1:-175}"
flags=(--warnings default --clean)
# Keep compiler diagnostics portable in binaries served by the installer.
maps=""
for root in "$HOME" /private/var/folders /tmp /private/tmp "${TMPDIR:-/tmp}" "$PWD" \
            "$(arduino-cli config get directories.data)" "$(arduino-cli config get directories.user)"; do
  [[ -n "$root" ]] || continue
  maps+=" \"-ffile-prefix-map=$root=firmware\""
done
flags+=(--build-property "compiler.c.extra_flags=$maps")
case "$board" in
  175) manifest=web/manifest.json ;;
  206) manifest=web/manifest-206.json
       maps+=" -DTP_BOARD_206"
       flags+=(--library "$PWD/third_party/Arduino_DriveBus") ;;
  *) echo "Usage: bash tools/build_web.sh [175|206]" >&2; exit 2 ;;
esac
fqbn='esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB'
mkdir -p "build/$board/TamaPoke"
sketch="$PWD/build/$board/TamaPoke"
out="$PWD/build/$board/output"
# A real sketch folder is required by arduino-cli. Drop obsolete staged
# sources if a module was renamed since the previous build.
for file in "$sketch"/*.ino "$sketch"/*.h "$sketch"/*.cpp; do
  if [[ -f "$file" && ! -f "${file##*/}" ]]; then rm "$file"; fi
done
cp ./*.ino ./*.cpp ./*.h "$sketch/"
flags+=(--build-property "compiler.cpp.extra_flags=$maps")
arduino-cli compile --fqbn "$fqbn" "${flags[@]}" --output-dir "$out" "$sketch"
python3 - "$manifest" "$out" <<'PY'
from pathlib import Path
import json
import re
import shutil
import sys

manifest, out = map(Path, sys.argv[1:])
data = json.loads(manifest.read_text())
version = re.search(r'^#define FW_VERSION "([^"]+)"', Path('TamaPoke.ino').read_text(), re.M)
data['version'] = version[1]
data['dex_count'] = int(re.search(r'^#define DEX_COUNT (\d+)', Path('dex.h').read_text(), re.M)[1])
sources = {
    0: out / 'TamaPoke.ino.bootloader.bin',
    0x8000: out / 'TamaPoke.ino.partitions.bin',
    0xe000: out / 'boot_app0.bin',
    0x10000: out / 'TamaPoke.ino.bin',
}
if not sources[0xe000].exists():
    settings = json.loads((out / 'build.options.json').read_text()) if (out / 'build.options.json').exists() else {}
    core = Path(settings.get('runtime.platform.path', ''))
    locations = [core, Path.home() / 'Library/Arduino15/packages/esp32/hardware/esp32/3.3.10',
                 Path.home() / '.arduino15/packages/esp32/hardware/esp32/3.3.10']
    sources[0xe000] = next(folder / 'tools/partitions/boot_app0.bin' for folder in locations
                           if (folder / 'tools/partitions/boot_app0.bin').exists())
parts = data['builds'][0]['parts']
if not data.get('new_install_prompt_erase') or sorted(part['offset'] for part in parts) != sorted(sources):
    raise SystemExit('Expected four separate flash partitions and an erase prompt')
for src in sources.values():
    if not src.is_file() or not src.stat().st_size:
        raise SystemExit(f'Missing firmware component: {src}')
    if any(token in src.read_bytes() for token in (b"/Users/", b"/home/", b"/private/var/folders/",
                                                  b"/Documents/Arduino/", b"/Library/Arduino15/")):
        raise SystemExit(f"Local path found in {src.name}")
for part in parts:
    target = manifest.parent / part['path']
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(sources[part['offset']], target)
manifest.write_text(json.dumps(data, indent=2) + '\n')
print(f"Built {data['name']} {data['version']} ({manifest})")
PY

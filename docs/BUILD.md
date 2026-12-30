# Build and verification

[日本語](BUILD.ja.md)

Run commands from the repository root. Use Arduino CLI and Python 3. The first installation of the ESP32 core and libraries requires internet access. The build script prepares an Arduino sketch under `build/` for each board.

## Firmware

Install the dependencies and build the round 1.75-inch model, including the 1.75-G.

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.3.10 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install "GFX Library for Arduino@1.6.9" "SensorLib@0.5.1" "XPowersLib@0.3.3" "U8g2@2.36.19"
bash tools/build_web.sh 175
```

The experimental 2.06-inch watch uses the same toolchain and the driver in `third_party/Arduino_DriveBus/`.

```sh
bash tools/build_web.sh 206
```

Both commands update installer files under `web/`. They leave the connected board untouched.

## Windows emulator

For Windows x64, use Git Bash, Python 3 and the UCRT x86_64 archive from
[LLVM-MinGW 20251104](https://github.com/mstorsjo/llvm-mingw/releases/tag/20251104).
Add the extracted `bin` directory to PATH. From the project root run

```bash
PYTHON=python bash tools/emu/build_windows.sh
python tools/emu/tests/windows_package.py build/TamaPoke-Ultimate-Windows.zip
```

The build verifies the SDL2 download, compiles the GUI, checks the installer
packs and creates a ZIP with fresh graphics. Cross-builds use the matching
LLVM-MinGW archive for the host and `python3` by default. The package test
can run under Wine on a non-Windows host.

The [Windows emulator workflow](../.github/workflows/windows.yml) runs on
pushes to main, pull requests targeting main, `v*` tags, manual dispatch and
published releases. It tests the extracted ZIP on Windows before uploading
it as an artifact. Only a published release triggers the attachment step.
It leaves existing release assets in place.

## Tests

- Run `python3 tools/unpack_sd.py` to extract the bundled packs, then `HOST_ONLY=1 bash tools/emu/tests/run.sh` for the host suites. Add `passport` to focus on travel, excavation and the field guide. The emulator requires SDL2.
- Run `python3 tools/check_installer.py` with Node.js 18 or later. It checks scripts, guide data, packs, flash layouts, firmware versions, save validation and simulated USB failures.
- Run `python3 tools/check_standalone.py` to test the Git index. It scans staged files and checks generation, installation assets, pack extraction and emulator rendering in a temporary checkout. Add `--firmware` to compile both boards there. The test uses no sibling checkout or existing build folder.

## Regenerate data

The repository includes the headers required to build. Use the generators when their inputs change.

- **Battle scenes** — `python3 tools/gen_backs.py` losslessly compresses the 20 images in `tools/backs/` into `backs.h`. Run `HOST_ONLY=1 bash tools/emu/tests/run.sh arena` to compare RGB565 pixels. The update from 1.7.2 to 1.7.3 needs no microSD pack transfer.
- **Species** — Additional species records and learnsets are in `third_party/precious/`. Run `python3 tools/gen_dex.py` for the shared Pokédex and travel tables, then `python3 tools/gen_moves.py` and `python3 tools/gen_habitats.py` for moves and habitats.
- **Evolution** — Edit routes in `tools/evolutions.csv` and item names in `tools/evolution_items.csv`. Append new item IDs because existing saves use them as inventory slots. Regenerate the Pokédex and moves, then run `python3 tools/gen_evolutions.py` and `python3 tools/gen_cjk.py`.
- **Time and weather** — Run `python3 tools/gen_weather_places.py` for cities and `python3 tools/gen_timezones.py` for time zones. The latter requires Python 3.9 or later and the host's IANA time zone database. Results can vary with its version.

Compare generated files with their inputs using these commands. Omit `--check` to regenerate the corresponding files.

```sh
python3 tools/gen_dex.py --check
python3 tools/gen_evolutions.py --check
python3 tools/gen_species_names.py --check
python3 tools/gen_move_names.py --check
python3 tools/gen_cjk.py --check
python3 tools/gen_guide.py --check
```

Optional asset collection tools such as `pack_pmd.py`, `gen_avatars.py`, `gen_badges.py`, `gen_music.py`, `gen_cries.py` and the external comparison tool `verify_rosters.py` contact third-party servers. Standard builds, installation and tests use bundled files. Internet time and live weather require a connection.

## Player guide

Open `web/guide/index.html` directly to read offline. To test USB installation locally, run the following command from the repository root and open [the local installer](http://127.0.0.1:8000/) in desktop Chrome or Edge.

```sh
python3 -m http.server 8000 --bind 127.0.0.1 --directory web
```

On pushes to `main`, the [Pages workflow](../.github/workflows/pages.yml) checks the installer and guide, extracts the packs and publishes only `web/`. Keep site links relative to support the project subdirectory.

- `python3 tools/gen_guide.py` rebuilds the device labels, region names, minigames, moves, learnsets and evolution references. Run it after changing the corresponding firmware tables or the labels referenced by the site.
- `bash tools/make_screens.sh` captures all nine languages with disposable emulator saves. It requires SDL2.

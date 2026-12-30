# TamaPoke desktop emulator

[日本語](README.ja.md)

Runs the **real firmware** on your computer, in a window you can click.

## Windows x64

Download **TamaPoke-Ultimate-Windows.zip** from [Releases](https://github.com/ho0-kim/TamaPoke_Ultimate/releases)
or the artifacts of a successful [Windows emulator run](https://github.com/ho0-kim/TamaPoke_Ultimate/actions/workflows/windows.yml).
Extract everything to a writable folder and double-click `TamaPoke.exe`.
Keep `SDL2.dll` and `mons/` beside it. The game saves to `tamapoke.nvs` in
that folder on normal exit. Copy the save into a new installation before playing.
New games start in English. Use `.\Play.bat --scale 1` in PowerShell for a smaller window.
The GUI build has no serial terminal. See [Build and verification](../../docs/BUILD.md#windows-emulator)
to build the ZIP yourself.

## macOS and Linux

Requires SDL2. Run these commands from the project root.

```bash
brew install sdl2          # macOS   (Debian: apt install libsdl2-dev)
python3 tools/unpack_sd.py
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2 --fast 60
```

It compiles `TamaPoke.ino`, `pet.cpp`, `i18n.cpp` and `party.cpp` **unmodified**.
Only the hardware layer is replaced, so what you see is what the panel draws —
the same 466×466 RGB565 framebuffer, the same 5×7 font, the same code paths.

## Why

The firmware is otherwise only testable by flashing a board and squinting at it.
This gives you a UI you can iterate on in seconds, and it makes layout mistakes
(text running off the round bezel, bars overflowing) obvious before they reach
hardware. The game logic can also be driven headlessly — see *Headless* below.

**It is not a substitute for the real thing.** Timing, touch behaviour, DMA
tearing, PSRAM pressure, audio and battery all only exist on the board.

## Using it

| | |
|---|---|
| **Click** | touch |
| **Drag** | swipe (gestures resolve on release, as on the device) |
| **Hold 3 s** on the pet | the release dialog |
| **Type in the terminal** (macOS and Linux) | the serial console — `STATS`, `IV 31 31 31 31`, `EGG 150 1`, `PARTY`, `LVL 73`, `WIPE`… |
| **Esc** or close the window | quit (state is saved) |

Pixels outside the round bezel are **dimmed**, not hidden: the framebuffer is
square but the panel is a circle, so this shows you exactly what would be
clipped on real hardware.

### Options

| Flag | Meaning |
|---|---|
| `--scale N` | window zoom (default 2) |
| `--fast N` | run the clock N× faster — `--fast 60` turns an in-game minute into a second, so three days take about 72 minutes. The speed-up is **suspended while you are touching the panel**: the firmware times taps and swipes off the same `millis()`, so scaling it during a gesture would shrink the tap window (`dt < 1500`) to `1500/N` real ms and make the screen unclickable |
| `--save FILE` | override `tamapoke.nvs` (beside the Windows executable or in the current directory on macOS and Linux) |
| `--wipe` | delete the save first |
| `--sprites DIR` | override `mons` beside the Windows executable or `tools/sdcard/mons` on macOS and Linux |

### Headless captures

Renders one screen to a PPM and exits — no display needed, so it works over SSH
and in CI:

```bash
d=$(mktemp -d)
tools/emu/tamapoke-emu --save "$d/shot.nvs" --shot btlmoves --lvl 73 --iv 31 --dex 149 --out "$d/shot.ppm"
sips -s format png "$d/shot.ppm" --out "$d/shot.png"  # macOS
```

`--shot` accepts `battles`, `trainers`, `gyms`, `practice`, `encounter`, `tower`, `cup`, `main`, `battle`, `profile`, `medals`, `progress`, `gallery`,
`clock` (or `clock0`…`clock4` for the first five settings pages), `menu`, `party`, `partyfull`, `egg`, `starter`. `--lvl`, `--iv` and
`--dex` set up the pet first.

Run `bash tools/make_screens.sh` to capture all nine locales into `web/screens/`.
The guide uses additional scenes including `outings`, `wallet`, `gifts`, `experience`, `evolution` and `stadium`.

## How it works

| File | Stands in for |
|---|---|
| `Arduino.h` | `random`, `String`, a `Serial` wired to stdin, and `attachInterrupt` (the SDL layer raises the touch INT by hand — the sketch gates `handleTouch` on it) |
| `clock.cpp` | `millis`, including `--fast` scaling; its own file so the headless tests link the same clock the window runs |
| `Preferences.h` | NVS, backed by a file so your pet survives restarts |
| `Arduino_GFX_Library.h` | the canvas — every primitive the sketch uses, into an RGB565 buffer |
| `TouchDrvCST.hpp` | the CST9217, fed by the mouse |
| `host_impl.cpp` | SD (reads sprites from disk), RTC, battery, audio |
| `font.cpp` | the classic 5×7 GFX glyphs, so text metrics match exactly |
| `genproto.py` | the prototypes the Arduino build normally generates for you |

Everything except `font.cpp` and `genproto.py` is a stub; the game itself is the
real thing.

`sprites` are read straight from `tools/sdcard/mons/`, so animation, shinies and
Pokédex thumbnails all work after unpacking the included bundles with `python3 tools/unpack_sd.py`.
Without them you get the `S_NO_SPRITES` path, exactly as a board with no SD card
would.

## Credits

`font.cpp` is the classic 5×7 bitmap font from **Adafruit_GFX**, © 2012 Adafruit
Industries, BSD licence — full notice at the top of that file.

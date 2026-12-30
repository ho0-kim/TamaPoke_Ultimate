# TamaPoke Ultimate

**English** · [한국어](README.ko.md) · [日本語](README.ja.md) · [简体中文](README.zh-CN.md) · [Español](README.es.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Português](README.pt.md)

> **TamaPoke Ultimate is an unofficial, non-commercial Pokémon fan project.**

## A pocket companion for your daily walks

Hatch your first egg over breakfast. Take a walk at lunch to earn a dig ticket. Tonight, bring your team to the Gym. Tomorrow, keep raising the same partner or give another egg a turn.

<img src="web/screens/en/main.png" width="23%" alt="Home"> <img src="web/screens/en/passport.png" width="23%" alt="Travel log"> <img src="web/screens/en/btlmoves.png" width="23%" alt="Battle"> <img src="web/screens/en/gallery.png" width="23%" alt="Pokédex">

**1,025 Pokémon · 9 regions · 36 minigames · 9 languages**

## Start playing

Waveshare ESP32-S3-Touch-AMOLED **1.75″ / 1.75-G** · 2.06″ (β)

[![Install](docs/buttons/install-en.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/?lang=en)  [![Player guide](docs/buttons/guide-en.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=en)

[Evolution](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=en#evolution) · [DEX 1025](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=en#dex) · [Move finder](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=en#moves)

On desktop Chrome or Edge, choose the board and install at least one region on a FAT32 microSD. Back up before updating and leave **Erase device** unchecked.

## Try it on your computer

Windows x64 · Extract **TamaPoke-Ultimate-Windows.zip** from [Releases](https://github.com/ho0-kim/TamaPoke_Ultimate/releases) or [Actions](https://github.com/ho0-kim/TamaPoke_Ultimate/actions/workflows/windows.yml), then open `TamaPoke.exe`.

macOS · `brew install sdl2` → [Play.command](Play.command)

Linux · `libsdl2-dev` · [SDL2 Emulator](tools/emu/README.md) · [Build & test](docs/BUILD.md)

```sh
python3 tools/unpack_sd.py
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2
```

## Sources

Based on the source and installer packs of Fun Pack `0b189ad`, with mining rules and field guide data from Precious Edition `9424e31`.

Contributions, design references and third-party licenses · socquique, DylanPDao, ShadowEnemyx, MuMuu · [CREDITS.md](CREDITS.md)

Code and sprite terms · [LICENSE](LICENSE)

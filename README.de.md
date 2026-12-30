# TamaPoke Ultimate

[English](README.md) · [한국어](README.ko.md) · [日本語](README.ja.md) · [简体中文](README.zh-CN.md) · [Español](README.es.md) · [Français](README.fr.md) · **Deutsch** · [Italiano](README.it.md) · [Português](README.pt.md)

> **TamaPoke Ultimate ist ein inoffizielles, nicht kommerzielles Pokémon-Fanprojekt.**

## Ein kleiner Begleiter für deine Spaziergänge

Brüte beim Frühstück dein erstes Ei aus. Sammle beim Mittagsspaziergang ein Grabungsticket und fordere abends die Arena heraus. Morgen entscheidest du, ob du deinen Partner behältst oder ein neues Ei holst.

<img src="web/screens/de/main.png" width="23%" alt="Start"> <img src="web/screens/de/passport.png" width="23%" alt="Reisepass"> <img src="web/screens/de/btlmoves.png" width="23%" alt="Kampf"> <img src="web/screens/de/gallery.png" width="23%" alt="Pokédex">

**1.025 Pokémon · 9 Regionen · 36 Minispiele · 9 Sprachen**

## Losspielen

Waveshare ESP32-S3-Touch-AMOLED **1.75″ / 1.75-G** · 2.06″ (β)

[![Installieren](docs/buttons/install-de.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/?lang=de)  [![Spielanleitung](docs/buttons/guide-de.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=de)

[Entwicklung](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=de#evolution) · [DEX 1025](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=de#dex) · [Attacken](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=de#moves)

Wähle das Board in Chrome oder Edge und installiere eine Region auf der FAT32-Karte. Sichere vor Updates den Spielstand und lass **Erase device** deaktiviert.

## Am Computer spielen

Windows x64 · **TamaPoke-Ultimate-Windows.zip** unter [Releases](https://github.com/ho0-kim/TamaPoke_Ultimate/releases) oder [Actions](https://github.com/ho0-kim/TamaPoke_Ultimate/actions/workflows/windows.yml) herunterladen, vollständig entpacken und `TamaPoke.exe` öffnen.

macOS · `brew install sdl2` → [Play.command](Play.command)

Linux · `libsdl2-dev` · [SDL2 Emulator](tools/emu/README.md) · [Build und Tests](docs/BUILD.md)

```sh
python3 tools/unpack_sd.py
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2
```

## Quellen

Grundlage sind Code und Pakete von Fun Pack `0b189ad` sowie Grabungsregeln und Pokédex-Daten von Precious Edition `9424e31`.

Beiträge, Vorbilder und Drittlizenzen · socquique, DylanPDao, ShadowEnemyx, MuMuu · [CREDITS.md](CREDITS.md)

Bedingungen für Code und Sprites · [LICENSE](LICENSE)

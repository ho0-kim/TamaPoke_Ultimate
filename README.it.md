# TamaPoke Ultimate

[English](README.md) · [한국어](README.ko.md) · [日本語](README.ja.md) · [简体中文](README.zh-CN.md) · [Español](README.es.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · **Italiano** · [Português](README.pt.md)

> **TamaPoke Ultimate è un progetto non ufficiale e non commerciale creato dai fan di Pokémon.**

## Un compagno tascabile per le tue passeggiate

Fai schiudere il primo Uovo a colazione. Con una passeggiata guadagna un biglietto per gli scavi. Stasera sfida la palestra con la tua squadra. Domani scegli se continuare insieme o prendere un altro Uovo.

<img src="web/screens/it/main.png" width="23%" alt="Home"> <img src="web/screens/it/passport.png" width="23%" alt="Passaporto"> <img src="web/screens/it/btlmoves.png" width="23%" alt="Lotta"> <img src="web/screens/it/gallery.png" width="23%" alt="Pokédex">

**1.025 Pokémon · 9 regioni · 36 minigiochi · 9 lingue**

## Inizia a giocare

Waveshare ESP32-S3-Touch-AMOLED **1.75″ / 1.75-G** · 2.06″ (β)

[![Installa](docs/buttons/install-it.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/?lang=it)  [![Guida](docs/buttons/guide-it.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=it)

[Evoluzione](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=it#evolution) · [DEX 1025](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=it#dex) · [Mosse](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=it#moves)

Scegli la scheda in Chrome o Edge e installa una regione sulla microSD FAT32. Salva prima di aggiornare e non selezionare **Erase device**.

## Prova sul computer

Windows x64 · Scarica **TamaPoke-Ultimate-Windows.zip** da [Releases](https://github.com/ho0-kim/TamaPoke_Ultimate/releases) o [Actions](https://github.com/ho0-kim/TamaPoke_Ultimate/actions/workflows/windows.yml), estrai tutto e apri `TamaPoke.exe`.

macOS · `brew install sdl2` → [Play.command](Play.command)

Linux · `libsdl2-dev` · [SDL2 Emulatore](tools/emu/README.md) · [Build e test](docs/BUILD.md)

```sh
python3 tools/unpack_sd.py
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2
```

## Fonti

Basato su codice e pacchetti di Fun Pack `0b189ad`, con regole di scavo e dati di Precious Edition `9424e31`.

Contributi, riferimenti e licenze di terzi · socquique, DylanPDao, ShadowEnemyx, MuMuu · [CREDITS.md](CREDITS.md)

Condizioni del codice e degli sprite · [LICENSE](LICENSE)

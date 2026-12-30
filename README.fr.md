# TamaPoke Ultimate

[English](README.md) · [한국어](README.ko.md) · [日本語](README.ja.md) · [简体中文](README.zh-CN.md) · [Español](README.es.md) · **Français** · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Português](README.pt.md)

> **TamaPoke Ultimate est un projet non officiel et non commercial créé par des fans de Pokémon.**

## Un compagnon de poche pour vos balades

Faites éclore votre premier Œuf au petit déjeuner. À midi, gagnez un ticket de fouille en marchant. Ce soir, défiez l’Arène avec votre équipe. Demain, gardez votre partenaire ou accueillez un nouvel Œuf.

<img src="web/screens/fr/main.png" width="23%" alt="Accueil"> <img src="web/screens/fr/passport.png" width="23%" alt="Passeport"> <img src="web/screens/fr/btlmoves.png" width="23%" alt="Combat"> <img src="web/screens/fr/gallery.png" width="23%" alt="Pokédex">

**1 025 Pokémon · 9 régions · 36 mini-jeux · 9 langues**

## Commencer

Waveshare ESP32-S3-Touch-AMOLED **1.75″ / 1.75-G** · 2.06″ (β)

[![Installer](docs/buttons/install-fr.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/?lang=fr)  [![Guide](docs/buttons/guide-fr.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=fr)

[Évolution](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=fr#evolution) · [DEX 1025](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=fr#dex) · [Capacités](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=fr#moves)

Dans Chrome ou Edge, choisissez la carte et installez une région sur microSD FAT32. Sauvegardez avant la mise à jour et laissez **Erase device** décoché.

## Essayer sur ordinateur

Windows x64 · Téléchargez **TamaPoke-Ultimate-Windows.zip** depuis [Releases](https://github.com/ho0-kim/TamaPoke_Ultimate/releases) ou [Actions](https://github.com/ho0-kim/TamaPoke_Ultimate/actions/workflows/windows.yml), extrayez tout et ouvrez `TamaPoke.exe`.

macOS · `brew install sdl2` → [Play.command](Play.command)

Linux · `libsdl2-dev` · [SDL2 Émulateur](tools/emu/README.md) · [Compilation et tests](docs/BUILD.md)

```sh
python3 tools/unpack_sd.py
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2
```

## Crédits

Basé sur le code et les packs de Fun Pack `0b189ad`, avec les règles de fouille et les données de Precious Edition `9424e31`.

Contributions, références et licences tierces · socquique, DylanPDao, ShadowEnemyx, MuMuu · [CREDITS.md](CREDITS.md)

Conditions du code et des sprites · [LICENSE](LICENSE)

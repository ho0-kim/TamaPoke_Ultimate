# TamaPoke Ultimate

[English](README.md) · [한국어](README.ko.md) · [日本語](README.ja.md) · [简体中文](README.zh-CN.md) · **Español** · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Português](README.pt.md)

> **TamaPoke Ultimate es un proyecto no oficial y sin fines comerciales creado por fans de Pokémon.**

## Un compañero de bolsillo para tus paseos

Abre tu primer huevo al desayunar. Sal a caminar para ganar un pase de excavación. Esta noche reta al gimnasio con tu equipo. Mañana puedes seguir con tu compañero o elegir otro huevo.

<img src="web/screens/es/main.png" width="23%" alt="Inicio"> <img src="web/screens/es/passport.png" width="23%" alt="Pasaporte"> <img src="web/screens/es/btlmoves.png" width="23%" alt="Combate"> <img src="web/screens/es/gallery.png" width="23%" alt="Pokédex">

**1.025 Pokémon · 9 regiones · 36 minijuegos · 9 idiomas**

## Empieza a jugar

Waveshare ESP32-S3-Touch-AMOLED **1.75″ / 1.75-G** · 2.06″ (β)

[![Instalar](docs/buttons/install-es.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/?lang=es)  [![Guía](docs/buttons/guide-es.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=es)

[Evolución](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=es#evolution) · [DEX 1025](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=es#dex) · [Movimientos](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=es#moves)

Elige la placa en Chrome o Edge e instala una región en una microSD FAT32. Guarda antes de actualizar y deja **Erase device** sin marcar.

## Juega en tu ordenador

Windows x64 · Descarga **TamaPoke-Ultimate-Windows.zip** de [Releases](https://github.com/ho0-kim/TamaPoke_Ultimate/releases) o [Actions](https://github.com/ho0-kim/TamaPoke_Ultimate/actions/workflows/windows.yml), extrae todo y abre `TamaPoke.exe`.

macOS · `brew install sdl2` → [Play.command](Play.command)

Linux · `libsdl2-dev` · [SDL2 Emulador](tools/emu/README.md) · [Compilar y probar](docs/BUILD.md)

```sh
python3 tools/unpack_sd.py
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2
```

## Créditos

Basado en el código y los paquetes de Fun Pack `0b189ad`, con las reglas de minería y los datos de Precious Edition `9424e31`.

Contribuciones, diseños y licencias de terceros · socquique, DylanPDao, ShadowEnemyx, MuMuu · [CREDITS.md](CREDITS.md)

Condiciones del código y los sprites · [LICENSE](LICENSE)

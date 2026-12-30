# TamaPoke Ultimate

[日本語](CREDITS.ja.md)

The starting tree is botero50/TamaPoke 0b189ad (Fun Pack 1.70). Its original credits follow.
The expedition passport connects ShadowEnemyx-style walking goals and the travel book concept
from MuMuu with Fun Pack trips, stadium events, and the gym road. The new passport and guide UI
were written for Ultimate. The existing care, party, box and battle code comes through the
socquique and DylanPDao lineage described below.

The home walking range, depth scaling, biome effects and SD layout build on
[botero50 Fun Pack 1.71](https://github.com/botero50/TamaPoke/commit/6d8c81d)
and its [55-picture pack layout](https://github.com/botero50/TamaPoke/commit/38252fe).
The firmware and tooling retain the MIT notices in [LICENSE](LICENSE).
Ultimate keeps its existing 36 habitats and 12 special scenes. Its seven new
landscapes are drawn from scratch by [biome_art.py](tools/biome_art.py).
The source PNGs from Fun Pack are not included.

The two travel modes and their shared atlas were inspired by the idea of daily
travel in [MuMuu](https://github.com/Mu-Muu/TamaPoke). Ultimate generates the 201
stops locally using its own terrain palettes, landmark designs and names.
No external travel map files are required.

The excavation logic in mina.cpp and mina.h and the additional field guide data are adapted from
foulusama37/TamaPoke 9424e31 (Precious Edition). Its MIT notice is in LICENSE-Precious.
The new tile definitions and rewards use Ultimate's inventory. The extra guide records are
derived from rows 810–1025 of [dex.h](https://github.com/foulusama37/TamaPoke/blob/9424e319a36f1b2130272e00dd653dc938b72804/dex.h).
The [local excerpt](third_party/precious/dex_810_1025.inc) preserves the original rows.
The generator maps types and stats to Ultimate's playable dex. The bundled
[learnsets](third_party/precious/learnsets.csv) retain matching moves and levels for
those IDs from [Precious Edition moves.h](https://github.com/foulusama37/TamaPoke/blob/9424e319a36f1b2130272e00dd653dc938b72804/moves.h).
Ultimate's evolution conditions draw on the rule types, friendship threshold and
daytime window in [ShadowEnemyx](https://github.com/ShadowEnemyx/TamaPoke/tree/b91a02e)
and the evolution item system in [Precious Edition](https://github.com/foulusama37/TamaPoke/tree/9424e31).
The offline tables in `tools/evolutions.csv` and `tools/evolution_items.csv` adapt
PokéAPI's [evolution records](https://github.com/PokeAPI/pokeapi/blob/master/data/v2/csv/pokemon_evolution.csv),
[species relationships](https://github.com/PokeAPI/pokeapi/blob/master/data/v2/csv/pokemon_species.csv),
[item IDs](https://github.com/PokeAPI/pokeapi/blob/master/data/v2/csv/items.csv) and
[item names](https://github.com/PokeAPI/pokeapi/blob/master/data/v2/csv/item_names.csv).
See the [PokéAPI license](third_party/pokeapi/LICENSE.md). Ultimate supplies Portuguese item
labels, combines regional forms, preserves the #489 to #490 path and adapts special
conditions to its clock, trips, motion sensors and battle system.

The new packs include 377 sprite files for #741 and species in #810–1025 from
[Mu-Muu/TamaPoke at 7c84ddb](https://github.com/Mu-Muu/TamaPoke/tree/7c84ddb050e6c67209c5c85526b579693cd95cb5/tools/sdcard/mons).
SpriteCollab artists retain credit for their sprites. See the terms below.
Versions 1.6.0 and 1.7.0 used numbered emblems for 42 missing sprites.

Ultimate 1.7.0 changes eleven palettes in the supplied packs. The
palette swaps are listed in [pack_shinies.py](tools/pack_shinies.py). See the [SpriteCollab artist tracker](https://github.com/PMDCollab/SpriteCollab/blob/master/tracker.json)
for individual contributions.
Version 1.7.1 uses two excerpts from the supplied Precious Edition at 9424e31.
[Indexed frames](third_party/precious/frames.json) preserve 42 first frames from
[its contact sheets](https://github.com/foulusama37/TamaPoke/tree/9424e319a36f1b2130272e00dd653dc938b72804/tools/hojas).
The source project credits Pokémon Añil for the sprite material. Ultimate adds
motion sequences and custom shiny palettes. [Leader pixels](third_party/precious/leaders.json)
come from [art.h](https://github.com/foulusama37/TamaPoke/blob/9424e319a36f1b2130272e00dd653dc938b72804/art.h)
and are matched to the source roster by name. Its
[art generator](https://github.com/foulusama37/TamaPoke/blob/9424e319a36f1b2130272e00dd653dc938b72804/tools/gen_art.py)
identifies Pokémon Añil, Unbreakable Ties and Bulbagarden Archives as sources.
Ultimate crops the upper body and reduces the palette for flash storage.
These assets retain their original authorship and are separate from the SpriteCollab material.

The Galar and Paldea lineups draw on the gym tables from
[Mu-Muu](https://github.com/Mu-Muu/TamaPoke/blob/7c84ddb050e6c67209c5c85526b579693cd95cb5/gyms.h)
and [Precious Edition](https://github.com/foulusama37/TamaPoke/blob/9424e319a36f1b2130272e00dd653dc938b72804/gyms.h).
Ultimate uses regional teams, adjusted levels and its own badge designs.

The QMI8658 initialization in imu.cpp follows Precious Edition's SensorLib driver
selection and I2C address probe.

The game tilt mapping follows the screen coordinates in Waveshare's Gravitysphere demos
for [1.75](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75/blob/54816190c194c3a9cf612f85063899c89b18a776/firmware/brookesia/components/Gravitysphere/Gravitysphere.cpp#L423-L434)
and [2.06](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.06/blob/b69801e9f059a4ee1a7b7871e56bd6b99ebfe4fe/examples/factory/components/Gravitysphere/Gravitysphere.cpp#L423-L434).
The two references establish the QMI8658 axis orientation. Ultimate implements its own centering and motion rules.

## Bundled software and fonts

The Windows emulator bundles [SDL 2.32.10](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10)
under the zlib license. Its original notice is in `licenses/SDL2.txt` in the ZIP.
The UI uses [Fredoka](https://github.com/google/fonts/tree/main/ofl/fredoka)
under the [SIL Open Font License](third_party/fredoka/OFL.txt).

- The 2.06-inch board uses Xk_w’s Arduino_DriveBus 1.0.1 from the
  [Waveshare example at 3de8684](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.06/tree/3de8684cc3b27a8b6aa920157ecf399287528181/examples/arduino/libraries/Arduino_DriveBus).
  The [library](third_party/Arduino_DriveBus) includes its [GPLv3 license](third_party/Arduino_DriveBus/LICENSE).
- The installer includes the unmodified `dist/web` modules of
  [ESP Web Tools 10.4.0](https://www.npmjs.com/package/esp-web-tools/v/10.4.0)
  by the ESPHome maintainers. See the [Apache 2.0 license](web/vendor/esp-web-tools@10.4.0/LICENSE).
- The [Fusion Pixel Font 2026.09.25 release](https://github.com/TakWolf/fusion-pixel-font/releases/tag/2026.09.25)
  provides the 12 px monospaced BDF files used for Korean, Simplified Chinese and Japanese.
  [Font files and notices](third_party/fusion-pixel) include the OFL and upstream licenses.

## Battle progression and gym labels

The encounter prompts and trainer challenges take inspiration from ShadowEnemyx and Precious Edition. Leader and league names and locations adapt [MuMuu’s gym data](https://github.com/Mu-Muu/TamaPoke/blob/7c84ddb/tools/gyms_data.json) and [PokéAPI location names](https://github.com/PokeAPI/pokeapi/blob/master/data/v2/csv/location_names.csv) to Ultimate’s rosters and ordering. Portuguese uses shared international names where a local form is unavailable.

Cross-checks for European gym and city names used [WikiDex](https://www.wikidex.net/wiki/L%C3%ADder_de_gimnasio), [Poképédia](https://www.pokepedia.fr/Champion_d%27Ar%C3%A8ne), [Pokémon Central](https://wiki.pokemoncentral.it/Capopalestra), [Bisafans Galar](https://www.bisafans.de/spiele/editionen/schild-schwert/arenen.php) / [Paldea](https://www.bisafans.de/spiele/editionen/karmesin-purpur/arenaleiter.php).

## Localized species names

[PokéAPI species names](https://github.com/PokeAPI/pokeapi/blob/master/data/v2/csv/pokemon_species_names.csv)
supply the display labels for national IDs 1–1025. Portuguese shares the English column.
The four PokéAPI CSVs and their [copyright notice](third_party/pokeapi/LICENSE.md)
are in `third_party/pokeapi/`. To refresh the tables, replace the species CSV there and run
`python3 tools/gen_species_names.py`, then `python3 tools/gen_cjk.py`. Both generators
support `--check`. The generated header records the source checksum.

## Move and type names

The bundled [moves.csv](https://github.com/PokeAPI/pokeapi/blob/master/data/v2/csv/moves.csv),
[move_names.csv](https://github.com/PokeAPI/pokeapi/blob/master/data/v2/csv/move_names.csv)
and [type_names.csv](https://github.com/PokeAPI/pokeapi/blob/master/data/v2/csv/type_names.csv)
from PokéAPI supply identifiers, translations and base PP. Run `python3 tools/gen_moves.py`
to rebuild the battle table and check each type and published base power against the bundled data.
Psywave keeps Ultimate's constant power because the source has no fixed value.
The per-move PP and charge rules were compared with the foulusama37 fork. Brazilian Portuguese names in `tools/move_names_pt.csv`
follow [GameInfo’s Pokémon GO list](https://pokemon.gameinfo.io/pt-br/moves)
and [Sir’s Brazilian localization list](https://sircharizard.blogspot.com/2017/08/localizacao-pokemon-movimentos.html)
for additional moves. Run `python3 tools/gen_move_names.py` followed by
`python3 tools/gen_cjk.py`. Both accept `--check` to verify generated files.
The firmware uses its own move IDs for saves and battles. The generator matches
translations by move identifier, including Struggle for the fallback attack.

## GPS and local time

- The 1.75-G receiver uses the [Waveshare wiring](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75/blob/main/HARDWARE_REFERENCE.md)
  and the [Quectel LC76G I²C protocol](https://www.quectel.com/content/uploads/2024/02/Quectel_LC26GABLC76G_Series_I2C_Application_Note_V1.0.pdf).
- The interrupted I²C transfer recovery sequence and 128-byte reads in `gps.cpp` follow
  [Dragon Detector's LC76G driver](https://github.com/valleytechsolutions/Dragon-Detector/blob/346a07f188d4818edbbb83abadca7e377704ab48/firmware/src/wardrive.cpp).
  See [the MIT notice](LICENSE-Dragon-Detector).
- `tools/gen_timezones.py` converts the approximate geographic index from
  [@photostructure/tz-lookup 11.8.0](https://github.com/photostructure/tz-lookup) (CC0),
  bundled with its [license](third_party/tz-lookup/LICENSE). Its geographic data is based on [timezone-boundary-builder](https://github.com/evansiroky/timezone-boundary-builder)
  and [OpenStreetMap contributors](https://www.openstreetmap.org/copyright).
  The UTC offset schedules use the [IANA time zone database](https://www.iana.org/time-zones)
  from the build host (2026f).

## Local weather

- [Open-Meteo](https://open-meteo.com/en/docs) provides current conditions and forecasts.
  [ipwho.is](https://ipwhois.io/documentation) estimates the location from the public IP
  when weather sharing is enabled and no recent GPS fix is available.
- The offline city index is adapted from [GeoNames cities15000](https://www.geonames.org/export/)
  under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The generator filters
  cities, rounds coordinates and selects Latin, Korean and Japanese labels. It reads
  `third_party/geonames/cities15000.zip` by default. To refresh the snapshot, run

  ```sh
  curl -fsSL https://download.geonames.org/export/dump/cities15000.zip -o third_party/geonames/cities15000.zip
  python3 tools/gen_weather_places.py
  python3 tools/gen_cjk.py
  ```

- The HTTPS clients use public root certificates from [ISRG](https://letsencrypt.org/certificates/)
  and [Google Trust Services](https://pki.goog/repository/) in `weather_roots.h`.

# Original Fun Pack credits

The following acknowledgements describe the upstream project and its maintainers.

## The original project

TamaPoke was created by **Quique Tortosa** — [socquique/TamaPoke](https://github.com/socquique/TamaPoke),
MIT licensed, © 2026. The firmware, the PMD sprite pipeline, the six-language
UI, the ES8311 audio bring-up and the browser installer are all his work, and
this repository is a fork that builds on them.

Code in this repository also comes from the fork
[DylanPDao/TamaPoke](https://github.com/DylanPDao/TamaPoke) by **Dylan Dao**
(MIT), whose history this repository carries.

This repository is maintained by **Cheng Ren**.

Everything added in this fork — the move-based battle system, the gym ladders,
the party and box, the peer-to-peer link, the save backup, the Game Boy synth
and the expansion to 386 species — sits on top of that foundation and would not
exist without it.

The reliability work in Phase 39 takes its ideas, not its code, from other forks: resuming the clock from the save and skipping drawing with the screen off from the original repository, a save that survives a power cut from [eperdeme](https://github.com/eperdeme/TamaPoke), and the sound task that cannot spin from [tubiana](https://github.com/tubiana/TamaPoke).

Phase 40 also takes only ideas: the low-need warning beep from [AlteSocke](https://github.com/AlteSocke/TamaPoke), quiet nights from [danielberndt](https://github.com/danielberndt/TamaPoke), and walking milestones from the cren and ShadowEnemyx forks.

Phase 41 reuses code: the gym arenas (`tools/gen_arenas.py` and the `ARENA_OF_TYPE` table) are from [tubiana](https://github.com/tubiana/TamaPoke), under the MIT licence: Copyright (c) 2026 Quique Tortosa, Dylan Dao and Thibault Tubiana. The gentler poop drain and the idea of a marked exit in games come from [AlteSocke](https://github.com/AlteSocke/TamaPoke).

Phase 42 adapts more work under the same MIT licence. The verified backup before installing follows [eperdeme](https://github.com/eperdeme/TamaPoke). The LAN keepalive and the installer's version and Pokédex count come from crenberries428. From the [original repository](https://github.com/socquique/TamaPoke), with its thanks to ajtudela: the wrap-safe timers, rejecting zero-length sprite frames, checking `thumbs.bin`, the harder `PUT`, resumed uploads, the pinned installer library and filtering touches outside a grid.

Phase 43's three daily step goals are adapted from crenberries428 (MIT). Lifetime ranks are [ShadowEnemyx](https://github.com/ShadowEnemyx/TamaPoke)'s idea, with our own names and code.

Phase 44's wild encounters follow the formulas in [eperdeme](https://github.com/eperdeme/TamaPoke)'s fork, whose design comes from [nzlov](https://github.com/nzlov/TamaPoke)'s, both MIT. The catch and shiny bonus for walking is ShadowEnemyx's idea.

Phase 45's Pokemon trip is the idea of [Spocky2024](https://github.com/Spocky2024/TamaPoke_MrsSpock), with our own stories and code.

Phase 46's games and motion play follow ideas seen in the forks of alexandru-core (TamaDaci), [nzlov](https://github.com/nzlov/TamaPoke), [ShadowEnemyx](https://github.com/ShadowEnemyx/TamaPoke) and Bittersweet1987: a number-merge game, a brick-breaker, a hidden Eevee runner, and games played by tilting, shaking or swinging the board. Only the ideas were taken; every line of code and every picture is our own.


TamaPoke is a **non-commercial, personal-use** project. It does not sell or
commercially redistribute any copyrighted material. Pokémon and all related
names, designs and characters are trademarks and © of **Nintendo / Game Freak /
The Pokémon Company**.

This project is not affiliated with or endorsed by any of those companies.

## Sprites and data

| Resource | Source | Use in the project |
|---|---|---|
| **PMD sprites** (idle, walk, sleep, eat, hurt, attack…) | [PMD Sprite Collaboration (PMDCollab/SpriteCollab)](https://github.com/PMDCollab/SpriteCollab) | Mystery-Dungeon-style animated sprites used everywhere: main screen, stat card, minigame, and the Pokédex grid + detail view |
| **Chinese / Korean glyphs** | [Fusion Pixel Font](https://github.com/TakWolf/fusion-pixel-font) (12px, SIL OFL 1.1) | A subset of about 520 characters, embedded as bitmaps in `cjkfont.h` and regenerated by `tools/gen_cjk.py`. Fusion Pixel itself builds on Unifont, WenQuanYi and other open fonts; see its repository for the full chain. |
| **Base stats and learnsets** | [PokéAPI](https://pokeapi.co) | Real stats and level-up moves for all 386 |
| **Gym badges** (all three regions) | [SteGriff/pokemon-badges](https://github.com/SteGriff/pokemon-badges) | `badges.h`, via `tools/gen_badges.py` — Stephen Griffiths 2011, **CC BY 3.0**, traced from Bulbapedia |
| **Gym leader teams** (Johto, Hoenn) | [pret/pokecrystal](https://github.com/pret/pokecrystal), [pret/pokeemerald](https://github.com/pret/pokeemerald) | Verified against the games' own trainer tables by `tools/verify_rosters.py` — no art is taken, only the team data |

The **SpriteCollab** sprites are the work of its community of artists under their
own terms (Creative Commons Attribution-NonCommercial 4.0). Per-species/per-author
credit is in the original repository's
[tracker.json](https://github.com/PMDCollab/SpriteCollab/blob/master/tracker.json).
Huge thanks to that whole community for an enormous amount of work.

> **Important if you reuse this repo:** the packaged sprite files
> (`tools/sdcard/mons/*.bin`) are derived from the sources above. Don't
> redistribute them commercially. If you publish the project, the clean approach
> is to distribute **only the code and scripts**, and have each user download and
> package the sprites from the original sources with `tools/pack_*.py` (or the web
> installer).

## Software / hardware

| Component | Author / source |
|---|---|
| GFX Library for Arduino | [moononournation](https://github.com/moononournation/Arduino_GFX) |
| SensorLib (CST9217 touch, PCF85063 RTC, QMI8658 accelerometer) | [Lewis He / lewisxhe](https://github.com/lewisxhe/SensorLib) |
| XPowersLib (AXP2101 PMU) | [Lewis He / lewisxhe](https://github.com/lewisxhe/XPowersLib) |
| Board and pinout | [Waveshare ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75) |
| 2.06 watch port (pins, CO5300 offset, FT3168 touch via `Arduino_DriveBus`) | [Waveshare ESP32-S3-Touch-AMOLED-2.06](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-2.06) wiki and example code, used for bring-up |
| UI font (`uifont.h`, via `tools/gen_font.py`) | [Fredoka](https://fonts.google.com/specimen/Fredoka) and [Nunito](https://fonts.google.com/specimen/Nunito), SIL Open Font License 1.1; the TTFs are in `tools/fonts/` |
| Standby clock, self-care on USB, light sleep with the sensor FIFO, battery curve and power-off, and the Tournament (rules and numbers adapted from its sport.h) | Ideas and reference from [Mu-Muu/TamaPoke](https://github.com/Mu-Muu/TamaPoke) (MIT, Copyright (c) 2026 Quique Tortosa and the fork's contributors); re-implemented here for this engine, with the MIT notice kept where code is adapted |
| Mega Evolution (stone, 24 h timer, Tournament bonus) | Idea from Mu-Muu/TamaPoke (MIT); re-implemented here. The Mega sprites (`web/sprites-mega.pak`) are SpriteCollab's, same credit and licence as all our sprites |
| Training fruits | Idea from the Fun tab of Mu-Muu/TamaPoke (MIT); numbers and the fruit icons are ours |
| The Mine (shards, fossils, tap-to-dig) | Idea from the Fun tab of Mu-Muu/TamaPoke (MIT); the rules, numbers and the cave drawn with plain shapes are ours, none of its art is used |
| Region landscapes (`tools/assets/scenery`, `web/sprites-scenery.pak`) | Generated for this project with a local [ComfyUI](https://github.com/comfyanonymous/ComfyUI) and the DreamShaper 8 checkpoint (CreativeML Open RAIL-M); the prompts are in `tools/gen_scenery.py` and name no Pokemon, characters or places from the games. The idea of a landscape per region comes from Mu-Muu/TamaPoke; none of its art is used |
| Web installer | [ESP Web Tools](https://esphome.github.io/esp-web-tools/) (Nabu Casa) |
| 5x7 bitmap font in `tools/emu/font.cpp` | [Adafruit_GFX](https://github.com/adafruit/Adafruit-GFX-Library) © 2012 Adafruit Industries, BSD licence |

TamaPoke's own code (firmware and tools) is original work by Quique Tortosa, Dylan Dao, Cheng Ren and
the other contributors to this lineage, MIT licensed. It contains no decompiled or
extracted game code.

## Player avatars

`avatars.h` — eight 16x16 overworld sprites, generated by `tools/gen_avatars.py`
from [pret/pokered](https://github.com/pret/pokered) (`gfx/sprites/*.png`), the
Pokémon Red/Blue disassembly. Only the first frame of each sheet is used, recoloured
onto a four-entry palette.

**These are Nintendo / Game Freak / Creatures artwork and are _not_ licensed for
redistribution**, unlike the PMD sprites (CC BY-NC) or the badges (CC BY 3.0).
The disassembly publishes them for research and preservation; that is not a
licence grant, and this project has no rights over them.

They are here because the project owner asked for the real sprites, and this
entry exists so that the choice is documented rather than quietly made. If the
repo is published, the clean approach is the same one already recommended for
the PMD sprites above: **ship `tools/gen_avatars.py` and not `avatars.h`**, so
each user fetches the art themselves — the script needs only `curl` and takes a
second to run.

## Gen 1 and Gen 2 cries

`cries.h` — the base cries and the per-species pitch/length table for dex
1-251, generated by `tools/gen_cries.py` from
[pret/pokered](https://github.com/pret/pokered) (`audio/sfx/cry*_1.asm`,
`data/pokemon/cries.asm`) for Gen 1 and from
[pret/pokecrystal](https://github.com/pret/pokecrystal) (`audio/cries.asm`,
`data/pokemon/cries.asm`) for Gen 2. Later generations are sampled audio and
have no cry. They are note sequences played on the built-in
synth, not recordings. Same standing as `avatars.h` above: Nintendo / Game
Freak / Creatures material that is not licensed for redistribution, published
by the disassembly for research. If the repo is published, ship the script
rather than `cries.h`; it needs only `curl`.

## Battle backgrounds

`tools/backs/*.png` — twelve 240x112 scenes, one day and one night per biome,
packed into `backs.h` by `tools/gen_backs.py`.

**Provenance not established.** These were supplied for the project rather than
sourced by it. Before this repo goes public, confirm where they came from and
under what licence, the same way the PMD sprites are accounted for above — and
replace them if that cannot be answered.

`tools/backs/ARENA *.png` are the eight gym arenas, drawn by code in
`tools/gen_arenas.py` (from tubiana's fork, MIT, see above).

## Gym badge artwork

Two sources, because no single one covers every region.

### Kanto through Unova

**https://github.com/SteGriff/pokemon-badges** -- SVG recreations of the first 40
league badges, Kanto through Unova, traced from Bulbapedia. Stephen Griffiths,
2011, **CC BY 3.0** (attribution required, commercial use permitted).

`svg/Kanto.svg` holds the eight badges, and `tools/gen_badges.py` renders it
with `rsvg-convert`, isolates each and packs them into `badges.h` at 32x32.

**CC BY requires this attribution to travel with anything built from it** --
firmware binaries included, not just the source.

### Kalos

**MarillTachiquin** -- "Simple Kalos Region Badges (Pokemon X Y)", vectors drawn
in Inkscape from in-game references.

  https://www.deviantart.com/marilltachiquin/art/Simple-Kalos-Region-Badges-Pokemon-X-Y-410369360

That set exists because the SteGriff collection stops at Unova; there is no
Kalos sheet in it, and no other openly licensed one was found.

**THE ARTIST'S OWN TERMS**, quoted from the deviation's description so the
condition travels with the file rather than being paraphrased away:

> "Vector made with Inkscape. Please credit me if you're going to use them
> somewhere. Badges originally made by Nintendo, Game Freak, The Pokemon Co.,
> etc. etc."

So: **credit is the condition, and this section is that credit.** It has to ship
with anything built from `badges.h`, exactly as the CC BY attribution above
does. The page also carries a CC BY-NC-ND 3.0 tag; this project is
non-commercial and attributes, and the artist's written request to be credited
when using the badges is the permission being relied on here.

The sheet is committed as `tools/kalos_badges.png` so `gen_badges.py` stays
reproducible -- the DeviantArt image URL is signed and expires, so a build that
re-fetched it would break. `gen_badges.py` isolates the eight badges from that
raster by connected component (the sheet is a 4x2 grid whose rows overlap, so
the column splitter used for the SVG sheets cannot cut it) and packs them at
32x32 like the rest.

**If this project is ever published in a form that would trouble either artist,
the honest fix is the one already recommended for the player avatars: ship
`tools/gen_badges.py` and let each user fetch the art themselves.**

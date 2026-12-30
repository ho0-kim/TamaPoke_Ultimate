# TamaPoke Ultimate graphics and packs

[日本語](README.ja.md)

The installer includes twelve `web/sprites-*.pak` files. Run these commands from the repository root to prepare the emulator's local copy and verify the restored sprites and color variants.

```sh
python3 tools/unpack_sd.py
python3 tools/pack_restored.py --check
python3 tools/pack_shinies.py --check
```

For installation with a card reader, copy `tools/sdcard/mons` to the root of a FAT32 microSD card. Extracted files and the download cache stay local. The `scenery/` directory contains the regional landscapes.

## Binary formats

The packers write the following formats. See [sdmon.cpp](../../sdmon.cpp) and [sprite_codec.cpp](../../sprite_codec.cpp) for loading and validation.

- **TPK1** — A legacy `SdMon` file starts with `TPK1`, then five 16-bit fields for width, height, frame count, frame duration and palette count. A 16-bit RGB565 palette precedes the indexed frames. Index `0xFF` is transparent.
- **TPK2** — A `PmdMon` file starts with `TPK2`, an 8-bit action count, a 16-bit palette count and the RGB565 palette. Each action stores four bytes for its ID, width, height and frame count, then one 16-bit duration per frame and the indexed pixels.
- **TPTH** — An `SdThumbs` thumbnail index starts with `TPTH`, a 16-bit entry count and a 32-bit offset per entry. Each thumbnail has a width, height, palette count, 16-bit palette and indexed pixels.

The firmware checks sizes while loading and rejects truncated files. See [CREDITS.md](../../CREDITS.md) and [LICENSE](../../LICENSE) for source information and usage restrictions. Check redistribution rights for each asset before sharing any pack, including free copies.

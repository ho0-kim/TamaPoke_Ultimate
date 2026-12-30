#include <Preferences.h>
#include "sdmon.h"
#include "sd_write.h"
#include "noart.h"
#include "pin_config.h"
#include "pet.h"   // gRegionArt, REGIONS -- the mask this narrows
#include <FS.h>
#include <SD_MMC.h>
#include <nvs.h>

bool sdReady = false;
bool sdDirty = false;
bool sdArtDirty = false;
SdThumbs thumbs;

static File openArtwork(const char *path) {
  File file = SD_MMC.open(path, FILE_READ);
  if (file) return file;
  // A reset between the two FAT renames can leave only the backup.
  CardTarget target(path);
  if (target.path[0] && SD_MMC.exists(target.backup) && target.recover(SD_MMC))
    return SD_MMC.open(path, FILE_READ);
  return File();
}

bool megaArtOnCard(int16_t dex) {
  if (!sdReady || !megaHas(dex)) return false;
  char path[28];
  megaPath(path, sizeof(path), dex);
  return (bool)openArtwork(path);
}

bool PmdMon::load(int16_t dexNum, bool shiny, bool mega) {
  unload();
  if (!sdReady || dexNum < 1 || dexNum > DEX_COUNT) return false;

  char path[28];
  if (mega) megaPath(path, sizeof(path), dexNum);
  else snprintf(path, sizeof(path), "/mons/p%s%03u.bin", shiny ? "s" : "", (unsigned)dexNum);
  File f = openArtwork(path);
  if (!f && shiny && !mega) {  // sin shiny PMD: usa el normal
    snprintf(path, sizeof(path), "/mons/p%03u.bin", (unsigned)dexNum);
    f = openArtwork(path);
  }
  if (!f) return false;

  const size_t size = f.size();
  if (size < 7 || size > MAX_BYTES) return false;
  blob = (uint8_t *)ps_malloc(size);
  if (!blob || f.read(blob, size) != size) { unload(); return false; }
  return decode(dexNum, size);
}

// A whole file into buf, in pieces. A card that stumbles on a block gets two more tries at it,
// and what went wrong goes to the serial log. False if any of it could not be read.
static bool readAll(File &f, uint8_t *buf, uint32_t n, const char *what) {
  const uint32_t PIECE = 16384;
  for (uint32_t at = 0; at < n;) {
    const uint32_t want = n - at < PIECE ? n - at : PIECE;
    uint32_t got = 0;
    for (int t = 0; t < 3 && got != want; t++) {
      if (t) { delay(20); if (!f.seek(at)) continue; }
      got = f.read(buf + at, want);
      if (got != want) Serial.printf("%s: read %u of %u at %u, errno %d\n", what, (unsigned)got, (unsigned)want, (unsigned)at, errno);
    }
    if (got != want) return false;
    at += want;
  }
  return true;
}

bool SdThumbs::load() {
  unload();
  if (!sdReady) return false;
  File f = openArtwork("/mons/thumbs.bin");
  if (!f || f.size() < 6 || f.size() > MAX_BYTES) {
    Serial.println("Missing or invalid thumbs.bin");
    return false;
  }
  size = f.size();
  data = (uint8_t *)ps_malloc(size);
  if (!data || !readAll(f, data, size, "thumbs.bin")) {
    unload();
    return false;
  }
  if (!decode()) {
    Serial.println("Invalid thumbs.bin index");
    return false;
  }
  Serial.printf("thumbnails loaded: %u (%u KB)\n", count, size / 1024);
  return true;
}

void sdScanRegionArt(bool verbose) {
  if (!sdReady) return;                 // no card: leave every region enabled
  uint16_t mask = 0;
  for (uint8_t r = 0; r < REGION_COUNT; r++) {
    if (r == REGION_ALL) continue;      // derived from the others, never probed
    const RegionInfo &rg = REGIONS[r];
    const int16_t probe[3] = { sdRegionProbe(r, 0), sdRegionProbe(r, 1),
                               sdRegionProbe(r, 2) };
    bool all = true;
    for (int i = 0; i < 3 && all; i++) {
      char path[28];
      snprintf(path, sizeof(path), "/mons/p%03u.bin", (unsigned)probe[i]);
      File f = openArtwork(path);
      if (!f) all = false; else f.close();
    }
    if (all) mask |= (uint16_t)(1u << r);
    if (verbose)
      Serial.printf("art: %-6s %s\n", rg.name, all ? "yes" : "NO (pack missing)");
  }
  gRegionArt = mask;
}

bool sdBegin() {
  SD_MMC.setPins(SDMMC_CLK, SDMMC_CMD, SDMMC_DATA);
  sdReady = SD_MMC.begin("/sdcard", true /* 1-bit */, false /* preserve card on mount failure */);
  if (sdReady) {
    Serial.printf("SD mounted: %llu MB\n", SD_MMC.cardSize() / (1024ULL * 1024ULL));
    SD_MMC.mkdir("/mons");
    sdScanRegionArt();
  } else {
    Serial.println("SD not detected (the game uses the flash sprites)");
  }
  return sdReady;
}

// ---------- the safety copies of the save (phase 39) ----------

static void copyPath(char *out, size_t n, uint8_t slot) {
  snprintf(out, n, "/save/safe%u.tps", (unsigned)(slot & 1));
}

bool sdCopyWrite(uint8_t slot, const uint8_t *data, size_t n) {
  if (!sdReady) return false;
  SD_MMC.mkdir("/save");
  char path[24];
  copyPath(path, sizeof(path), slot);
  File f = SD_MMC.open(path, FILE_WRITE);
  if (!f) return false;
  bool ok = f.write(data, n) == n;
  f.close();
  return ok;
}

size_t sdCopyRead(uint8_t slot, uint8_t *out, size_t cap) {
  if (!sdReady) return 0;
  char path[24];
  copyPath(path, sizeof(path), slot);
  File f = SD_MMC.open(path, FILE_READ);
  if (!f) return 0;
  size_t size = f.size(), got = 0;
  if (size && size <= cap) got = f.read(out, size);
  f.close();
  return got == size ? got : 0;
}

void sdCopyClear() {
  if (!sdReady) return;
  for (uint8_t k = 0; k < 2; k++) {
    char path[24];
    copyPath(path, sizeof(path), k);
    if (SD_MMC.exists(path)) SD_MMC.remove(path);
  }
}

bool nvsUsage(uint16_t *used, uint16_t *total) {
  nvs_stats_t st;
  if (nvs_get_stats(NULL, &st) != ESP_OK) return false;
  *used = (uint16_t)st.used_entries;
  *total = (uint16_t)st.total_entries;
  return true;
}

bool SdMon::load(int16_t dexNum, bool shiny) {
  if (dexNum < 1 || dexNum > DEX_COUNT) return false;
  unload();
  if (!sdReady) return false;

  char path[24];
  snprintf(path, sizeof(path), "/mons/%s%03u.bin", shiny ? "s" : "", (unsigned)dexNum);
  File f = SD_MMC.open(path, FILE_READ);
  if (!f && shiny) {  // no shiny variant: use the normal one
    snprintf(path, sizeof(path), "/mons/%03u.bin", (unsigned)dexNum);
    f = SD_MMC.open(path, FILE_READ);
  }
  if (!f) {
    Serial.printf("%s not found\n", path);
    return false;
  }

  char magic[4];
  uint16_t header[4];
  if (f.read((uint8_t *)magic, 4) != 4 || memcmp(magic, "TPK1", 4) != 0 ||
      f.read((uint8_t *)header, 8) != 8) {
    f.close();
    return false;
  }
  w = header[0];
  h = header[1];
  frames = header[2];
  frameMs = header[3];
  // bounds the dimensions: avoids an overflowed or absurd size with a corrupt file
  if (f.read((uint8_t *)&palCount, 2) != 2 || palCount > 256 ||
      w == 0 || w > 256 || h == 0 || h > 256 || frames == 0 || frames > 64) {
    f.close();
    return false;
  }
  if (f.read((uint8_t *)pal, palCount * 2) != palCount * 2) {
    f.close();
    return false;
  }

  uint32_t size = (uint32_t)w * h * frames;
  data = (uint8_t *)ps_malloc(size);
  if (!data) {
    Serial.println("no PSRAM for the sprite");
    f.close();
    return false;
  }
  uint32_t got = f.read(data, size);
  f.close();
  if (got != size) {
    Serial.printf("%s truncado (%u de %u)\n", path, got, size);
    unload();
    return false;
  }

  // integer zoom so the creature is ~200 px tall on screen
  scale = 200 / h;
  if (scale < 2) scale = 2;
  if (scale > 5) scale = 5;

  Serial.printf("loaded %s: %ux%u x%u frames @%ums, scale %u\n",
                path, w, h, frames, frameMs, scale);
  loaded = true;
  return true;
}

void SdMon::unload() {
  if (data) {
    free(data);
    data = nullptr;
  }
  loaded = false;
}

// ---------------------------------------------------------------------------
// USB upload protocol (to fill the SD without taking it out of the board):
//   PUT <path> <bytes>\n  + raw data   -> "OK" ... "DONE"
//   LS\n                                   -> listing of /mons
// Usar con tools/send_sd.py
// ---------------------------------------------------------------------------

bool sdSerialCommand(const String &line) {
  if (line.startsWith("PUT ")) {
    int sp = line.lastIndexOf(' ');
    String path = line.substring(4, sp);
    uint32_t size = line.substring(sp + 1).toInt();
    if (!sdReady || size == 0 || size > 4 * 1024 * 1024) {
      Serial.println("ERR");
      return true;
    }
    if (!path.startsWith("/")) path = "/" + path;
    if (!validSpritePath(path.c_str())) {
      Serial.println("ERR");
      return true;
    }
    const bool saved = CardTarget(path.c_str()).replace(SD_MMC, size, [&](File &f) {
      Serial.println("OK");
      static uint8_t buf[2048];
      uint32_t remaining = size;
      Serial.setTimeout(5000);
      while (remaining) {
        const size_t want = remaining > sizeof(buf) ? sizeof(buf) : remaining;
        if (Serial.readBytes(buf, want) != want) break;
        // A repeated command after a host timeout is never sprite data.
        if (remaining == size && want >= 4 && !memcmp(buf, "PUT ", 4)) break;
        if (f.write(buf, want) != want) break;
        remaining -= want;
        Serial.println("#");
      }
      Serial.setTimeout(1000);
      return remaining == 0;
    });
    if (saved) {
      sdDirty = true;
      sdArtDirty = true;
    }
    Serial.println(saved ? "DONE" : "ERR");
    return true;
  } else if (line == "LS") {
    File dir = SD_MMC.open("/mons");
    if (dir) {
      File e;
      while ((e = dir.openNextFile())) {
        Serial.printf("%s %u\n", e.name(), (uint32_t)e.size());
        e.close();
      }
      dir.close();
    }
    Serial.println("DONE");
    return true;
  }
  return false;
}

// ---------------------------------------------------------------------------
// The photo album. Which slots hold what lives in its own NVS namespace (album.h):
// it belongs to the card's files, not to the pet's save.
// ---------------------------------------------------------------------------

static Album gAlbum;
static bool gAlbumLoaded = false;
static Album &album() {
  if (!gAlbumLoaded) { gAlbum.load(); gAlbumLoaded = true; }
  return gAlbum;
}
static void albumPath(char *b, size_t n, uint8_t slot, bool bmp) {
  snprintf(b, n, "/album/%02u.%s", (unsigned)slot, bmp ? "bmp" : "raw");
}
static void albumRemoveFiles(uint8_t slot) {
  char p[24];
  albumPath(p, sizeof(p), slot, true);  if (SD_MMC.exists(p)) SD_MMC.remove(p);
  albumPath(p, sizeof(p), slot, false); if (SD_MMC.exists(p)) SD_MMC.remove(p);
}
// one photo as a BMP: the header, then each row with two bytes of padding
static bool albumWriteBmp(uint8_t slot, const uint16_t *px, int stride, int step) {
  char path[24];
  albumPath(path, sizeof(path), slot, true);
  return CardTarget(path).replace(SD_MMC, ALBUM_BMP_SIZE, [&](File &f) {
    uint8_t h[ALBUM_BMP_HDR];
    albumBmpHeader(h);
    if (f.write(h, sizeof(h)) != sizeof(h)) return false;
    static uint16_t row[ALBUM_BMP_ROW / 2];
    for (int y = 0; y < ALBUM_W; y++) {
      for (int x = 0; x < ALBUM_W; x++) row[x] = px[(y * step) * stride + x * step];
      if (f.write((const uint8_t *)row, sizeof(row)) != sizeof(row)) return false;
    }
    return true;
  });
}

bool albumSave(const uint16_t *fb) {
  if (!sdReady || !fb) return false;
  SD_MMC.mkdir("/album");
  Album &a = album();
  int8_t slot = a.pickForSave();
  if (slot < 0) return false;
  if (!albumWriteBmp((uint8_t)slot, fb, 466, 2)) return false;
  char raw[24];
  albumPath(raw, sizeof(raw), (uint8_t)slot, false);
  if (SD_MMC.exists(raw)) SD_MMC.remove(raw);
  a.markSaved((uint8_t)slot);
  a.save();
  return true;
}

uint8_t albumCount() { return album().count(); }

bool albumLoad(uint8_t newest, uint16_t *out) {
  if (!sdReady || !out) return false;
  int8_t slot = album().slotFor(newest);
  if (slot < 0) return false;
  char path[24];
  albumPath(path, sizeof(path), (uint8_t)slot, true);
  File f = SD_MMC.open(path, FILE_READ);
  if (f) {
    bool ok = f.size() == ALBUM_BMP_SIZE && f.seek(ALBUM_BMP_HDR);
    static uint8_t row[ALBUM_BMP_ROW];
    for (int y = 0; ok && y < ALBUM_W; y++) {
      ok = f.read(row, ALBUM_BMP_ROW) == ALBUM_BMP_ROW;
      if (ok) memcpy(out + y * ALBUM_W, row, ALBUM_W * 2);
    }
    f.close();
    return ok;
  }
  albumPath(path, sizeof(path), (uint8_t)slot, false);   // not converted yet
  f = SD_MMC.open(path, FILE_READ);
  if (!f) return false;
  size_t want = ALBUM_W * ALBUM_W * 2;
  size_t got = f.read((uint8_t *)out, want);
  f.close();
  return got == want;
}

bool albumIsFav(uint8_t newest) {
  int8_t slot = album().slotFor(newest);
  return slot >= 0 && album().isFav((uint8_t)slot);
}

bool albumToggleFav(uint8_t newest) {
  int8_t slot = album().slotFor(newest);
  if (slot < 0 || !album().toggleFav((uint8_t)slot)) return false;
  album().save();
  return true;
}

bool albumDelete(uint8_t newest) {
  int8_t slot = album().slotFor(newest);
  if (slot < 0 || !album().remove((uint8_t)slot)) return false;
  if (sdReady) albumRemoveFiles((uint8_t)slot);
  album().save();
  return true;
}

uint8_t albumDeleteAllButFav() {
  uint8_t gone[ALBUM_MAX];
  uint8_t n = album().removeAllButFav(gone);
  for (uint8_t k = 0; sdReady && k < n; k++) albumRemoveFiles(gone[k]);
  if (n) album().save();
  return n;
}

// Once, at boot: the photos from before phase 33 (raw screen dumps) become BMPs,
// and a slot whose file is gone (another card) is let go.
void albumMigrate() {
  if (!sdReady) return;
  Album &a = album();
  bool changed = false;
  uint16_t *buf = albumBuffer();
  for (uint8_t k = 0; k < ALBUM_MAX; k++) {
    if (!(a.s[k].flags & AS_USED)) continue;
    char bmp[24], raw[24];
    albumPath(bmp, sizeof(bmp), k, true);
    albumPath(raw, sizeof(raw), k, false);
    if (!CardTarget(bmp).recover(SD_MMC)) continue;
    if (SD_MMC.exists(bmp)) {
      File photo = SD_MMC.open(bmp, FILE_READ);
      if (photo && photo.size() == ALBUM_BMP_SIZE) {
        if (SD_MMC.exists(raw)) SD_MMC.remove(raw);
        continue;
      }
      if (!SD_MMC.exists(raw)) continue;
    }
    File f = SD_MMC.open(raw, FILE_READ);
    bool ok = f && buf && f.read((uint8_t *)buf, ALBUM_W * ALBUM_W * 2) == ALBUM_W * ALBUM_W * 2;
    if (f) f.close();
    if (ok && albumWriteBmp(k, buf, ALBUM_W, 1)) SD_MMC.remove(raw);
    else if (!SD_MMC.exists(raw)) { a.remove(k); changed = true; }
  }
  if (changed) a.save();
}

uint16_t *albumBuffer() {
  static uint16_t *b = nullptr;
  if (!b) b = (uint16_t *)ps_malloc(ALBUM_W * ALBUM_W * 2);
  return b;
}

// ---------- the region landscape ----------

SceneryBg gScenery;

const uint16_t *SceneryBg::get(uint8_t r, uint8_t v) {
  if (!sdReady || r >= SCN_REGIONS || v >= SCN_VARIANTS) return nullptr;
  if (region == (int8_t)r && variant == (int8_t)v && px) return px;
  const uint32_t bit = 1UL << (r * SCN_VARIANTS + v);
  if (failMask & bit) return nullptr;
  char path[24];
  sceneryPath(path, sizeof(path), r, v);
  File f = openArtwork(path);
  const size_t size = f ? (size_t)f.size() : 0;
  if (!f || size < 10 || size > 10 + 2 * SCN_MAX_COLORS + (size_t)SCN_W * SCN_H + 3 + 2 * SCN_MAX_SPOTS) {   // missing, or not one of ours
    if (f) f.close();
    failMask |= bit;
    return nullptr;
  }
  uint8_t *buf = (uint8_t *)ps_malloc(size);
  if (!buf) { f.close(); return nullptr; }                  // no memory now: try again later, do not remember
  const bool got = f.read(buf, size) == size;
  f.close();
  if (!px) px = (uint16_t *)ps_malloc((size_t)SCN_OUT_W * SCN_OUT_H * 2);
  bool ok = got && px && sceneryExpand(buf, size, px);
  nspots = ok ? scenerySpots(buf, size, spots) : 0;
  free(buf);
  if (!ok) {
    region = -1;                                            // px may hold half an image
    failMask |= bit;
    return nullptr;
  }
  region = (int8_t)r;
  variant = (int8_t)v;
  return px;
}

bool PaintedScene::load(uint8_t k, bool atNight) {
  const bool hab = picIsHabitat(k);
  if (k >= PIC_BIO_FIRST+PIC_BIO_COUNT) return false;
  const uint64_t bit = uint64_t(1) << k;
  if (!hab && !picIsBiome(k)) atNight = false;                         // the Terror sceneries are night already
  if (id == (int8_t)k && night == atNight) return true;
  if (missing & bit) return false;          // looked already: not on the card
  unload();
  auto fail = [&](File *f) { if (f) f->close(); unload(); missing |= bit; return false; };
  if (!sdReady) { missing |= bit; return false; }
  char path[28];
  if (picIsBiome(k)) snprintf(path, sizeof(path), "/mons/bio%u.bin", unsigned(k-PIC_BIO_FIRST));
  else if (hab) snprintf(path, sizeof(path), "/mons/hab%02u.bin", (unsigned)picFile(k));
  else snprintf(path, sizeof(path), "/mons/scn%02u.bin", (unsigned)picFile(k));
  File f = openArtwork(path);
  if (!f) return fail(nullptr);
  uint8_t hd[10];
  if (f.read(hd, 10) != 10 || memcmp(hd, "TSCN", 4)) return fail(&f);   // (the pixels below are read with retries)
  uint16_t ww = hd[4] | (hd[5] << 8), hh = hd[6] | (hd[7] << 8), nr = hd[8] | (hd[9] << 8);
  if (picIsBiome(k) && !validBiomeFile(ww,hh,nr,f.size())) return fail(&f);
  if (!ww || !hh || ww > 480 || hh > 520 || nr > 4000) return fail(&f);
  px = (uint16_t *)ps_malloc((size_t)ww * hh * 2);
  runs = nr ? (SceneRun *)ps_malloc((size_t)nr * sizeof(SceneRun)) : nullptr;
  if (!px || (nr && !runs)) return fail(&f);
  size_t rb = (size_t)nr * sizeof(SceneRun), pb = (size_t)ww * hh * 2;
  if ((rb && !readAll(f, (uint8_t *)runs, rb, "scene runs")) || !readAll(f, (uint8_t *)px, pb, "scene")) return fail(&f);
  f.close();
  if (atNight) {                                     // the daylight picture, dimmed toward a night blue once
    for (size_t i = 0; i < (size_t)ww * hh; i++) {
      const uint16_t c = px[i];
      const uint16_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
      px[i] = (uint16_t)(((r * 2 / 5 + 1) << 11) | ((g * 2 / 5 + 3) << 5) | (b / 2 + 6));
    }
  }
  w = ww; h = hh; nRuns = nr; id = (int8_t)k; night = atNight;
  return true;
}

void PaintedScene::unload() {
  if (px) free(px);
  if (runs) free(runs);
  px = nullptr; runs = nullptr; w = h = nRuns = 0;
  id = -1;
}

void PaintedScene::forget() { missing = 0; unload(); }   // a pack was just sent: look on the card again

// Shared by the microSD loader and the SDL emulator. Both buffers are owned
// by the loader. Frame pointers borrow their storage until the next load.
#include "sdmon.h"

void PmdMon::unload() {
  free(blob);
  blob = nullptr;
  loaded = false;
  dex = 0;
  palCount = 0;
  for (auto &a : acts) {
    a.w = a.h = a.frames = a.base = 0;
    a.data = nullptr;
  }
}

bool PmdMon::decode(int16_t species, uint32_t size) {
  auto fail = [this]() { unload(); return false; };
  if (!blob || size < 7 || size > MAX_BYTES || memcmp(blob, "TPK2", 4)) return fail();
  const uint8_t n = blob[4];
  memcpy(&palCount, blob + 5, 2);
  const uint32_t paletteBytes = palCount * sizeof(pal[0]);
  if (!n || n > PMD_NACTS || !palCount || paletteBytes > sizeof(pal) ||
      paletteBytes > size - 7) return fail();
  memcpy(pal, blob + 7, paletteBytes);
  uint32_t offset = 7 + paletteBytes;
  for (uint8_t i = 0; i < n; ++i) {
    if (size - offset < 4) return fail();
    const uint8_t *p = blob + offset;
    uint8_t id = p[0], w = p[1], h = p[2], frames = p[3];
    offset += 4;
    if (id >= PMD_NACTS || acts[id].frames || !w || !h || !frames ||
        frames > PmdAct::MAX_FRAMES) return fail();
    const uint32_t area = (uint32_t)w * h;
    if (frames * (2 + area) > size - offset) return fail();

    PmdAct &a = acts[id];
    a.w = w;
    a.h = h;
    a.frames = frames;
    for (uint8_t k = 0; k < frames; ++k) {
      a.ms[k] = pmdFrameMs(blob[offset] | (blob[offset + 1] << 8));
      offset += 2;
    }
    a.data = blob + offset;
    // Anchor all frames to the lowest visible row in this action.
    a.base = 1;
    for (uint8_t f = 0; f < frames; ++f) {
      const uint8_t *pixels = blob + offset;
      uint32_t bottom = 0;
      for (uint32_t j = 0; j < area; ++j) {
        if (pixels[j] == 0xFF) continue;
        if (pixels[j] >= palCount) return fail();
        bottom = j;
      }
      const uint8_t base = bottom / w + 1;
      if (base > a.base) a.base = base;
      offset += area;
    }
  }
  if (offset != size || !acts[PMD_IDLE].frames) return fail();
  dex = species;
  loaded = true;
  return true;
}

void SdThumbs::unload() {
  free(data);
  data = nullptr;
  loaded = false;
  count = 0;
  size = 0;
}

bool SdThumbs::decode() {
  if (data && size >= 6 && size <= MAX_BYTES && !memcmp(data, "TPTH", 4)) {
    memcpy(&count, data + 4, 2);
    if (count && count <= DEX_COUNT && 6U + 4U * count <= size) {
      loaded = true;
      return true;
    }
  }
  unload();
  return false;
}

const uint8_t *SdThumbs::get(int16_t dex) const {
  return loaded ? thumbAt(data, size, count, dex) : nullptr;
}

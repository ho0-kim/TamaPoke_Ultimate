#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

struct BackScene {
  static constexpr int w = 240, h = 112;
  const uint16_t *pal;
  const uint8_t *stream;
  uint16_t palCount, size;

  template<size_t Colors, size_t Bytes>
  constexpr BackScene(const uint16_t (&palette)[Colors], const uint8_t (&data)[Bytes])
      : pal(palette), stream(data), palCount(Colors), size(Bytes) {
    static_assert(Colors <= 128, "Backdrop literals use 7-bit palette indices");
    static_assert(Bytes <= w * h, "Repack the backdrop with gen_backs.py");
  }
};

// 0..127 are literals. A run repeats the left pixel (10xxxxxx) or
// keeps pixels from the previous row (11xxxxxx) in the same buffer.
class BackRows {
  const BackScene &scene;
  uint16_t offset = 0;
  uint8_t y = 0;
  uint8_t pixels[BackScene::w];

public:
  explicit BackRows(const BackScene &b) : scene(b) {}

  const uint8_t *next() {
    if (y >= scene.h) return nullptr;
    int x = 0;
    while (x < scene.w) {
      if (offset >= scene.size) return nullptr;
      const uint8_t token = scene.stream[offset++];
      if (token < 128) {
        if (token >= scene.palCount) return nullptr;
        pixels[x++] = token;
        continue;
      }
      const int count = (token & 63) + 2;
      if (x + count > scene.w) return nullptr;
      if (token & 64) {
        if (!y) return nullptr;
      } else {
        if (!x) return nullptr;
        memset(pixels + x, pixels[x - 1], count);
      }
      x += count;
    }
    if (++y == scene.h && offset != scene.size) return nullptr;
    return pixels;
  }
};

// Check the rendered colors against the source PNG, independent of palette order.
inline bool backdropMatches(const BackScene &scene, uint32_t expected) {
  BackRows rows(scene);
  uint32_t hash = 2166136261u;
  for (int y = 0; y < scene.h; ++y) {
    const uint8_t *row = rows.next();
    if (!row) return false;
    for (int x = 0; x < scene.w; ++x)
      hash = (hash ^ scene.pal[row[x]]) * 16777619u;
  }
  return hash == expected;
}

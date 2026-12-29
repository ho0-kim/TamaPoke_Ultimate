#include "uifont.h"
#include <cassert>
#include <cstdio>

template<size_t N>
static void check(const UiFont &font, const uint8_t (&bits)[N]) {
  size_t offset = 0;
  for (int i = 0; i < 95; ++i) {
    const UiGlyph &g = font.g[i];
    assert(offset == g.off);
    for (int row = 0; row < g.h; ++row) {
      int width = 0;
      while (width < g.w) {
        assert(offset < N);
        width += (bits[offset++] & 15) + 1;
      }
      assert(width == g.w);
    }
  }
  assert(offset == N);
}

int main() {
  check(UIF_TINY, UIF_TINY_BITS);
  check(UIF_SMALL, UIF_SMALL_BITS);
  check(UIF_MID, UIF_MID_BITS);
  check(UIF_BIG, UIF_BIG_BITS);
  check(UIF_HUGE, UIF_HUGE_BITS);
  puts("PASS 475 glyphs, all row widths and offsets");
}

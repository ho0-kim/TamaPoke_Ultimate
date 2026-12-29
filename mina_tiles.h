#pragma once
#include <stdint.h>

// Compact shapes for the expedition dig. Bit zero is the upper-left tile.
// Zero is a Mega shard. All other finds pay coins.
struct MinaCoisa {
  uint8_t id, peso, w, h;
  uint32_t pat;
};
static const MinaCoisa MINA_TBL[] = {
  {0, 35, 3, 3, 0x0ba},
  {1, 30, 2, 2, 0x00f},
  {2, 20, 3, 2, 0x03e},
  {3, 15, 3, 3, 0x1ef},
};
static const MinaCoisa MINA_FERRO[] = {
  {0, 1, 1, 4, 0x00f},
  {0, 1, 4, 1, 0x00f},
  {0, 1, 2, 2, 0x00f},
};
constexpr uint8_t MINA_FERROS = sizeof(MINA_FERRO) / sizeof(MINA_FERRO[0]);

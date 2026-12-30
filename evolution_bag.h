#pragma once
#include "evolution.h"

// The evbag record has 64 stable, one-based item IDs. Older saves used one bit per ID.
struct EvolutionBag {
  uint16_t counts[64] = {};

  static EvolutionBag fromFlags(uint64_t flags) {
    EvolutionBag result;
    for (int i = 0; i < 64; ++i) result.counts[i] = (flags >> i) & 1;
    return result;
  }
  uint16_t count(uint8_t id) const {
    return id && id <= EVO_ITEM_COUNT ? counts[id - 1] : 0;
  }
  bool fits(uint8_t id) const {
    return id && id <= EVO_ITEM_COUNT && count(id) < UINT16_MAX;
  }
  bool add(uint8_t id) {
    if (!fits(id)) return false;
    ++counts[id - 1];
    return true;
  }
  bool consume(uint8_t id) {
    if (!count(id)) return false;
    --counts[id - 1];
    return true;
  }
};
static_assert(sizeof(EvolutionBag) == 128 && EVO_ITEM_COUNT <= 64, "Migrate evbag before expanding item IDs");

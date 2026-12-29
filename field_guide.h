#pragma once
#include "dex.h"

// The guide and playable dex share species IDs, types and base stats.
struct GuideEntry {
  const char *name;
  uint8_t first, second;
  uint8_t stats[6];
};

constexpr uint16_t guideCount = DEX_COUNT;
static_assert(guideCount == 1025, "Check field guide numbering");

static inline GuideEntry guideEntry(uint16_t id) {
  if (id == 0 || id > guideCount) return {};
  const DexEntry &d = DEX_TBL[id];
  return { d.name, d.type1, d.type2, { d.bHp, d.bAtk, d.bDef, d.bSpA, d.bSpD, d.bSpe } };
}

static inline uint16_t guideFirst(uint8_t region) {
  return region < REGION_ALL ? REGIONS[region].lo : 1;
}

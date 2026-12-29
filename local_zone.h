#pragma once
#include <string.h>
#include "timezone_data.h"

// 48 x 24 cells, then four children per branch. The 15th bit marks a zone.
static inline int zoneAt(double lat, double lon) {
  if (!(lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180)) return -1;
  double x = (lon + 180) * 48 / 360.00000000000006;
  double y = (90 - lat) * 24 / 180.00000000000003;
  uint16_t cell = tzdata::grid[48 * (int)y + (int)x];
  while (!(cell & 0x8000)) {
    x = 2 * (x - (int)x);
    y = 2 * (y - (int)y);
    cell = tzdata::grid[cell + 2 * (int)y + (int)x];
  }
  return cell & 0x7fff;
}

static inline int zoneByName(const char *name) {
  for (size_t i = 0; i < sizeof(tzdata::names) / sizeof(*tzdata::names); ++i)
    if (strcmp(name, tzdata::names[i]) == 0) return (int)i;
  return -1;
}

static inline int32_t zoneOffset(int zone, uint32_t utc) {
  const uint32_t minute = (utc - 1704067200UL) / 60;
  uint16_t i = tzdata::start[zone];
  while (tzdata::minute[i + 1] <= minute) ++i;
  return tzdata::quarters[i] * 900;
}

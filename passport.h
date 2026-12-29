#pragma once
#include <stdint.h>
#include "dex.h"

// Three stops per region. The active leg accepts walking, sports and completed
// trips together. Only steps from the sensor enter the pedometer history.
struct Passport {
  uint16_t stops = 0;
  uint16_t progress = 0;
  uint8_t digs = 0;
  uint8_t version = 1;
  static constexpr uint8_t regions = REGION_ALL;
  static constexpr uint8_t legCount = regions * 3;
  static constexpr uint8_t maxDigs = 9;

  uint8_t region() const { return (stops % legCount) / 3; }
  uint8_t leg() const { return stops % 3; }
  uint16_t goal() const { return 250u << leg(); }
  bool ready() const { return progress == goal(); }
  bool valid() const { return version == 1 && progress <= goal() && digs <= maxDigs; }

  void advance(uint32_t distance) {
    if (distance >= (uint32_t)(goal() - progress)) progress = goal();
    else progress += distance;
  }
};
static_assert(sizeof(Passport) == 6, "Keep the saved passport format stable");

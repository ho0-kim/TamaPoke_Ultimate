#pragma once
#include <stdint.h>

// Observe accepted local RTC readings. Poll more closely across midnight so
// a skipped second or a briefly busy display cannot miss the day change.
struct ClockDay {
  uint32_t day = 0;
  uint32_t handled = 0;
  void reset(uint32_t epoch) { day = epoch / 86400; }
  bool observe(uint32_t epoch) {
    if (!epoch) return false;
    uint32_t next = epoch / 86400;
    bool due = day && next > day && next != handled;
    day = next;
    if (due) handled = next;
    return due;
  }
  static uint32_t pollMs(uint32_t epoch) {
    return epoch % 86400 >= 86365 ? 500 : 30000;
  }
};

enum class ClockPhase : uint8_t { Idle, Start, GPS, NeedNetwork, Network };
struct ClockPlan {
  ClockPhase phase = ClockPhase::Idle;
  const char *source = "rtc";
  void request() { phase = ClockPhase::Start; }
  void manual() { phase = ClockPhase::Idle; source = "manual"; }
  void gpsDone(bool fixed, bool configured) {
    if (phase != ClockPhase::GPS) return;
    phase = !fixed && configured ? ClockPhase::NeedNetwork : ClockPhase::Idle;
    source = fixed ? "gps" : "rtc";
  }
  bool networkDone(bool fresh) {
    if (phase != ClockPhase::Network) return false;  // manual setting or weather only
    phase = ClockPhase::Idle;
    source = fresh ? "ntp" : "rtc";
    return fresh;
  }
};

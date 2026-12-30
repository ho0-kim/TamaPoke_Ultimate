#pragma once
#include "trainers.h"

enum class Match : uint8_t { Normal, Practice, Trainer, Tower, Streak, Cup };

struct BattleProgress {
  static constexpr uint8_t target = 3;
  static constexpr uint8_t dailyCoins = 40, cupCoins = 60;
  uint32_t day = 0;
  uint16_t streak = 0, best = 0, cups = 0, chain = 0, longest = 0;
  uint8_t round = 0, wins = 0;
  uint8_t trainers[GYM_REGIONS] = {};
  uint8_t reserved[3] = {};

  uint8_t daily(uint32_t today) const { return day == today ? wins : 0; }
  static uint16_t increment(uint16_t n) { return n == UINT16_MAX ? n : n + 1; }
  uint16_t finish(Match mode, bool won, uint32_t today, uint8_t region) {
    if (mode == Match::Practice) return 0;
    uint16_t coins = 0;
    if (mode == Match::Tower) {
      streak = won ? increment(streak) : 0;
      if (best < streak) best = streak;
      if (won) coins = 8 + (streak > 20 ? 20 : streak);
    } else if (mode == Match::Streak) {
      chain = won ? increment(chain) : 0;
      if (chain > longest) longest = chain;
      if (won && chain % 3 == 0) coins = 25;
    } else if (mode == Match::Cup) {
      if (!won) round = 0;
      else if (++round >= target) {
        round = 0;
        cups = increment(cups);
        coins = cupCoins;
      }
    } else if (mode == Match::Trainer && won && region < GYM_REGIONS) {
      if (trainers[region] < target) ++trainers[region];
      coins = 10;
    }
    if (won) {
      if (day != today) { day = today; wins = 0; }
      if (wins < target && ++wins == target) coins += dailyCoins;
    }
    return coins;
  }
};
static_assert(sizeof(BattleProgress) == 28, "Update battle save migration");

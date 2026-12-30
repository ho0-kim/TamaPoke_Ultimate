#pragma once
#include "battle.h"
#include "party.h"
#include "trainers.h"

enum class TeamSource : uint8_t { Default, Gym, Link };

struct BattleLineup {
  static constexpr uint8_t size = PARTY_SLOTS + 1;
  static_assert(size <= 16, "Widen squadMask before increasing the party size");
  uint8_t sources[size];
  bool editing = false;
  int8_t first = -1;

  BattleLineup() {
    for (uint8_t i = 0; i < size; ++i) sources[i] = i;
  }

  void toggleEdit() {
    editing = !editing;
    first = -1;
  }

  void selectPosition(uint8_t pos) {
    if (!editing || pos >= size) return;
    if (first < 0) { first = pos; return; }
    uint8_t tmp = sources[first];
    sources[first] = sources[pos];
    sources[pos] = tmp;
    first = -1;
  }
};

inline int8_t nextReserve(const Combatant *team, uint8_t count, uint8_t current) {
  for (uint8_t offset = 1; offset < count; ++offset) {
    uint8_t pos = (current + offset) % count;
    if (!team[pos].fainted()) return pos;
  }
  return -1;
}

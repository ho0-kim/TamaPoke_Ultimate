#pragma once
#include "pet.h"
#include "i18n.h"
#include "journey_text.h"

struct RuleLines {
  struct Entry { char label[100]; bool met; };
  static constexpr int capacity = 5;
  static constexpr int pairWidth = 267;
  static constexpr int detailWidth = 285;
  Entry entries[capacity];
  bool overflow = false;
  int count = 0;
  void line(const char *label, bool met) {
    if (count == capacity) { overflow = true; return; }
    Entry &e = entries[count++];
    snprintf(e.label, sizeof(e.label), "%s", label);
    e.met = met;
  }
  RuleLines(const Pet &pet, const EvolutionRule &r, bool compact);
};

inline RuleLines::RuleLines(const Pet &pet, const EvolutionRule &r, bool compact) {
  char text[100];
  if (!compact && pet.daily()) {
    line(T(S_MODE_EVERY), pet.evolutionWindowOpen());
  } else if (!pet.daily()) {
    const unsigned level = pet.evolutionLevel(r.level);
    if (!compact || r.level > 1) {
      snprintf(text, sizeof(text), "Lv.%u/%u", pet.level(), level);
      line(text, pet.level() >= level);
    }
    if (!compact) {
      snprintf(text, sizeof(text), "%s %u / 40", T(S_EV_NEEDS), pet.lowestStat());
      line(text, pet.evolutionWindowOpen());
    }
  }
  if (r.gender) {
    auto gender = [](int id) { return T(id == 1 ? S_EV_GIRL : S_EV_BOY); };
    snprintf(text, sizeof(text), "%s / %s", gender(pet.evolutionGender()), gender(r.gender));
    line(compact ? gender(r.gender) : text, pet.evolutionGender() == r.gender);
  }
  if (r.bond) {
    snprintf(text, sizeof(text), "%s %u/%u", T(S_EV_BOND), pet.bond, r.bond);
    line(text, pet.bond >= r.bond);
  }
  if (r.time != EvoTime::Any) {
    const bool day = r.time == EvoTime::Day;
    const char *period = T(day ? S_EV_DAY : S_EV_NIGHT);
    snprintf(text, sizeof(text), "%s  %s", period, day ? "06:00 - 19:59" : "20:00 - 05:59");
    line(compact ? period : text, pet.evolutionTimeOk(r.time));
  }
  if (r.move) {
    unsigned level = 0;
    for (int i = 0; i < learnCount(pet.speciesId); i++)
      if (learnMove(pet.speciesId,i) == r.move) level = moveUnlockLevel(pet.speciesId,i);
    snprintf(text, sizeof(text), "%s  Lv.%u", moveName(r.move), level);
    line(text, pet.knowsMove(r.move));
  }
  if (r.item) {
    line(EVO_ITEMS[r.item-1][gLang], (pet.hasEvoItem(r.item) && pet.evoEquipped == r.item) ||
         (r.task == EvoTask::Trade && !r.held && pet.taskReady(r)));
  }
  if (r.task != EvoTask::None) {
    const char *label = nullptr;
    switch (r.task) {
      case EvoTask::Attack: case EvoTask::Defense: case EvoTask::Equal:
        snprintf(text, sizeof(text), "%s%u %s %s%u", T(S_STAT_ATK), pet.atkStat(),
                 r.task == EvoTask::Equal ? "=" : r.task == EvoTask::Attack ? ">" : "<",
                 T(S_STAT_DEF), pet.defStat());
        break;
      case EvoTask::Fairy:
        if (compact) { label = T(S_EV_FAIRY); break; }
        snprintf(text, sizeof(text), "%s (%s)", T(S_EV_FAIRY), moveName(MV_DAZZLE_GLEAM)); break;
      case EvoTask::Trip:
        if (compact) { label = T(S_EV_TRIP); break; }
        snprintf(text,sizeof(text),"%s / %s %s",journey::word(journey::DayTrip),
                 journey::word(journey::Names + journey::evolutionSite(r.target)), journey::word(journey::Stamp));
        break;
      case EvoTask::Rain: label = T(S_EV_RAIN); break;
      case EvoTask::Space: label = T(S_EV_SPACE); break;
      case EvoTask::Dark: case EvoTask::Ally:
        snprintf(text, sizeof(text), "%s + %s", T(S_EV_TEAM), r.task == EvoTask::Dark ? typeName(T_DARK) : speciesName(r.amount));
        break;
      case EvoTask::Trade:
        if (compact) { label = T(S_EV_SWAP); break; }
        line(T(S_EV_NPC), pet.taskReady(r));
        snprintf(text, sizeof(text), "%s %s %s", T(S_EV_OR), T(S_EV_LINK), r.amount ? speciesName(r.amount) : "");
        break;
      case EvoTask::Coins:
        snprintf(text, sizeof(text), "%s %lu / %u", T(S_COINS), (unsigned long)pet.coins, r.amount);
        break;
      default: {
        StrId id = S_EV_TRIP;
        switch (r.task) {
          case EvoTask::Walk: id = S_EV_WALK; break;
          case EvoTask::Wins: id = S_EV_WINS; break;
          case EvoTask::Critical: id = S_EV_CRIT; break;
          case EvoTask::Damage: id = S_EV_DAMAGE; break;
          case EvoTask::Recoil: id = S_EV_RECOIL; break;
          case EvoTask::Invert: id = S_EV_INVERT; break;
          case EvoTask::Spin: id = S_EV_SPIN; break;
          default: break;
        }
        snprintf(text, sizeof(text), "%s %u / %u", r.task == EvoTask::Uses ? moveName(r.move) : T(id),
                 pet.evoAction, r.amount);
      }
    }
    line(label ? label : text, pet.taskReady(r));
  }
}

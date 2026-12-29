#pragma once
#include "pet.h"
#include "weather.h"

static void meetConditions(Pet &p, const EvolutionRule &r) {
  p.lastSeenEpoch = 86400 + 3600 * (r.time == EvoTime::Night ? 21 : 12);
  p.fullness = p.joy = p.energy = p.hygiene = 100;
  p.careMistakes = 0;
  p.setLevel(100);
  p.bond = r.bond;
  p.ivAtk = p.ivDef = p.ivSpe = 0;
  p.ivHp = r.gender == 2 ? 7 : 0;
  p.trAtk = r.task == EvoTask::Attack;
  p.trDef = r.task == EvoTask::Defense;
  p.coins = 2000;
  p.moves[0] = r.task == EvoTask::Fairy ? (uint8_t)MV_DAZZLE_GLEAM : r.move;
  if (r.item) {
    if (!p.hasEvoItem(r.item)) p.prepareEvolution(r.target);
    if (p.evoEquipped != r.item) p.prepareEvolution(r.target);
  }
  if (r.task == EvoTask::Ally) party.slots[0].dex = r.amount;
  if (r.task == EvoTask::Dark) party.slots[0].dex = 197;
  if (r.task == EvoTask::Rain) {
    WeatherNow now;
    now.kind = WX_RAIN;
    weatherSet(now, millis());
  }
  if (r.task == EvoTask::Trade || r.task == EvoTask::Trip) p.payTale(TALE_COINS, 0, 0);
  else p.recordEvolution(r.task, r.amount, r.move);
}

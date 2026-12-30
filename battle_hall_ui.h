#pragma once
namespace hall {
static constexpr int left = 71, top = 100, width = 158, stride = 61, height = 54;
static constexpr Page pages[] = {Closed, Practice, Trainers, Closed, Tower, Streak, Cup, Closed};

static bool wildArea() {
  return placeScene == PLACE_PARK || placeScene == PLACE_ADVENTURE || placeScene == PLACE_BEACH;
}

uint8_t habitat() {
  if (placeScene == PLACE_BEACH) return T_WATER;
  if (placeScene == PLACE_PARK) return T_GRASS;
  if (placeScene == PLACE_ADVENTURE) {
    const uint8_t route[] = {T_BUG, T_FLYING, T_ROCK, T_GHOST};
    return route[pet.advRoute % 4];
  }
  return pet.itinerary.longTrip() ? journey::type(pet.itinerary.place) : uint8_t(T_NONE);
}

uint8_t affinity(uint8_t wx, unsigned hour, uint8_t place, unsigned roll) {
  if (roll < 35 && place != T_NONE) return place;
  if (roll < 65) {
    if (wx == WX_RAIN) return T_WATER;
    if (wx == WX_STORM) return T_ELECTRIC;
    if (wx == WX_SNOW) return T_ICE;
    if (wx == WX_FOG) return T_GHOST;
  }
  if (roll >= 85) return T_NONE;
  return hour < 6 || hour >= 19 ? T_DARK : hour < 12 ? T_FLYING : T_GRASS;
}

static uint8_t favored;
static bool fits(int16_t d) {
  const auto &mon = DEX_TBL[d];
  return (mon.type1 == favored || mon.type2 == favored) && wildSpeciesOk(d);
}

int16_t pick(uint8_t tier) {
  const uint32_t now = millis();
  uint8_t wx = weatherFresh(now) ? weatherLast().kind : WX_NONE;
  if (pet.itinerary.longTrip() && !wildArea()) {
    const auto id = pet.itinerary.place;
    if (terrain == T_NONE) terrain = journey::type(id);
    const auto sky = journey::sky(id,pet.lastSeenEpoch);
    wx = sky == journey::Rain ? WX_RAIN : sky == journey::Snow ? WX_SNOW : WX_NONE;
  }
  favored = affinity(wx,
                     pet.lastSeenEpoch / 3600 % 24, terrain, random(100));
  terrain = T_NONE;
  if (favored != T_NONE) {
    const int16_t d = wildPickSpecies(1, DEX_COUNT, tier, random(100000), fits);
    if (d) return d;
  }
  return wildPickSpecies(1, DEX_COUNT, tier, random(100000), wildSpeciesOk);
}

static bool eligible() {
  return !page && !screenOff && !gStandbyOn && !alarmRinging && !choiceKind && !bathUntil && !sweepUntil &&
         !confirmUntil && !pet.isEgg() && !pet.ceremony && !pet.sleeping && !pet.atWork() &&
         !pet.isSick() && !pet.tripTale && !pet.hasLearnOffer() && !pet.awaitingStarter() &&
         !timeOn(millis(), fpToastUntil) && pet.wildCount() && fitToFight() &&
         (uiCurrentScreen() == SCR_MAIN || (wildArea() && !shopOpen && !placeFx));
}

void check(uint32_t now) {
  if (until && (timeUp(now, until) || !eligible())) until = 0;
  if (!nextCheck) { nextCheck = now + 60000; lastSteps = pet.stepTotal; return; }
  if (timeOn(now, nextCheck)) return;
  if (!eligible()) { nextCheck = now + 5000; return; }
  const bool walking = pet.stepTotal > lastSteps;
  lastSteps = pet.stepTotal;
  const int chance = (wildArea() ? 25 : 8) + (walking ? 25 : 0);
  if (random(100) < chance) {
    until = now + 20000;
    nextCheck = now + 1200000;
  } else nextCheck = now + 60000;
}

void banner() {
  if (!timeOn(millis(), until) || !eligible()) return;
  const int dx = (millis() / 150 % 2) ? -2 : 2;
  pressPaint.rect(94, 150, 278, 52, 14, UI_BAR_OK);
  gfx->drawRoundRect(94, 150, 278, 52, 14, UI_INK);
  drawMap(SPR_PLACE_GRASS, 16, 106 + dx, 160, 2, false);
  uiTextFit(UIF_SMALL, 250, 182, text(Grass), UI_WHITE, 1, 214);
}

bool intercept(int x, int y) {
  if (!timeOn(millis(), until) || !eligible() || x < 94 || x >= 372 || y < 150 || y >= 202) return false;
  terrain = habitat();
  until = 0;
  enter(Encounter);
  return true;
}

static Match category(Page p) {
  switch (p) {
    case Practice: return Match::Practice;
    case Trainers: return Match::Trainer;
    case Tower: return Match::Tower;
    case Streak: return Match::Streak;
    case Cup: return Match::Cup;
    default: return Match::Normal;
  }
}

static void prepare();

void enter(Page p) {
  page = p;
  until = 0;
  if (p == Menu) {
    region = pet.region % GYM_REGIONS;
    terrain = T_NONE;
  } else if (category(p) != Match::Normal) prepare();
}

void swipe(int dir) {
  if (page == Trainers) { region = (region + GYM_REGIONS - dir) % GYM_REGIONS; prepare(); }
  else page = page == Menu || page == Encounter ? Closed : Menu;
}

static uint8_t trainerIndex() {
  return pet.circuit.trainers[region] % BattleProgress::target;
}

static const char *trainerName() {
  static constexpr Label classes[] = {Scout, Ranger, Ace};
  return text(classes[trainerIndex()]);
}

static int16_t randomSpecies() {
  int start = random(DEX_COUNT);
  for (int n = 0; n < DEX_COUNT; ++n) {
    int d = 1 + (start + n) % DEX_COUNT;
    if (wildSpeciesOk(d)) return d;
  }
  return 0;
}

static void prepare() {
  const Match next = category(page);
  const auto &c = pet.circuit;
  int lv = pet.level();
  count = 1;
  if (next == Match::Trainer) {
    const auto &range = REGIONS[region];
    int stop = pet.gymNextIn(region);
    if (stop < 0) stop = TRAINER_COUNT - 1;
    int index = trainerIndex();
    const Trainer &leader = TRAINER_SETS[region].list[stop];
    lv = leader.team[0].level + index - 3;
    count = 1 + index;
    for (int i = 0; i < count; ++i) {
      int d = range.lo + (stop * 17 + index * 7 + i * 11) % (range.hi - range.lo + 1);
      foes[i] = wildSpeciesOk(d) ? d : 0;
    }
  } else {
    if (next == Match::Tower) { lv += c.streak > 20 ? 20 : c.streak; count = 1 + (c.streak >= 2) + (c.streak >= 5); }
    if (next == Match::Streak) lv += c.chain > 10 ? 10 : c.chain;
    if (next == Match::Cup) { count = 1 + c.round; lv += c.round * 2; }
    for (int i = 0; i < count; ++i) foes[i] = randomSpecies();
  }
  level = lv < 1 ? 1 : lv > MAX_LEVEL ? MAX_LEVEL : lv;
}

static bool begin() {
  if (pet.isEgg() || pet.ceremony || pet.sleeping || pet.awaitingStarter()) {
    fpShowToast(pet.sleeping ? S_WILD_ASLEEP : S_LOCKED, UI_BAR_WARN);
    return false;
  }
  if (fpBlockedBySick()) return false;
  if (!fitToFight()) { fpShowToast(S_NEEDS_CENTER, UI_BAR_WARN); return false; }
  const Match next = category(page);
  if (next == Match::Normal || !count) return false;
  for (int i = 0; i < count; ++i)
    if (!foes[i]) { fpShowToast(next == Match::Trainer ? S_NEED_PACK : S_WILD_NONE, UI_BAR_WARN); return false; }
  if (!startBattleAs(foes[0], level, false, nullptr)) return false;
  mode = next;
  btlFoeAt = 0;
  btlHard = next == Match::Tower || next == Match::Cup;
  btlSay(T(S_BTL_SENDS), next == Match::Trainer ? trainerName() : text(Challenge), battleName(btlFoe));
  page = Closed;
  return true;
}

void returnAfterMatch() {
  if (mode == Match::Normal) return;
  const Match completed = mode;
  mode = Match::Normal;
  for (Page p : pages) {
    if (category(p) == completed) { enter(p); return; }
  }
}

void finish(bool won) {
  prize = pet.circuit.finish(mode, won, pet.battleDay(), region);
  if (prize) pet.earnCoins(prize, false);
}

static void button(int x, int y, int w, const char *label, uint16_t fill) {
  pressPaint.rect(x, y, w, height, 14, fill);
  gfx->drawRoundRect(x, y, w, height, 14, UI_INK);
  uiTextFit(UIF_SMALL, x + w / 2, uiMidY(UIF_SMALL,y,height), label, UI_INK, 1, w - 12);
}

static const char *title(Page p) {
  switch (p) {
    case Practice: return text(Spar);
    case Trainers: return text(Rivals);
    case Tower: return text(Spire);
    case Streak: return text(Series);
    case Cup: return text(Tournament);
    case Encounter: return text(Grass);
    default: return text(Battles);
  }
}

void render() {
  gfx->fillScreen(RGB565_BLACK);
  fillPageBg(UI_BG_DAY);
  uiTextFit(UIF_MID, CX, 54, title(page), UI_INK, 1, 240);
  const auto &c = pet.circuit;
  char b[100];
  uint16_t mint = lerp565(UI_BAR_OK, UI_WHITE, 5, 8);
  uint16_t sand = lerp565(UI_BAR_WARN, UI_WHITE, 5, 8);
  if (page == Menu) {
    snprintf(b, sizeof(b), "%s %u/3  +%u %s", text(Daily), c.daily(pet.battleDay()), BattleProgress::dailyCoins, T(S_COINS));
    uiTextFit(UIF_TINY, CX, 84, b, UI_INK, 1, 300);
    snprintf(b, sizeof(b), "%s  x%u", text(Wild), pet.wildCount());
    const char *labels[] = {b, text(Spar), text(Rivals), T(S_GYMS), text(Spire), text(Series), text(Tournament), T(S_LAN)};
    for (int i=0; i<8; ++i)
      button(left + i%2*(width+8), top + i/2*stride, width, labels[i], i==0 ? mint : i==3 ? sand : UI_WHITE);
  } else {
    const char *note = text(Lost);
    if (page == Encounter) {
      drawMap(SPR_PLACE_GRASS, 16, CX - 48, 90, 6, false);
    } else {
      int y = page == Trainers ? 147 : 165;
      for (int i = 0; i < count; ++i) {
        int cx = CX + (2*i + 1 - count)*42;
        if (!foes[i] || !fpThumb(foes[i], cx, y, 2, false)) uiText(UIF_SMALL, cx, y+6, "?", UI_INK, 1);
      }
    }
    if (page == Trainers) {
      snprintf(b, sizeof(b), "<  %s  >", playableRegionName(region));
      uiTextFit(UIF_SMALL, CX, 102, b, UI_INK, 1, 308);
      int idx = pet.gymNextIn(region);
      snprintf(b, sizeof(b), "%s %u/3  Lv.%u  +10 %s", trainerName(), c.trainers[region], level, T(S_COINS));
      uiTextFit(UIF_TINY, CX, 192, b, UI_INK, 1, 336);
      if (idx >= 0) {
        snprintf(b, sizeof(b), "%s  ·  %s", gymLabel(region, idx), pet.gymRemaining(region,idx) ? text(Rule) : T(S_READY_FIGHT));
        uiTextFit(UIF_TINY, CX, 216, b, UI_INK, 1, 350);
        if (pet.gymRemaining(region,idx))
          snprintf(b, sizeof(b), T(S_STEPS_TO_FMT), (unsigned)pet.gymRemaining(region,idx));
        else snprintf(b, sizeof(b), "%s", gymLabel(region,idx,true));
      } else snprintf(b, sizeof(b), "%s", T(S_ALL_GYMS_DONE));
      note = text(RegionHint);
    } else if (page == Practice || page == Encounter) {
      if (page == Practice) snprintf(b, sizeof(b), "%s  Lv.%u", speciesName(foes[0]), level);
      else snprintf(b, sizeof(b), "%s  x%u", text(Wild), pet.wildCount());
      note = page == Practice ? text(Safe) : T(S_PLACE_GRASS);
    } else {
      if (page == Cup) snprintf(b, sizeof(b), "%s  %u/3", text(c.round == 2 ? Final : Round), c.round+1);
      else snprintf(b, sizeof(b), "%s  %u", title(page), page == Tower ? c.streak+1 : c.chain);
      size_t used = strlen(b);
      snprintf(b + used, sizeof(b) - used, "  Lv.%u", level);
      uiTextFit(UIF_SMALL, CX, 107, b, UI_INK, 1, 315);
      if (page == Cup) snprintf(b, sizeof(b), "%s x%u   +%u %s", text(Tournament), c.cups, BattleProgress::cupCoins, T(S_COINS));
      else snprintf(b, sizeof(b), "%s  %u", text(Best), page == Tower ? c.best : c.longest);
    }
    uiTextFit(UIF_SMALL, CX, 242, b, UI_INK, 1, 360);
    uiTextFit(UIF_TINY, CX, 268, note, UI_INK, 1, 340);
    button(112, 284, 242, T(S_FIGHT), mint);
  }
  button(138, 352, 190, page == Encounter ? T(S_LATER) : T(S_BACK), UI_WHITE);
  drawFpToast();
}

void tap(int x, int y) {
  if (y >= 352 && y < 352 + height && x >= 138 && x < 328) {
    sfxPlay(SFX_TAP);
    page = page == Menu || page == Encounter ? Closed : Menu;
    return;
  }
  if (page == Trainers && x > 72 && x < 394 && y > 65 && y < 126) { swipe(x < CX ? 1 : -1); return; }
  if (page != Menu) {
    if (x < 112 || x >= 354 || y < 284 || y >= 284 + height) return;
    sfxPlay(SFX_TAP);
    if (page == Encounter) {
      if (startWildBattle()) { page = Closed; placeScene = 0; }
    } else begin();
    return;
  }
  const int dx = x-left, dy = y-top;
  if (dx < 0 || dy < 0 || dx >= width*2+8 || dy >= stride*4 || dy%stride >= height || dx%(width+8) >= width) return;
  const int cell = (dy/stride)*2 + dx/(width+8);
  sfxPlay(SFX_TAP);
  if (cell == 0) { terrain = T_NONE; if (startWildBattle()) page = Closed; }
  else if (cell == 3) { page = Closed; gymOpen = gymPick = true; gymPage = rpickPage = 0; }
  else if (cell == 7) { page = Closed; lan.state = LINK_OFF; lanOpen = true; }
  else enter(pages[cell]);
}
}

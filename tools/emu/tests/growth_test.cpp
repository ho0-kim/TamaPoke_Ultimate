#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "moves.h"
#include "party.h"
#include "i18n.h"
#include <cstdio>

uint32_t g_seed = 7;
FakeSerial Serial;
FakeESP ESP;
FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
void setup();
void loop();
void render();
void onTap(int16_t x, int16_t y);
void rtcSetEpoch(uint32_t epoch);
extern Pet pet;
extern Arduino_Canvas *gfx;
extern bool clockOpen, cardOpen, partyOpen;
extern uint8_t partyDetail;
extern uint8_t settingsPage, choiceKind, cardPage;

static int bad;
static void check(bool pass, const char *message) {
  printf("%s %s\n", pass ? "PASS" : "FAIL", message);
  if (!pass) bad++;
}

static void screen(const char *name) {
  gfx->frameReady = false;
  render();
  check(gfx->frameReady, name);
}

void emuSetMillis(uint32_t ms);
void onSwipe(int dir);
extern uint32_t choiceUntil;
static constexpr uint32_t noon = 1767225600UL + 12 * 3600;

static void raiseAt(int dex, uint8_t lvl) {
  emuSetMillis(millis() + EVOLVE_ANIM_MS + 1000);
  rtcSetEpoch(noon);
  pet.lastSeenEpoch = noon;
  pet.dbgHatchAs(dex, false);
  pet.setLevel(lvl);
  pet.fullness = pet.joy = pet.energy = pet.hygiene = 80;
  pet.careMistakes = 0;
  pet.sleeping = false;
  while (pet.hasLearnOffer()) pet.declineLearn();
}

static void homeExperienceTests() {
  raiseAt(1, 12);
  const int left = Arduino_Canvas::BAND ? 28 : 14;
  const int right = gfx->_w - left;
  auto pixel = [](int x, int y) { return gfx->buffer()[y * gfx->_w + x]; };
  screen("empty");
  const uint16_t track = pixel(233, 311);
  pet.gainExperience(1);
  screen("first");
  const uint16_t fill = pixel(left + 1, 311);
  check(fill != track && pixel(left + 6, 311) == track, "the first EXP is visible within the glass");
  pet.gainExperience(49);
  screen("half");
  bool middle = true;
  for (int x = left; x < right; ++x)
    middle &= pixel(x, 311) == (x < 233 ? fill : track);
  check(middle, "50 EXP fills exactly half the home bar");
  pet.gainExperience(49);
  screen("almost");
  check(pixel(right - 6, 311) == fill && pixel(right - 2, 311) == track, "99 EXP leaves a visible gap");
  pet.gainExperience(1);
  screen("next");
  check(pet.level() == 13 && pixel(left + 1, 311) == track, "new level starts with an empty bar");
  pet.setLevel(MAX_LEVEL);
  screen("max");
  check(pixel(right - 1, 311) == fill, "level 100 keeps the bar full");
}

static void experienceScreenTests() {
  raiseAt(1, 12);
  pet.feed();
  screen("experience");
  check(pet.expNotice == 10 && pet.expNoticeUntil, "the home screen shows earned EXP");
  emuSetMillis(pet.expNoticeUntil + 1);
  screen("experience-expired");
  check(!pet.expNotice, "the EXP notice expires");
}

void handleTouch();
void onSwipeV(int dir);

static void experienceGuideTests() {
  auto finger = [](int x, int y, bool down) {
    g_touchX = x; g_touchY = y; g_touchDown = down;
    emuFireInterrupt();
    handleTouch();
  };
  raiseAt(1, 16);
  cardOpen = true;
  cardPage = 3;
  const auto progress = pet.levelProgress();
  for (int lang = 0; lang < LANG_COUNT; ++lang) {
    setLang((Lang)lang);
    finger(313, 112, true);
    check(cardPage == 3, "holding EXP previews without opening");
    finger(313, 112, false);
    check(cardOpen && cardPage == 4, "EXP opens daily care");
    screen("exp-daily");
    onTap(350, 92);
    check(cardPage == 5, "right arrow opens activities");
    screen("exp-activities");
    onSwipe(-1);
    check(cardPage == 6, "left swipe opens battles");
    screen("exp-battles");
    onTap(233, 260);
    check(cardPage == 6 && !choiceKind, "guide cannot open evolution behind a row");
    onSwipe(-1);
    check(cardPage == 4, "last page wraps");
    onTap(110, 90);
    check(cardPage == 6, "previous arrow wraps");
    onSwipe(1);
    check(cardPage == 5, "right swipe goes back");
    onTap(233, 399);
    check(cardPage == 3 && cardOpen, "Back returns to progress");
  }
  setLang(LANG_KO);
  finger(95, 167, true);
  finger(240, 167, true);
  finger(240, 167, false);
  check(cardPage == 4, "swipe right across the EXP bar opens the guide");
  onSwipeV(-1);
  check(cardPage == 3 && cardOpen, "vertical swipe dismisses help");
  finger(122, 300, true);
  finger(278, 300, true);
  finger(278, 300, false);
  check(cardPage == 2, "right swipe outside the EXP bar still reaches moves");
  check(pet.level() == 16 && pet.levelProgress() == progress && pet.speciesId == 1, "reading the guide keeps the partner and EXP");
  pet.setLevel(MAX_LEVEL);
  cardPage = 3;
  onTap(310, 110);
  check(cardPage == 4, "guide is also available at the level cap");
  onTap(233, 400);
  cardOpen = false;
}

static void decisionTests() {
  raiseAt(1, 16);
  check(!pet.daily() && !pet.autoEvolve && pet.canEvolveNow(), "new partner starts in manual Classic");
  clockOpen = true;
  settingsPage = 7;
  screen("mode");
  onTap(233, 187);
  check(pet.autoEvolve && !pet.daily(), "automatic evolution does not enable replacement");
  onTap(233, 124);
  onTap(233, 187);
  check(!pet.autoEvolve && pet.daily(), "scheduled replacement can keep manual evolution");
  for (int i = 0; i < 3; ++i) onTap(233, 124);
  onTap(233, 381);
  check(!clockOpen && !pet.daily(), "return to Classic");
  screen("ready");
  loop();
  check(pet.speciesId == 1, "reaching level 16 waits for confirmation");
  onTap(233, 279);
  check(choiceKind != 0, "tap opens an evolution decision");
  screen("decision");
  onTap(233, 241);
  check(!choiceKind && !choiceUntil && !pet.evolutionOffered(), "Later closes and defers the prompt");
  Pet loaded;
  loaded.begin();
  check(!loaded.evolutionOffered() && loaded.canEvolveNow(), "Later survives reboot");
  pet.gainExperience(EXP_PER_LEVEL);
  check(pet.evolutionOffered(), "offered again at the next level");
  onTap(233, 279);
  onTap(233, 310);
  check(pet.keepingForm() && !pet.evolutionOffered(), "Keep form hides reminders");
  pet.setAutoEvolve(true);
  loop();
  check(pet.speciesId == 1, "Keep form overrides automatic evolution");
  Pet kept;
  kept.begin();
  check(kept.keepingForm() && kept.autoEvolve, "keep and automatic mode both persist");
  pet.setAutoEvolve(false);
  cardOpen = true;
  cardPage = 3;
  screen("kept");
  onTap(233, 260);
  check(!cardOpen && choiceKind, "progress card reopens a held evolution");
  onTap(233, 290);
  check(pet.speciesId == 2 && pet.isRegistered(2) && !pet.keepingForm(), "confirmed evolution updates the dex");
  raiseAt(1, 100);
  pet.deferEvolution(false);
  pet.ageMinutes += 1439;
  check(!pet.evolutionOffered(), "level 100 waits a day");
  pet.ageMinutes++;
  check(pet.evolutionOffered(), "level 100 cannot be deferred forever by Later");
  pet.setAutoEvolve(true);
  loop();
  check(pet.speciesId == 2, "automatic evolution still works when enabled");
  pet.setAutoEvolve(false);
}

static void branchTests() {
  raiseAt(133, 41);
  pet.bond = 50;
  pet.moves[0] = MV_DAZZLE_GLEAM;
  gRegionArt = 0xFFFF;
  int16_t options[EEVEE_EVO_COUNT];
  check(pet.evolutionTargets(options) == 8, "all Eevee branches available");
  onTap(233, 279);
  onTap(233, 180);
  screen("forms");
  onTap(233, 317);
  check(choiceKind && pet.speciesId == 133, "selecting a ready row waits for the evolve button");
  onTap(300, 380);
  check(pet.speciesId == 700, "explicit choice selects the last of eight branches");
  raiseAt(133, 41);
  pet.bond = 50;
  pet.moves[0] = MV_DAZZLE_GLEAM;
  gRegionArt = 1;
  pet.coins = 100;
  pet.prepareEvolution(134);
  pet.prepareEvolution(134);
  check(pet.evolutionTargets(options) == 3 && !pet.evolveTo(700), "uninstalled branches cannot be selected");
  onTap(233, 279);
  onSwipe(1);
  check(!choiceUntil && !choiceKind && pet.speciesId == 133, "swipe cancels the modal");
  onTap(233, 279);
  emuSetMillis(choiceUntil + 1);
  onTap(233, 180);
  check(!choiceKind && pet.speciesId == 133, "an expired choice cannot evolve");
  onTap(233, 279);
  cardOpen = true;
  onTap(233, 180);
  check(!choiceKind && pet.speciesId == 133, "a hidden choice cannot evolve");
  cardOpen = false;
  gRegionArt = 0xFFFF;
  raiseAt(935, 71);
  check(pet.evolutionTargets(options) == 2 && !pet.evolveTo(134), "only a valid target may be chosen");
  check(!pet.evolveTo(937), "a branch cannot bypass its armor");
  pet.coins = 100;
  pet.prepareEvolution(937);
  pet.prepareEvolution(937);
  check(!pet.evolveTo(936), "the other armor cannot authorize this branch");
  check(pet.evolveTo(937) && pet.speciesId == 937, "explicit non-Eevee branch");
}

static void guideTests() {
  auto open = []() {
    cardOpen = true;
    cardPage = 3;
    onTap(233, 261);
  };
  raiseAt(133, 41);
  gRegionArt = 0x1ff;
  pet.bond = 72;
  pet.moves[0] = MV_DAZZLE_GLEAM;
  pet.coins = 100;
  if (!pet.hasEvoItem(pet.pathTo(134)->item)) pet.prepareEvolution(134);
  pet.prepareEvolution(134);
  const auto stone=pet.evoEquipped;
  const auto balance=pet.coins;
  open();
  screen("guide-items");
  if (Arduino_Canvas::BAND) {
    const uint16_t *buf = gfx->buffer();
    bool clean = true;
    for (int x=28; x<gfx->_w-28; ++x) {
      clean &= buf[x-gfx->_w] == buf[x];
      clean &= buf[gfx->_hd*gfx->_w+x] == buf[(gfx->_hd-1)*gfx->_w+x];
    }
    check(clean, "no home pixels leak into the watch bands");
  }
  onSwipe(-1);
  check(choiceKind && !cardOpen, "horizontal swipe stays in the evolution guide");
  screen("guide-friendship");
  onTap(174, 258);
  onTap(300, 380);
  check(choiceKind && pet.speciesId==133 && pet.coins==balance, "locked night branch opens details without spending or evolving");
  onTap(165, 355);
  check(choiceKind && !cardOpen, "details return to the same overview");
  onTap(170, 200);
  pet.lastSeenEpoch = noon + 9 * 3600;
  onTap(302, 380);
  check(pet.speciesId==133, "a stale daytime selection cannot evolve at night");
  onTap(165, 355);
  onTap(170, 258);
  onTap(302, 380);
  check(pet.speciesId==197 && pet.hasEvoItem(stone), "a fresh night selection evolves only the chosen partner");

  raiseAt(133, 41);
  pet.bond = 72;
  open();
  onTap(166, 380);
  check(!choiceKind && !pet.evolutionOffered() && pet.canEvolveNow(), "Later defers ready branches together");
  open();
  onTap(96, 82);
  check(choiceKind && !cardOpen, "page buttons cycle in the opposite direction");
  onTap(160, 141);
  onTap(301, 380);
  check(choiceKind && pet.speciesId==133, "an unprepared stone opens its own detail");
  onTap(155, 352);
  onSwipe(1);
  onTap(166, 380);

  raiseAt(607, 11);
  open();
  screen("guide-level");
  onTap(233, 350);
  check(cardOpen && cardPage==3, "single path returns to the progress card");
  cardOpen=false;
  raiseAt(1,16);
  open();
  onTap(300,355);
  check(!choiceKind && !pet.evolutionOffered() && pet.speciesId==1, "a single ready path can be deferred from the card");
}

static void requirementTests() {
  raiseAt(25,40);
  cardOpen = true;
  cardPage = 3;
  screen("stone");
  check(!pet.canEvolveNow(), "level cannot replace the Thunder Stone");
  pet.coins = 39;
  onTap(233, 265);
  screen("price");
  onTap(233, 290);
  check(pet.coins == 39 && pet.evoEquipped == 0, "short on coins leaves both balances alone");
  pet.coins = 40;
  onTap(233, 290);
  screen("purchased");
  check(pet.coins == 0 && !pet.canEvolveNow(), "purchase does not use the stone");
  onTap(233, 290);
  screen("equipped");
  uint8_t stone = pet.evoEquipped;
  Pet loaded;
  loaded.begin();
  check(stone && loaded.evoEquipped == stone && loaded.hasEvoItem(stone), "item persists after reboot");
  onTap(233, 290);
  check(pet.speciesId == 26 && !pet.hasEvoItem(stone) && !pet.evoEquipped, "confirmed evolution consumes one item");
  raiseAt(42,40);
  pet.bond=0;
  check(!pet.canEvolveNow(), "low friendship cannot evolve");
  raiseAt(236,40);
  pet.ivAtk=pet.ivDef=10;
  pet.trAtk=pet.trDef=0;
  pet.evolve();
  check(pet.speciesId==237, "balanced Tyrogue becomes Hitmontop");
  raiseAt(922,28);
  pet.addSteps(765);
  party.slots[0] = PartyMon{};
  party.slots[0].dex = 4;
  party.slots[0].level = 10;
  check(pet.swapWith(0) && !pet.evoAction, "a different partner does not inherit progress");
  emuSetMillis(millis() + EVOLVE_ANIM_MS + 1);
  check(pet.swapWith(0) && pet.evoAction==765, "walking progress follows the individual");
  party.slots[0] = PartyMon{};
}

static void farewellTests() {
  raiseAt(3, 73);
  pet.ageMinutes = FAREWELL_AGE_MIN;
  onTap(233, 206);
  screen("farewell");
  onTap(233, 294);
  check(!pet.wantFarewellButton() && !pet.ceremony, "stay together postpones farewell");
  Pet loaded;
  loaded.begin();
  check(!loaded.wantFarewellButton(), "staying survives reboot");
  pet.ageMinutes += 1440;
  check(pet.wantFarewellButton(), "farewell returns after one day");
  onTap(233, 206);
  onTap(233, 232);
  check(pet.ceremony == CER_FAREWELL, "only a confirmed farewell starts the ceremony");
}

static void boxTests() {
  raiseAt(1, 16);
  pet.deferEvolution(true);
  pet.gainExperience(37);
  pet.bond = 66;
  pet.hpPct = 77;
  int slot = party.boxFirstFree();
  check(slot >= 0, "empty test box");
  if (slot < 0) return;
  clockOpen = true;
  settingsPage = 7;
  onTap(233, 284);
  screen("box-confirm");
  onTap(233, 292);
  check(!pet.isEgg() && party.box[slot].empty(), "cancel keeps the current partner");
  Preferences::writeBudget() = 0;
  bool stored = pet.boxForEgg();
  Preferences::writeBudget() = -1;
  check(!stored && party.box[slot].empty() && pet.speciesId == 1, "storage failure rolls back both sides");
  clockOpen = true;
  onTap(233, 284);
  onTap(233, 233);
  check(pet.isEgg() && !pet.keepingForm() && party.box[slot].dex == 1, "only a successful save gives a new egg");
  party.begin();
  check(party.boxExt[slot].bond == 66 && party.boxHpPct[slot] == 77, "box preserves active care and HP");
  party.swapPartyBox(0, slot);
  partyOpen = true;
  partyDetail = 1;
  onTap(150, 360);
  check(!partyOpen && party.slots[0].empty() && !pet.frozen && pet.keepingForm() &&
        pet.level() == 16 && pet.levelProgress() == 37 && pet.bond == 66 && pet.hpPct == 77, "bringing back a growing partner at egg time restores the hold and care");
  for (auto &m : party.box) m.dex = 1;
  check(!pet.boxForEgg() && pet.speciesId == 1, "a full box never discards the partner");
}

static void evolutionBagTests() {
  extern bool bagOpen;
  extern int8_t bagCat;
  extern uint8_t catListPage, bagPage;
  raiseAt(191,24);
  pet.evoBag = {};
  pet.coins = 0;
  cardOpen = false;
  choiceKind = 0;
  bagOpen = true;
  bagCat = -1;
  catListPage = 0;
  onSwipe(1);
  onTap(233,215);
  check(bagOpen && catListPage==2 && bagCat==9,"right swipe from first bag page opens the last categories");
  screen("empty evolution bag");
  onTap(233,148);
  pet.evoBag.add(32);
  pet.evoBag.add(32);
  pet.evoBag.add(39);
  onTap(233,199);
  onTap(230,300);
  check(!pet.evoEquipped && pet.evoBag.count(39)==1,"incompatible item stays in the bag");
  onTap(230,350);
  onTap(233,148);
  screen("sun stone first three paths");
  onSwipe(-1);
  screen("sun stone remaining paths");
  onTap(230,300);
  check(pet.evoEquipped==32 && pet.evoBag.count(32)==2 && !pet.coins,"equip directly without spending");
  onTap(230,300);
  check(!pet.evoEquipped && pet.evoBag.count(32)==2,"take back without losing or duplicating");
  onTap(230,300);
  onTap(230,350);
  onTap(230,350);
  check(bagCat==-1 && pet.evolveTo(192) && pet.evoBag.count(32)==1 && !pet.evoEquipped,
        "back twice and evolve consumes one stone");
  bagOpen=false;
  pet.evoBag = {};
}

int main() {
  setup();
  setLang(LANG_KO);
  evolutionBagTests();
  decisionTests();
  homeExperienceTests();
  experienceScreenTests();
  experienceGuideTests();
  requirementTests();
  branchTests();
  guideTests();
  boxTests();
  farewellTests();
  return bad ? 1 : 0;
}

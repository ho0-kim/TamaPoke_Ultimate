#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "pet.h"
#include "save.h"
#include "mina.h"
#include "field_guide.h"
#include <cassert>
#include <vector>

uint32_t g_seed = 19;
FakeSerial Serial;
FakeESP ESP;
FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }

void setup();
void renderSteps();
void onTap(int16_t, int16_t);
extern bool stepsOpen;
extern Pet pet;
extern Arduino_Canvas *gfx;

int main() {
  setup();
  pet.dbgHatchAs(4, false);
  pet.lastSeenEpoch = 20000u * 86400 + 36000;
  pet.sleeping = false;
  pet.ceremony = CER_NONE;
  pet.sickness = SICK_NONE;
  pet.jobKind = JOB_NONE;
  while (pet.hasLearnOffer()) pet.declineLearn();
  assert(!pet.claimStamp() && !pet.spendDig());
  pet.addSteps(249);
  assert(!pet.passport.ready());
  pet.addSteps(1);
  assert(pet.passport.ready());
  const uint32_t walked = pet.stepTotal;
  stepsOpen = true;
  onTap(300, 104);
  renderSteps();
  assert(gfx->frameReady);
  onTap(145, 294);
  assert(pet.passport.stops == 1 && pet.passport.digs == 1);
  assert(!pet.claimStamp());
  assert(pet.gymSteps == 250 + Pet::gymStepsNeed(0) / 4);
  onTap(300, 294);
  assert(pet.passport.digs == 0);
  gfx->frameReady = false;
  renderSteps();
  assert(gfx->frameReady);
  onTap(160, 360);
  for (int row = 0; row < 8; row += 2)
    for (int col = 0; col < 10; col += 2)
      onTap(98 + 30 * col, 119 + 30 * row);
  onTap(295, 360);
  onTap(300, 348);
  renderSteps();
  onTap(120, 304);
  renderSteps();
  onTap(170, 350);
  onTap(160, 348);
  onTap(105, 130);
  assert(!stepsOpen);
  pet.payTale(TALE_COOKIE, 0, 0);
  assert(pet.claimStamp());
  for (int i = 0; i < 4; i++) pet.tourFinish(i, 2, 28);
  assert(pet.stepTotal == walked && pet.claimStamp());
  assert(pet.passport.region() == 1 && pet.passport.leg() == 0);
  pet.addSteps(88);
  std::vector<uint8_t> backup(SAVE_MAX_BYTES);
  size_t n = saveExport(backup.data(), backup.size());
  assert(n > 0 && pet.spendDig());
  assert(saveImport(backup.data(), n));
  Pet restored;
  restored.begin();
  assert(restored.passport.stops == 3 && restored.passport.progress == 88);
  assert(restored.passport.digs == 2);
  restored.passport.digs = Passport::maxDigs;
  restored.passport.advance(1000);
  assert(!restored.claimStamp() && restored.passport.ready());
  restored.parentGames = 1;
  restored.gamesToday = 1;
  restored.coinDay = restored.lastSeenEpoch / 86400;
  assert(!restored.spendDig());
  for (int id = 1; id <= guideCount; id++) {
    GuideEntry entry = guideEntry(id);
    assert(entry.name && entry.first < TYPE_COUNT);
    assert(entry.second == T_NONE || entry.second < TYPE_COUNT);
  }
  assert(!strcmp(guideEntry(810).name, "GROOKEY"));
  assert(!strcmp(guideEntry(1025).name, "PECHARUNT"));
  Passport book;
  book.stops = 26;
  assert(book.region() == 8 && book.goal() == 1000);
  book.stops++;
  assert(book.region() == 0 && book.goal() == 250);
  book.version = 2;
  assert(!book.valid());

  for (uint32_t seed = 0; seed < 100; seed++) {
    Mina wall;
    wall.nova(seed, 1);
    assert(wall.faltam() > 0);
    uint16_t found = 0;
    for (int i = 0; i < 38; i++) {
      uint16_t mask = 0;
      wall.bate((i * 3) % MINA_W, (i / 4) % MINA_H, i % 2, &mask);
      assert(!(found & mask));
      found |= mask;
    }
    assert(wall.acabou());
  }
  puts("PASS passport, dig, UI, gym credit, saved progress and reward limits");
}

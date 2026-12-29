#include "Arduino.h"
#include "pet.h"
#include "powersave.h"
#include "touch_queue.h"
#include <cassert>

uint32_t g_seed = 1234;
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
void handleTouch();
void startGame();
void startSpeedGame();
extern Pet pet;
extern bool emuPowerKey, screenOff, gameOpen, spdOpen;
extern uint8_t gameScore, placeScene, fishPhase, cookStirs;
extern bool cooking;
extern uint32_t fishBiteAt;
extern float ballX, ballY;
extern int16_t spdX, spdY;
extern uint16_t spdHits;

static void finger(int x, int y, bool down) {
  g_touchX = x; g_touchY = y; g_touchDown = down;
  emuFireInterrupt();
  handleTouch();
}

int main() {
  TouchQueue q;
  TouchSample s;
  q.record(true, {10, 11, 1});
  q.record(true, {80, 11, 5});
  q.record(false, {});
  q.record(true, {34, 45, 10});
  q.record(false, {});
  assert(q.read(s) && s.x == 10 && s.at == 1);
  assert(q.read(s) && s.x == 80 && s.at == 5);
  assert(!q.read(s) && q.pending());
  assert(q.read(s) && s.x == 34 && s.at == 10);
  assert(!q.read(s) && !q.pending());
  for (int i = 0; i < 7; ++i) { q.record(true, {}); q.record(false, {}); }
  for (int i = 0; i < 6; ++i) { assert(q.read(s)); assert(!q.read(s)); }
  assert(!q.pending());

  FrameSchedule frames;
  assert(frames.due(1, 0, 100));
  frames.finish(UINT32_MAX - 20);
  frames.requested = true;
  assert(!frames.due(33, 0, 500));
  assert(frames.due(34, 0, 500));
  frames.finish(70);
  assert(!frames.due(130, 34, 500));
  assert(frames.due(534, 34, 500));

  setup();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  if (pet.isEgg()) pet.dbgHatchAs(6, false);
  while (pet.hasLearnOffer()) pet.declineLearn();
  pet.sleeping = false;
  emuSetMillis(millis() + 100);
  emuPowerKey = true;
  loop();
  assert(screenOff && !emuPowerKey);
  emuSetMillis(millis() + 35);
  emuPowerKey = true;
  loop();
  assert(!screenOff && !emuPowerKey);

  startGame();
  assert(gameOpen);
  finger(ballX, ballY, true);
  assert(gameScore == 1);
  finger(ballX, ballY, true);
  finger(ballX, ballY, false);
  assert(gameScore == 1);
  ballX = ballY = 233;
  finger(233, 22, true);
  assert(gameOpen);
  finger(233, 150, true);
  finger(233, 150, false);
  assert(gameOpen && gameScore == 1);
  ballY = 40;
  finger(233, 22, true);
  finger(233, 22, false);
  assert(gameOpen && gameScore == 2);
  gameOpen = false;
  startSpeedGame();
  assert(spdOpen);
  finger(spdX, spdY, true);
  assert(spdHits == 1);
  finger(spdX, spdY, false);
  assert(spdHits == 1);
  spdOpen = false;

  placeScene = 7;  // lake
  fishPhase = 0;
  finger(150, 400, true);
  assert(fishPhase == 1);
  finger(150, 400, false);
  assert(fishPhase == 1);
  auto caught = pet.tally[TALLY_FISH];
  for (int offset : {-500, 801, 400}) {
    fishPhase = 1;
    fishBiteAt = millis() - offset;
    finger(230, 200, true);
    assert(fishPhase == 0);
    if (offset == 400) ++caught;
    assert(pet.tally[TALLY_FISH] == caught);
    finger(230, 200, false);
    assert(pet.tally[TALLY_FISH] == caught);
  }
  placeScene = 9;  // kitchen
  cooking = true;
  cookStirs = 0;
  finger(220, 200, true);
  assert(cookStirs == 1);
  finger(220, 200, false);
  assert(cookStirs == 1);
  puts("PASS queued contacts, DMA guard, PWR, single-hit games and fishing");
}

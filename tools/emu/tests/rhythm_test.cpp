#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "pet.h"
#include "audio.h"
#include "i18n.h"
#include "species.h"
#include <cstdio>

uint32_t g_seed = 123;
FakeSerial Serial;
FakeESP ESP;
FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
extern Pet pet;
extern Arduino_Canvas *gfx;
extern uint8_t sgPhase, sgN, sgI, sgRounds, fpMisses;
extern uint16_t sgGap[], fpScore;
extern uint32_t sgNextAt;
extern int g_emuSfxCount;
extern uint8_t g_emuLastSfx;
extern bool g_emuRhythmActive, screenOff;
void setup();
void loop();
void fpLeave();
void emuSetMillis(uint32_t);
void renderFunPack();
void fpTap(int16_t, int16_t);
void startFunPackGame(uint8_t);
void songStart();

static int failures;
static void check(bool ok, const char *what) {
  if (!ok) { printf("FAIL %s\n", what); ++failures; }
}

static void setTime(uint32_t at) {
  (void)millis();  // Consume wall time spent drawing the previous frame.
  emuSetMillis(at);
}

static void frame(uint32_t at, int expected) {
  setTime(at);
  renderFunPack();
  unsigned mask = 0;
  for (int i = 0; i < sgN; ++i) {
    int x = 90 + i * 286 / (sgN - 1);
    if (gfx->buffer()[190 * 466 + x] == UI_BAR_WARN) mask |= 1u << i;
  }
  if (mask != (expected < 0 ? 0u : 1u << expected)) {
    printf("FAIL at %u expected index %d, yellow mask %x\n", at, expected, mask);
    ++failures;
  }
}

int main() {
  setup();
  setLang(LANG_KO);
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  pet.dbgHatchAs(25, false);
  pet.sleeping = false;
  startFunPackGame(MINI_SONG);
  loop();
  check(g_emuRhythmActive && sgI == 0, "prepare amplifier before first cue");
  screenOff = true;
  loop();
  check(!g_emuRhythmActive, "release amplifier while screen is off");
  screenOff = false;
  loop();
  check(g_emuRhythmActive, "prepare again on wake");
  fpLeave();
  loop();
  check(!g_emuRhythmActive, "release amplifier on exit");

  startFunPackGame(MINI_SONG);
  sgGap[0] = sgGap[1] = 280;
  uint32_t first = sgNextAt;
  int sounds = g_emuSfxCount;
  frame(first - 100, -1);
  for (int i = 0; i < 3; ++i) {
    uint32_t now = sgNextAt;
    frame(now, i);
    frame(now + 80, i);
    fpTap(233, 240);
    check(g_emuLastSfx == SFX_BEAT && g_emuSfxCount == sounds + i + 1, "one sound per cue");
    check(sgPhase == 0, "listen through last cue");
    frame(now + 180, -1);
  }
  check(sgPhase == 1 && sgI == 0, "first response ready");
  for (int i = 0; i < 3; ++i) {
    uint32_t now = first + 1100 + i * 280;
    setTime(now);
    fpTap(233, 240);
    frame(now + 30, i);
    check(g_emuLastSfx == SFX_BEAT && g_emuSfxCount == sounds + 4 + i, "one sound per tap");
    frame(now + 180, -1);
  }
  check(fpScore == 3 && sgRounds == 1 && sgPhase == 2, "score exactly once");
  frame(sgNextAt, -1);
  check(sgPhase == 0 && sgI == 0, "new round");
  frame(sgNextAt, 0);
  songStart();
  frame(millis() + 20, -1);
  setTime(UINT32_MAX - 1059);
  songStart();
  sgGap[0] = sgGap[1] = 440;
  frame(sgNextAt, 0);
  frame(sgNextAt, 1);
  frame(sgNextAt, 2);
  frame(sgNextAt, -1);
  check(sgPhase == 1, "input ready across millis wrap");
  frame(sgNextAt, -1);
  check(fpMisses == 1 && sgPhase == 2, "timeout costs one life");
  sgRounds = 10;
  fpScore = 40;
  frame(sgNextAt, -1);
  check(sgN == 8, "maximum pattern length");
  sounds = g_emuSfxCount;
  for (int i = 0; i < 8; ++i) {
    uint32_t now = sgNextAt;
    frame(now, i);
    frame(now + 100, i);
  }
  frame(sgNextAt, -1);
  check(g_emuSfxCount == sounds + 8 && sgPhase == 1, "eight distinct cues by ear");
  fpTap(233, 240);
  frame(millis() + 2600, -1);
  check(fpMisses == 2 && sgPhase == 2, "unfinished response costs one life");
  printf("rhythm failures: %d\n", failures);
  return failures != 0;
}

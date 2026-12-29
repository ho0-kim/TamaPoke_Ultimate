#include "Arduino.h"
#include "pet.h"
#include "tilt_control.h"
#include "arcade.h"
#include <cassert>

uint32_t g_seed = 171;
FakeSerial Serial;
FakeESP ESP;
FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }

void setup();
void handleTouch();
void renderFunPack();
void startFunPackGame(uint8_t game);
extern Pet pet;
extern TiltControl gameTilt;
extern bool fpOpen;
extern uint8_t fpGame, fpMisses;
extern uint16_t fpScore;
extern uint32_t fpEndAt, fpOverUntil;
extern float mzBX, mzBY, mzVX, mzVY, rllX, rllY, rllVX, rllVY, ctBallX, blAngle, sdX, brkPad;

static void finger(bool down, int x = 372, int y = 92) {
  g_touchX = x; g_touchY = y; g_touchDown = down;
  emuFireInterrupt();
  handleTouch();
}

static void stable(TiltControl &c, uint32_t start) {
  c.feed(-0.6f, 0, 0.8f, start - 1);
  c.feed(-0.6f, 0, 0.8f, start + 60);
  for (int i = 0; i < 9; ++i) {
    assert(c.status() == TiltControl::Sampling);
    c.feed(0.25f + (i % 2) * 0.006f, -0.2f, 1.05f, start + 80 + i * 16);
  }
  assert(c.status() == TiltControl::Centered);
  assert(!c.right(start + 210) && !c.down(start + 210));
}

static void testSamples() {
  TiltControl c;
  uint32_t t = UINT32_MAX - 150;
  c.start(t);
  assert(!c.fresh(t));
  c.request(t);
  stable(c, t);
  c.feed(0.38f, -0.44f, 1.0f, t + 300);
  assert(c.right(t + 300) > 0.18f && c.down(t + 300) > 0.07f);
  c.feed(0.08f, -0.08f, 0.9f, t + 330);
  assert(c.right(t + 330) < 0 && c.down(t + 330) < 0);
  assert(c.right(t + 640) == 0 && !c.fresh(t + 640));
  c.request(1000);
  for (int i = 0; i < 70; ++i) c.feed(i % 2 ? 0.5f : -0.5f, 0, 0.9f, 1080 + 16 * i);
  c.update(2200);
  assert(c.status() == TiltControl::Unstable);
  c.feed(0.25f, -0.2f, 1, 2201);
  assert(!c.right(2201) && !c.down(2201));  // previous zero preserved
  c.request(2500);
  c.feed(0, 0, 0, 2600);
  c.update(3700);
  assert(c.status() == TiltControl::Unstable && !c.fresh(3700));
  puts("PASS sample age, noise, direction, wrap, motion and missing sensor");
}

// Screen facing up. Each row lowers just one edge from a neutral pose.
struct Edge {
  float ax, ay;
  int right, down;
};
static constexpr Edge edges[] = {
  {0, 0.342f, -1, 0}, {0, -0.342f, 1, 0},
  {-0.342f, 0, 0, -1}, {0.342f, 0, 0, 1}
};

static void testAxes() {
  for (auto mount : {round175Mount, watch206Mount}) {
    for (auto e : edges) {
      assert(TiltMount::project(mount.right, e.ax, e.ay) == e.right * 0.342f);
      assert(TiltMount::project(mount.down, e.ax, e.ay) == e.down * 0.342f);
    }
  }
  TiltControl c;
  c.feed(0, 0, -1, 100);
  c.start(100);
  for (auto e : edges) {
    c.feed(e.ax, e.ay, -0.94f, 120);
    assert(fabsf(c.right(120) - e.right * 0.302f) < 0.001f);
    assert(fabsf(c.down(120) - e.down * 0.302f) < 0.001f);
  }
  c.request(200);
  stable(c, 200);
  for (auto e : edges) {
    c.feed(0.253f + e.ax, -0.20f + e.ay, 0.91f, 500);
    assert(fabsf(c.right(500) - e.right * 0.302f) < 0.002f);
    assert(fabsf(c.down(500) - e.down * 0.302f) < 0.002f);
  }
  c.feed(0.22f, -0.17f, 1.05f, 520);
  assert(!c.right(520) && !c.down(520));
  puts("PASS four edges at start and after manual recentering, including dead zone");
}

static void testBraking() {
  for (int frame : {16, 45, 85, 100}) {
    const float dt = frame / 4.0f;
    for (int sign : {-1, 1}) {
      float v = sign * 0.30f, drift = 0;
      float elapsed = 0;
      while (v * sign > 0 && elapsed < 300) {
        v = rollingVelocity(v, -sign * 0.0006f, dt);
        if (v * sign > 0) drift += fabsf(v) * dt;
        elapsed += dt;
      }
      assert(v * sign < 0 && elapsed <= 85 && drift < 10);
      v = sign * 0.30f;
      for (int i = 0; i * dt < 170; ++i) {
        v = rollingVelocity(v, 0, dt);
        assert(v * sign >= 0);
      }
      assert(!v);
    }
  }
  puts("PASS braking at 16/45/85/100 ms per frame, no neutral rebound");
}

static void testSteering(uint8_t game, float &horizontal, float *vertical = nullptr) {
  for (auto e : edges) {
    gameTilt.feed(0, 0, -1, millis());
    startFunPackGame(game);
    float x = horizontal, y = vertical ? *vertical : 0;
    emuSetMillis(millis() + 45);
    gameTilt.feed(e.ax, e.ay, -0.94f, millis());
    renderFunPack();
    assert(e.right ? (horizontal - x) * e.right > 0 : horizontal == x);
    if (vertical) assert(e.down ? (*vertical - y) * e.down > 0 : *vertical == y);
  }
  printf("PASS game %u maps all four sensor directions to the expected movement\n", game);
}

static void testGame(uint8_t game, float &position) {
  gameTilt.feed(-0.3f, 0.2f, 0.95f, millis());
  startFunPackGame(game);
  assert(fpOpen && fpGame == game);
  float start = position;
  fpScore = 4;
  uint32_t deadline = fpEndAt;
  emuSetMillis(millis() + 45);
  renderFunPack();
  assert(position == start);
  finger(true);
  emuSetMillis(millis() + 45);
  renderFunPack();
  assert(position == start);
  if (game == MINI_MAZE) mzVX = mzVY = 0.2f;
  if (game == MINI_ROLL) rllVX = rllVY = 0.2f;
  finger(false);
  assert(gameTilt.status() == TiltControl::Sampling);
  if (game == MINI_MAZE) assert(!mzVX && !mzVY);
  if (game == MINI_ROLL) assert(!rllVX && !rllVY);
  auto request = millis();
  stable(gameTilt, request);
  emuSetMillis(request + 215);
  renderFunPack();
  assert(position == start);
  assert(fpScore == 4 && fpEndAt == deadline && !fpMisses);
  finger(true);
  finger(true, 221, 251);
  finger(false);
  assert(gameTilt.status() != TiltControl::Sampling);
  finger(true, 309, 225);
  emuSetMillis(millis() + 45);
  renderFunPack();
  assert(position > start);
  finger(false);
  printf("PASS game %d center, hold, score, deadline, cancel and drag\n", game);
}

int main() {
  testSamples();
  testAxes();
  testBraking();
  setup();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  pet.dbgHatchAs(6, false);
  while (pet.hasLearnOffer()) pet.declineLearn();
  pet.sleeping = false;
  testSteering(MINI_MAZE, mzBX, &mzBY);
  testSteering(MINI_ROLL, rllX, &rllY);
  testSteering(MINI_BRICK, brkPad);
  testSteering(MINI_CATCH, ctBallX);
  testSteering(MINI_SLED, sdX);
  testSteering(MINI_BALANCE, blAngle);
  testGame(MINI_MAZE, mzBX);
  testGame(MINI_ROLL, rllX);
  testGame(MINI_BRICK, brkPad);
  testGame(MINI_CATCH, ctBallX);
  testGame(MINI_SLED, sdX);
  testGame(MINI_BALANCE, blAngle);
  startFunPackGame(MINI_SHAKE);
  finger(true); finger(false);
  assert(gameTilt.status() != TiltControl::Sampling);
  startFunPackGame(MINI_ROLL);
  fpOverUntil = millis() + 3000;
  finger(true); finger(false);
  assert(gameTilt.status() != TiltControl::Sampling);
  puts("PASS no reset during shake game or results");
}

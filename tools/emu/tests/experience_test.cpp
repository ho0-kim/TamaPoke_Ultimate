#include "Arduino.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "save.h"
#include <cstdio>
uint32_t g_seed=7; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false; bool wasPressed=false;
uint32_t millis(){return 0;} void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;} String FakeSerial::readStringUntil(char){return String("");}
void sfxPlay(uint8_t){}
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++;}

static const uint32_t DAY0 = 20795UL * 86400;
static uint32_t at(int day, int h, int m = 0) { return DAY0 + day * 86400UL + h * 3600UL + m * 60UL; }

static void passiveGrowth() {
  Pet p;
  p.begin();
  p.dbgHatchAs(1, false);
  p.update(60UL * PET_TICK_MS);
  ck(p.level() == 1 && p.levelProgress() == 5, "one hour adds 5 EXP");
  p.sleeping = true;
  p.update(120UL * PET_TICK_MS);
  ck(p.levelProgress() == 10, "sleep does not stop growth");
  p.setClock(at(0,12));
  p.syncClock(at(0,13));
  ck(p.levelProgress() == 15, "one hour offline also adds 5 EXP");
  p.syncClock(at(0,13));
  ck(p.levelProgress() == 15, "the same timestamp cannot pay twice");
  p.syncClock(at(30,13));
  ck(p.level() == 17 && p.levelProgress() == 95, "offline catch-up stops at two weeks");
  p.setLevel(99);
  p.gainExperience(UINT16_MAX);
  ck(p.level() == MAX_LEVEL && !p.levelProgress(), "experience saturates without wrapping");
  p.newEgg();
  p.gainExperience(100);
  ck(p.isEgg() && p.level() == 1 && !p.levelProgress(), "no experience for eggs");
  p.dbgHatchAs(1, false);
  p.frozen = true;
  p.gainExperience(100);
  p.syncClock(at(31,13));
  ck(p.level() == 1 && !p.levelProgress(), "frozen companions never gain experience");
}

static void activities() {
  Pet p;
  p.dbgHatchAs(1, false);
  p.fullness = p.hygiene = 70;
  p.feed(); p.feed();
  p.clean(); p.clean();
  ck(p.levelProgress() == 20, "only needed meals and baths count");
  p.playResult(0);
  p.trainSpeed(0);
  ck(p.levelProgress() == 20, "empty sessions give nothing");
  p.trainStrength(25);
  ck(p.levelProgress() == 50, "a session caps at 30 EXP");
  p.addSteps(99);
  p.addSteps(201);
  ck(p.levelProgress() == 53 && p.stepsToday() == 300, "step batches count every hundred even before a clock fix");
  p.setClock(at(0,12));
  ck(p.startTrip(1), "trip starts");
  p.callBackTrip();
  ck(p.levelProgress() == 53, "no reward for recalling early");
  ck(p.startTrip(1), "second trip starts");
  p.setClock(p.jobUntil);
  p.finishTripIfDue();
  p.finishTripIfDue();
  ck(p.levelProgress() == 88 && p.expNotice == 35, "a completed trip awards 35 once");
  p.readTale();
  ck(p.startJob(JOB_CAFE), "the partner can start work after a trip");
  p.setClock(p.jobUntil);
  p.dbgTick();
  p.dbgTick();
  ck(p.level() == 2 && p.levelProgress() == 8, "one job pays 20 EXP once and carries the excess");
  Pet q;
  q.dbgHatchAs(1, false);
  for (int i=0; i<5; ++i) q.playResult(10);
  ck(q.level() == 2 && !q.levelProgress(), "five sessions with 10 points earn one level");
  q.fullness = q.energy = q.joy = q.hygiene = 80;
  q.gainExperience(1499);
  ck(q.level() == 16 && q.levelProgress() == 99 && q.canEvolveNow(), "experience unlocks evolution");
  q.deferEvolution(false);
  q.gainExperience(1);
  ck(q.evolutionOffered() && (q.medals & MED_LV10), "level-up reopens Later and awards medals");
}

static void guideRewards() {
  Pet p;
  p.dbgHatchAs(1, false);
  p.fullness = p.hygiene = 90;
  p.feed();
  p.clean();
  ck(!p.levelProgress(), "90 is outside both care awards");
  p.fullness = p.hygiene = 89;
  p.feed();
  p.clean();
  ck(p.levelProgress() == 20, "89 pays each care award");
  p.quizDone(0);
  ck(p.levelProgress() == 20, "no quiz EXP without a correct answer");
  p.quizDone(1);
  ck(p.levelProgress() == 35, "one correct answer pays 15 EXP");
  p.quizDone(4);
  p.quizDone(QUIZ_QUESTIONS);
  ck(p.levelProgress() == 95, "four correct answers and a perfect quiz both pay 30");
  ck(ExpRules::game(0) == 0 && ExpRules::game(1) == 11 &&
     ExpRules::game(19) == 29 && ExpRules::game(UINT16_MAX) == 30, "game minimum and cap");
}

static void migration() {
  Preferences old;
  old.begin("tamapoke",false);
  old.putBool("froz", false);
  old.putShort("dexn", 1);
  old.putUInt("age", 630);
  old.putUShort("lvlb", 21);
  old.remove("xp");
  Pet p;
  p.begin();
  ck(p.level() == 32 && p.levelProgress() == 50, "pre-EXP age, daily bonus and partial level migrate together");
  p.gainExperience(49);
  p.saveNow();
  Pet q;
  q.begin();
  ck(q.level() == 32 && q.levelProgress() == 99, "a reboot never reapplies the legacy bonus");
  old.remove("xp");
  old.putUInt("age", UINT32_MAX);
  Pet r;
  r.begin();
  ck(r.level() == 100 && !r.levelProgress(), "very old saves cannot wrap the level");
  old.end();
  for (int i=0; i<EXP_PER_LEVEL; ++i) {
    for (bool held : {false,true}) {
      PartyExt x{};
      x.live = PartyExt::encode(held, i);
      if (!x.valid() || x.progress() != i || x.held() != held) {
        ck(false, "party progress and hold round trip");
        return;
      }
    }
  }
  ck(true, "all 200 party progress and hold combinations round trip");
}

int main() {
  passiveGrowth();
  activities();
  guideRewards();
  migration();
  return bad ? 1 : 0;
}

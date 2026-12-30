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
#include "evolution_fixture.h"
#include "evolution_lines.h"
#include "uifont.h"
#include "cjk.h"

static int tinyWidth(const char *s) {
  int width = 0;
  for (const unsigned char *c=(const unsigned char *)s; *c; ++c) {
    if (*c >= 127) return cjkCols(s) * 6;
    if (*c >= 32) width += UIF_TINY.g[*c-32].adv;
  }
  return width;
}

static void checkLines(const Pet &p, const EvolutionRule &r, bool compact) {
  const RuleLines lines(p, r, compact);
  if (lines.overflow || !lines.count || (compact && lines.count > 2)) {
    printf("FAIL row count %d -> %d\n",p.speciesId,r.target);
    ++bad;
  }
  for (int i=0; i<lines.count; ++i) {
    const auto &e = lines.entries[i];
    const int space = compact ? RuleLines::pairWidth - tinyWidth(speciesName(r.target)) : RuleLines::detailWidth;
    if (!e.met || !*e.label || tinyWidth(e.label) > space) {
      printf("FAIL guide %d -> %d lang=%d width=%d %s\n",p.speciesId,r.target,gLang,tinyWidth(e.label),e.label);
      ++bad;
    }
  }
}

int main() {
  gRegionArt = 0xffff;
  int paths = 0;
  for (int d = 1; d <= DEX_COUNT; ++d) {
    int16_t targets[EEVEE_EVO_COUNT];
    Pet p;
    p.dbgHatchAs(d, false);
    unsigned n = p.evolutionTargets(targets);
    if (n != unsigned(EVO_OFFSETS[d+1] - EVO_OFFSETS[d]) || !!n != !!DEX_TBL[d].evolvesTo) {
      printf("FAIL missing path at %d\n",d); bad++;
    }
    for (unsigned i=0; i<n; ++i) {
      Pet q;
      q.dbgHatchAs(d, false);
      const auto &r = *q.pathTo(targets[i]);
      meetConditions(q,r);
      for (int l=0; l<LANG_COUNT; ++l) {
        setLang((Lang)l);
        checkLines(q, r, false);
        if (n > 1) checkLines(q, r, true);
      }
      if (!q.evolveTo(r.target) || q.speciesId != r.target || (r.item && q.hasEvoItem(r.item))) {
        printf("FAIL path %d -> %d\n",d,r.target); bad++;
      }
      paths++;
    }
  }
  ck(paths==485 && !bad,"all 1025 species and all 485 routes, including branches and all guide languages");
  Pet p;
  auto start = [&](int d) {
    p.dbgHatchAs(d,false);
    p.fullness = p.joy = p.hygiene = p.energy = 100;
    p.setLevel(100);
    p.lastSeenEpoch=12*3600;
  };
  start(133);
  p.bond=49;
  ck(!p.canEvolveNow(),"friendship below 50 blocks both time branches");
  p.bond=50;
  for (unsigned h : {5,6,19,20}) {
    p.lastSeenEpoch=h*3600;
    bool night=h==5 || h==20;
    ck(p.evolutionReady(*p.pathTo(197))==night && p.evolutionReady(*p.pathTo(196))!=night,"local clock boundary");
  }
  setLang(LANG_KO);
  p.bond=72;
  p.lastSeenEpoch=12*3600;
  const RuleLines day(p,*p.pathTo(196),true), night(p,*p.pathTo(197),true);
  ck(day.count==2 && night.count==2 && day.entries[0].met && night.entries[0].met &&
     strstr(day.entries[0].label,"72/50") && day.entries[1].met && !night.entries[1].met,
     "friendship progress is separate from day and night eligibility");
  start(757);
  p.ivHp=7; p.ivSpe=p.ivDef=p.ivAtk=0;
  ck(!p.canEvolveNow(),"male Salandit does not evolve");
  ck(p.finalForm(), "a partner without a gender-compatible path can finish its growth");
  p.ivHp=0;
  ck(p.canEvolveNow(),"female Salandit evolves");
  start(57);
  p.moves[0] = MV_RAGE_FIST;
  p.recordEvolution(EvoTask::Uses,20,MV_STOMP);
  p.recordEvolution(EvoTask::Uses,19,MV_RAGE_FIST);
  ck(!p.canEvolveNow(),"count only the required move");
  p.recordEvolution(EvoTask::Uses,1,MV_RAGE_FIST);
  ck(p.canEvolveNow(),"twentieth use meets the gate");
  start(705);
  weatherClear();
  ck(!p.canEvolveNow(),"unknown weather is not rain");
  WeatherNow now;
  now.kind = WX_RAIN;
  weatherSet(now, millis()-WEATHER_FRESH_MS-1);
  ck(!p.canEvolveNow(),"stale rain cannot evolve");
  weatherSet(now,millis());
  ck(p.canEvolveNow(),"current local rain qualifies");
  start(922);
  p.addSteps(999);
  ck(!p.canEvolveNow(),"not enough steps");
  p.addSteps(1);
  ck(p.canEvolveNow(),"one thousand steps");
  start(999);
  p.autoEvolve = true; p.coins = 999;
  ck(p.canEvolveNow() && !p.automaticEvolution(), "automatic evolution never spends coins");
  p.evolve();
  ck(p.speciesId==999 && p.coins==999 && p.evolveTo(1000) && !p.coins, "only explicit confirmation pays the exact price");
  Pet traveler;
  traveler.dbgHatchAs(95,false);
  traveler.lastSeenEpoch=12*3600;
  traveler.fullness=traveler.joy=traveler.hygiene=traveler.energy=100;
  traveler.coins=40;
  traveler.prepareEvolution(208);
  traveler.prepareEvolution(208);
  ck(!traveler.canEvolveNow(),"metal coat needs a trade");
  ck(traveler.startTrip(0), "trade trip departs");
  traveler.callBackTrip();
  ck(!traveler.canEvolveNow() && traveler.evoEquipped, "recalling the traveler never counts as a trade");
  ck(traveler.startTrip(0), "second trade trip departs");
  traveler.lastSeenEpoch = traveler.jobUntil;
  traveler.finishTripIfDue();
  ck(traveler.tripTale==TALE_TRADE && traveler.tripFriend>0,"the NPC trade has a named counterpart and a return story");
  ck(traveler.evolveTo(208),"NPC trades with a held item on trip return");
  Pet cord;
  cord.dbgHatchAs(64,false);
  cord.lastSeenEpoch=12*3600;
  cord.fullness=cord.joy=cord.hygiene=cord.energy=100;
  cord.evoBag.add(15);
  ck(cord.equipEvoItem(15) && cord.startTrip(0),"take a linking cord on an NPC trip");
  cord.lastSeenEpoch = cord.jobUntil;
  cord.finishTripIfDue();
  ck(cord.canEvolveNow() && cord.equipEvoItem(15) && !cord.canEvolveNow(),
     "putting the cord away cannot bypass its cost");
  ck(cord.equipEvoItem(15) && cord.evolveTo(65) && !cord.hasEvoItem(15),
     "put the cord back to complete the NPC evolution");
  return bad ? 1 : 0;
}

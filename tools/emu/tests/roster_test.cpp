// Runtime checks for regional progression and sprite availability.
#include "Arduino.h"
#include "dex.h"
#include "trainers.h"
#include "noart.h"
#include <cstdio>
#include <cstring>
uint32_t g_seed=1; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false; bool wasPressed=false;
uint32_t millis(){return 0;} void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;} String FakeSerial::readStringUntil(char){return String("");}
void sfxPlay(uint8_t){}
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++;}

int main(){

  for (int r=0; r<GYM_REGIONS; r++){
    const TrainerSet &ts = TRAINER_SETS[r];
    uint8_t prevTop=0;
    int outOfRegion=0;
    for (int i=0;i<TRAINER_COUNT;i++){
      const Trainer &t = ts.list[i];
      uint8_t top=0;
      for (int k=0;k<t.count;k++){
        const TrainerMon &m = t.team[k];
        if (m.level > top) top = m.level;
      }
      // Johto allows a small drop from Jasmine to Pryce.
      if (top + 8 < prevTop) outOfRegion++;
      if (top > prevTop) prevTop = top;
    }
    char m[96];
    snprintf(m,sizeof(m),"%s: the ladder never collapses in difficulty", ts.region);
    ck(outOfRegion==0, m);
  }

  // the champion should be the hardest thing in each ladder
  for (int r=0; r<GYM_REGIONS; r++){
    const TrainerSet &ts = TRAINER_SETS[r];
    uint8_t champ=0, best=0;
    for (int k=0;k<ts.list[TRAINER_COUNT-1].count;k++)
      if (ts.list[TRAINER_COUNT-1].team[k].level > champ)
        champ = ts.list[TRAINER_COUNT-1].team[k].level;
    for (int i=0;i<TRAINER_COUNT-1;i++)
      for (int k=0;k<ts.list[i].count;k++)
        if (ts.list[i].team[k].level > best) best = ts.list[i].team[k].level;
    char m[96];
    snprintf(m,sizeof(m),"%s: the champion tops the ladder (%u vs %u)", ts.region, champ, best);
    ck(champ >= best, m);
  }

  // Johto includes many Kanto species. Galar and Paldea must work with a single pack.
  for (int r=1; r<GYM_REGIONS; r++){
    const TrainerSet &ts = TRAINER_SETS[r];
    int own=0, total=0;
    uint16_t lo = REGIONS[r].lo, hi = REGIONS[r].hi;
    for (int i=0;i<TRAINER_COUNT;i++)
      for (int k=0;k<ts.list[i].count;k++){
        total++;
        uint16_t d = ts.list[i].team[k].dex;
        if (d >= lo && d <= hi) own++;
      }
    char m[110];
    snprintf(m,sizeof(m),"%s: %d of %d creatures are its own generation", ts.region, own, total);
    if (r >= 7) ck(own == total, "each new ladder can run with only its own pack");
    ck(own >= 8, m);              // enough to prove it is the right table
  }

  {
    int offenders = 0;
    for (uint8_t r = 0; r < GYM_REGIONS; r++) {
      const TrainerSet &ts = TRAINER_SETS[r];
      for (int i = 0; i < TRAINER_COUNT; i++)
        for (int k = 0; k < ts.list[i].count; k++) {
          int16_t d = (int16_t)ts.list[i].team[k].dex;
          if (!speciesHasArt(d)) {
            printf("      %s %s slot%d: dex %d has no sprite\n",
                   ts.region, ts.list[i].name, k, (int)d);
            offenders++;
          }
        }
    }
    ck(offenders == 0, "no trainer fields a creature with no sprite art");
    ck(!speciesHasArt(0) && !speciesHasArt(DEX_COUNT + 1), "out-of-range dex IDs have no sprite");
  }

  printf("%s\n", bad?"FAILURES":"all good");
  return bad?1:0;
}

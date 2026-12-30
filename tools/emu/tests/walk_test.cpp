#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "home_walk.h"
#include "pet.h"
#include "sdmon.h"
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
extern PaintedScene gPainted;
extern homeWalk::Walker walker;
extern Arduino_Canvas *gfx;
extern bool partyOpen;
void handleTouch();
void setup();
void render();
void ensureMon();
void onTap(int16_t,int16_t);
bool inPetZone(int16_t,int16_t);
void emuSetMillis(uint32_t);
void emuSetSpriteDir(const char *);

static int failures;
static void check(bool ok, const char *what) {
  printf("%s %s\n",ok ? "PASS" : "FAIL",what);
  if (!ok) ++failures;
}

static void finger(int x, int y, bool down) {
  g_touchX=x; g_touchY=y; g_touchDown=down;
  emuFireInterrupt();
  emuSetMillis(millis()+40);
  handleTouch();
}

static void frame() {
  emuSetMillis(millis()+100);
  render();
}

int main() {
  homeWalk::Walker test;
  test.go(-5,0,homeWalk::home,true,UINT32_MAX-50);
  check(test.targetX==132 && test.targetY==244 && !test.step(10,false) && test.x<233,
        "clock wrap and distant ground clamp");
  for (int i=1;i<=12;i++) test.step(i*100,false);
  check(test.x==132 && test.y==244 && test.percent()==72 && !test.directed, "far edge without overshoot");
  test.go(490,400,homeWalk::home,false,1200);
  test.step(1300,true);
  check(test.x==132,"power saver skips the first frame");
  for (int i=1;i<=150;i++) test.step(1200+i*100,true);
  check(test.x==334 && test.y==304 && test.percent()==100, "near edge stays above EXP");
  setup();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  pet.dbgHatchAs(25,false);
  pet.lastSeenEpoch=1767225600UL+43200;
  pet.fullness=pet.energy=pet.hygiene=pet.joy=95;
  pet.sleeping=false;
  while (pet.hasLearnOffer()) pet.declineLearn();
  ensureMon();
  frame();
  check(gPainted.id>=PIC_HAB_FIRST && gPainted.id<PIC_HAB_END,"default habitat has priority");
  finger(122,150,true);
  finger(260,150,true);
  finger(320,150,true);
  finger(320,150,false);
  check(partyOpen && !walker.directed,"swiping over the ground opens the party without walking");
  partyOpen=false;
  finger(122,150,true);
  finger(122,150,false);
  frame();
  check(walker.directed && walker.x<233 && walker.y<304,"tap blank ground to walk into depth");
  onTap(332,254);
  for (int i=0;i<17;i++) frame();
  check(walker.x==332 && walker.y==254 && !walker.directed,"change course in flight");
  int x=(walker.ink.left+walker.ink.right)/2, y=(walker.ink.top+walker.ink.bottom)/2;
  check(inPetZone(x,y) && !inPetZone(180,235),"ink follows the walking sprite");
  onTap(x,y);
  check(!walker.directed && pet.showHeart(),"tap the moving partner to pet it");
  pet.sleeping=true;
  onTap(150,171);
  check(!walker.directed,"sleep blocks walking");
  pet.sleeping=false;
  pet.itinerary.arrive(journey::Short,pet.lastSeenEpoch,511,0);
  frame();
  onTap(163,150);
  for (int i=0;i<12;i++) frame();
  check(walker.x==185 && walker.y==262,"trip bounds keep the controls clear");
  onTap(105,200);
  check(pet.itinerary.stamps.has(0) && !walker.directed,"the landmark wins over walking");
  pet.itinerary={};
  emuSetSpriteDir(".");
  pet.sceneryPick=0;
  frame();
  check(!gPainted.px,"missing biome falls back to drawing");
  FILE *f=fopen("bio0.bin","wb");
  if (!f) return 1;
  const unsigned char header[]={'T','S','C','N',210,1,210,1,0,0};
  fwrite(header,1,10,f);
  fclose(f);
  gPainted.forget();
  frame();
  check(!gPainted.px && gPainted.missing,"truncated image uses drawn fallback");
  emuSetSpriteDir(SPRITE_DIR);
  gPainted.forget();
  for (int i=0;i<PIC_BIO_COUNT;++i) {
    pet.sceneryPick=i;
    pet.lastSeenEpoch=1767225600UL+43200;
    frame();
    check(gPainted.id==PIC_BIO_FIRST+i && !gPainted.night && gPainted.px,"installed biome by day");
    if (!gPainted.px) continue;
    uint16_t day=gPainted.px[100];
    pet.lastSeenEpoch+=36000;
    frame();
    check(gPainted.night && gPainted.px && day!=gPainted.px[100],"same biome dimmed at night");
  }
  return failures ? 1 : 0;
}

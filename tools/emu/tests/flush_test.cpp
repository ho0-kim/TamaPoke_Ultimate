// Check the actual panel transfer, including overlays drawn after the scene.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "weather.h"
#include "i18n.h"
#include "battle_hall.h"
#include <cstdio>
#include <cstring>
uint32_t g_seed=7; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
// wasPressed lives in the sketch and millis() in clock.cpp; both are linked in
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;}
String FakeSerial::readStringUntil(char){return String("");}
void setup(); void render();
uint8_t uiCurrentScreen();
extern const char *const SCREEN_NAME[];
extern Arduino_Canvas *gfx;
extern Pet pet;
extern uint8_t settingsPage;
extern bool cardOpen, galleryOpen, clockOpen, kbOpen, menuOpen, partyOpen, partyPick;
extern bool trainOpen, movePickOpen, battleOpen, gymOpen, playerOpen;
extern uint8_t cardPage;
extern uint8_t partyDetail, boxDetail;
extern bool boxOpen, releaseConfirm;
extern Party party;
void startBattle(int16_t dex, uint8_t lvl);

static int bad = 0;
static void clearAll(){
  cardOpen=galleryOpen=clockOpen=kbOpen=menuOpen=partyOpen=partyPick=false;
  trainOpen=movePickOpen=battleOpen=gymOpen=playerOpen=false;
  boxOpen=releaseConfirm=false;
  partyDetail=boxDetail=0;
}
static void check(const char *name){
  std::vector<uint16_t> panel;
  gfx->panelSnapshot = &panel;
  gfx->frameReady = false;
  render();
  gfx->panelSnapshot = nullptr;
  if (!gfx->frameReady) { printf("FAIL  %-12s never flushed -- the panel would freeze\n", name); bad++; }
  else if (panel != gfx->fb) { printf("FAIL  %s changed after flush\n", name); bad++; }
  else printf("PASS  %-12s flushes\n", name);
}

// The crash breadcrumb has to name the screen that is ACTUALLY drawn, or a
// crash report points at the wrong one -- which is worse than no report, since
// it sends the next person hunting in the wrong file. Checked here because
// this test already knows how to put each screen up.
static void crumbIs(const char *want){
  render();
  const char *got = SCREEN_NAME[uiCurrentScreen()];
  if (strcmp(got, want)) {
    printf("FAIL  crumb says '%s' while '%s' is on the panel\n", got, want); bad++;
  } else printf("PASS  crumb   %-12s named correctly\n", want);
}
int main(){
  setup();
  for (int i=0;i<4;i++) render();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  if (pet.isEgg()) pet.dbgHatchAs(6,false);
  pet.setLevel(61);
  while (pet.hasLearnOffer()) pet.declineLearn();

  clearAll(); check("main");
  extern uint8_t weatherPage;
  void onTap(int16_t,int16_t); void onSwipe(int); void onSwipeV(int);
  onSwipe(-1);
  if (hall::page != hall::Menu) ++bad;
  check("battle menu");
  const struct { hall::Page page; const char *name; } rooms[] = {
    {hall::Practice,"practice"}, {hall::Trainers,"trainers"}, {hall::Tower,"tower"},
    {hall::Cup,"cup"}, {hall::Streak,"streak"}, {hall::Encounter,"encounter"}
  };
  for (auto room : rooms) {
    hall::enter(room.page);
    check(room.name);
    if (hall::page != room.page) ++bad;
  }
  onTap(233,380);
  if (hall::page != hall::Closed) ++bad;
  check("back home");
  extern uint8_t placeScene;
  hall::until = millis() + 20000;
  placeScene = 1; check("park");
  placeScene = 8; check("adventure");
  placeScene = 10; check("beach");
  hall::until = 0;
  placeScene = 5; check("school");
  placeScene = 0;
  const int wxX = Arduino_Canvas::BAND ? 112 : 379;
  onTap(wxX,153);
  check("weather offline");
  if (weatherPage != 1) ++bad;
  WeatherNow sample;
  sample.kind = WX_RAIN;
  sample.tempC = 12;
  sample.days = WX_DAYS; sample.hours = WX_HOURS;
  weatherSet(sample,millis());
  for (int i=1; i<=4; ++i) {
    if (weatherPage != i) ++bad;
    check("weather page");
    onSwipe(-1);
  }
  onTap(233,22);
  if (weatherPage) ++bad;
  onTap(wxX,153); onSwipeV(1);
  if (weatherPage) ++bad;
  weatherClear();
  clearAll(); trainOpen=true;    check("train");
  clearAll(); movePickOpen=true; check("movepick");
  clearAll(); gymOpen=true;      check("gyms");
  clearAll(); playerOpen=true;   check("player");
  clearAll(); menuOpen=true;     check("menu");
  clearAll(); partyOpen=true;    check("party");
  for (uint8_t p=0;p<5;p++){ clearAll(); clockOpen=true; settingsPage=p;
    char n[16]; snprintf(n,sizeof(n),"settings%u",p); check(n); }
  for (uint8_t p=0;p<4;p++){ clearAll(); cardOpen=true; cardPage=p;
    char n[16]; snprintf(n,sizeof(n),"card%u",p); check(n); }
  clearAll(); startBattle(9,50); check("battle");
  // The detail sheets and the release confirm drawn over them. A creature has to
  // be IN the slot: an empty one falls through to the grid, which flushes for a
  // different reason and would pass without ever drawing a sheet.
  {
    PartyMon m; m.dex=25; m.level=30; m.ivAtk=m.ivDef=m.ivSpe=m.ivHp=20;
    snprintf(m.nick,sizeof(m.nick),"PIKA");
    party.slots[0]=m; party.box[0]=m; party.save(); party.boxSave();
  }
  clearAll(); partyOpen=true; partyDetail=1;                      check("partysheet");
  clearAll(); partyOpen=true; partyDetail=1; releaseConfirm=true;  check("partyconfirm");
  clearAll(); partyOpen=true; boxOpen=true; boxDetail=1;           check("boxsheet");
  clearAll(); partyOpen=true; boxOpen=true; boxDetail=1; releaseConfirm=true; check("boxconfirm");

  clearAll();                       crumbIs("main");
  clearAll(); trainOpen=true;       crumbIs("train");
  clearAll(); menuOpen=true;        crumbIs("menu");
  clearAll(); partyOpen=true;       crumbIs("party");
  clearAll(); gymOpen=true;         crumbIs("gym");
  clearAll(); playerOpen=true;      crumbIs("player");
  clearAll(); movePickOpen=true;    crumbIs("movepick");
  clearAll(); clockOpen=true;       crumbIs("clock");
  clearAll(); cardOpen=true;        crumbIs("card");
  clearAll(); startBattle(9,50);    crumbIs("battle");
  clearAll();

  printf("%s\n", bad ? "FAILURES" : "every screen flushes");
  return bad?1:0;
}

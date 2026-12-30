// Exercise the picker, raw gesture recognizer and actual handleTouch path.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "settings_pages.h"
#include "i18n.h"
#include "touch_assist.h"
#include "weather.h"
#include <chrono>
#include <thread>
#include <cstdio>

uint32_t g_seed=1234;
FakeSerial Serial;
FakeESP ESP;
FakeWire Wire;
volatile int g_touchX=0,g_touchY=0;
volatile bool g_touchDown=false;
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;}
String FakeSerial::readStringUntil(char){return String("");}

void setup(); void render(); void handleTouch(); void openClock();
extern Pet pet;
extern bool clockOpen, clockDateMode, foodOpen, sleepOpen, kbOpen, shopOpen;
extern bool battleOpen, btlWild, cardOpen;
extern bool bathOpen, trainOpen, mapOpen, sackOpen;
void startSack();
extern uint8_t fpMenuCat, placeScene, mapPage;
void startTrainerBattle(uint8_t, bool);
extern uint8_t btlMenu, cardPage;
extern uint8_t dimStage, settingsPage, nameLen;
extern int clockD, clockMo, clockY, clockH, clockM;
extern bool clockDateEdited, clockTimeEdited;
extern Arduino_Canvas *gfx;
extern char nameBuf[];
static int bad=0;
static void ck(bool ok,const char *msg) {
  printf("%s  %s\n",ok?"PASS":"FAIL",msg);
  if (!ok) bad++;
}

static void finger(int x,int y,bool down) {
  g_touchX=x; g_touchY=y; g_touchDown=down;
  emuFireInterrupt();
  std::this_thread::sleep_for(std::chrono::milliseconds(24));
  handleTouch();
}
static void press(int x,int y) { finger(x,y,true); finger(x,y,false); }
static tap::Profile loaded() {
  Preferences p;
  p.begin("touch", true);
  return tap::Profile::unpack(p.getUInt("profile",0));
}

int main() {
  tap::Trace t;
  t.begin({146,220}); t.add({168,197}); t.add({146,221});
  ck(t.filtered.x==146 && t.filtered.y==220,"a noisy sample is rejected by the median");
  t.begin({45,120}); t.add({154,135}); t.add({46,121});
  ck(!t.swipe(240) && t.peak>80,"a drag that returns cannot become a tap");
  t.begin({170,190}); t.add({252,259});
  ck(!t.swipe(200),"diagonal is ambiguous");
  t.add({315,193});
  ck(t.swipe(240)==1 && !t.swipe(900),"fast horizontal swipe vs slow drag");
  tap::Picker far({10,10}); far.rect(50,50,40,40);
  ck(!far.pick().valid(),"far outside never snaps");
  tap::Picker gap({110,90}); gap.rect(50,70,56,40); gap.rect(115,70,56,40);
  ck(!gap.pick().valid(),"equidistant padded rectangles are ignored");
  tap::Calibration c;
  ck(!c.record({30,30}) && c.count==0,"off-target calibration taps do not advance");
  for (int i=0; i<9; ++i) {
    auto p=c.target(); p.x+=i%2 ? 38 : -38; c.record(p);
  }
  ck(!c.solve(),"inconsistent samples require a retry");
  ck(!tap::Profile::unpack(0xffffffff).calibrated,"bad settings fall back to the safe default");

  setup();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  if (pet.isEgg()) pet.dbgHatchAs(6,false);
  while (pet.hasLearnOffer()) pet.declineLearn();
  pet.sleeping=false;
  dimStage=0;
  press(146,395);
  ck(sleepOpen && !foodOpen,"the closer overlapping home circle wins regardless of order");
  sleepOpen=foodOpen=false;
  openClock();
  press(332,300);
  clockD=10; clockMo=5; clockY=2028;
  render();
  auto pixel = [](int x, int y) {return gfx->getFramebuffer()[466*y+x];};
  auto resting = pixel(266,211);
  finger(242,220,true); render();
  auto held = pixel(266,211);
  ck(held!=resting && clockD==10 && !clockDateEdited,"press tints the control without editing");
  finger(242,220,false); render();
  ck(clockDateMode && clockD==11 && clockMo==5 && clockDateEdited,"near miss at the edge resolves to day plus");
  ck(pixel(266,211)!=held && pixel(266,211)!=resting,"a released tap has a distinct acknowledgement");
  emuSetMillis(millis()+250); render();
  ck(pixel(266,211)==resting,"release feedback clears");
  press(233,150);
  ck(clockD==11 && clockMo==5,"selecting a field alone does not edit it");
  press(173,230);
  ck(clockD==11 && clockMo==4,"minus changes only the selected month");
  finger(260,202,true); finger(260,170,true); finger(260,170,false);
  ck(clockD==11 && clockMo==4,"quick slide off plus cancels before the median catches up");
  finger(146,220,true); finger(254,220,true); finger(147,220,true); finger(147,220,false);
  ck(clockD==11 && clockMo==4 && settingsPage==SET_TIME,"out and back drag cannot commit a date edit");
  press(113,150);
  press(233,230);
  ck(clockD==11 && clockMo==4,"the center gap between large controls is inert");
  press(332,300);
  clockH=23; clockM=59;
  press(310,127);
  ck(!clockTimeEdited,"choosing minutes leaves clock synchronization intact");
  press(293,230);
  ck(clockTimeEdited && clockH==23 && clockM==0,"one step wraps minutes without changing the hour");
  press(155,127);
  finger(293,230,true); emuSetMillis(millis()+1800); finger(293,230,true);
  ck(clockH==23,"holding a step for a preview never auto-repeats");
  finger(293,230,false);
  ck(clockH==0 && clockM==0,"hour wraps from 23 to zero");
  settingsPage=SET_ALARM;
  pet.alarmOn=false; pet.alarmH=7; pet.alarmM=55;
  press(310,127);
  ck(!pet.alarmOn,"choosing alarm minutes does not arm the alarm");
  press(293,230);
  ck(pet.alarmOn && pet.alarmH==7 && pet.alarmM==0,"alarm keeps its five minute step");
  pet.alarmOn=false;
  openClock();
  const Lang previous = gLang;
  settingsPage = SET_LANG;
  const Lang expected[] = {LANG_EN, LANG_ZH, LANG_ES, LANG_KO, LANG_FR, LANG_DE, LANG_IT, LANG_PT, LANG_JA};
  static_assert(sizeof(expected) / sizeof(*expected) == LANG_COUNT);
  for (int i = 0; i < LANG_COUNT; ++i) {
    press(109 + 124*(i%3), 150 + 68*(i/3));
    loadLang();
    ck(gLang == expected[i], "language cell selects and saves the displayed language");
  }
  setLang(previous);
  settingsPage = SET_TIME;
  auto swipeRight = [] { finger(115,150,true); finger(290,150,true); finger(290,150,false); };
  swipeRight();
  ck(clockOpen && settingsPage==SET_ABOUT,"one right swipe from time opens About");
  bool snow=weatherNySnow();
  press(233,308);
  ck(weatherNySnow()!=snow,"About toggles snow from New York");
  press(233,308);
  ck(weatherNySnow()==snow,"a second tap restores the snow setting");
  finger(290,150,true); finger(115,150,true); finger(115,150,false);
  ck(clockOpen && settingsPage==SET_TIME,"left swipe from About returns to time");
  swipeRight();
  swipeRight();
  ck(settingsPage==SET_WIFI,"two right swipes from time open Wi-Fi");
  swipeRight();
  ck(settingsPage==SET_TOUCH,"three right swipes from time open touch settings");
  press(233,220); render();
  press(233,390);
  ck(clockOpen && !loaded().calibrated,"cancel leaves settings unchanged");
  press(233,220);
  tap::Calibration samples;
  for (int i=0; i<9; ++i) {
    auto p=samples.target();
    p.x+=i==2 ? -25 : 12;
    p.y-=7;
    press(p.x,p.y);
    samples.record(p);
  }
  render();
  ck(!loaded().calibrated,"a preview does not persist before Save");
  press(233,248);
  auto saved=loaded();
  ck(saved.enabled && saved.calibrated && saved.offset.x==12 && saved.offset.y==-7,
     "saved median removes an outlier and preserves both signs");
  openClock(); press(332,300); clockD=10; clockMo=5;
  press(346,223);
  ck(clockD==11 && clockMo==5,"bias is subtracted before picking a target");
  clockOpen=false;
  kbOpen=true; nameLen=2; nameBuf[0]='A'; nameBuf[1]='B'; nameBuf[2]=0;
  press(296,360);
  ck(nameLen==1 && nameBuf[0]=='A',"keyboard delete uses only its original uncorrected hit area");
  finger(94,378,true); render();
  ck(nameLen==1,"key preview has no side effects");
  finger(94,378,false);
  ck(nameLen==2 && nameBuf[1]=='Y',"inset last row and the enlarged key preview agree");
  finger(74,176,true); finger(138,176,true); finger(138,176,true); finger(138,176,false);
  ck(nameLen==3 && nameBuf[2]=='B',"sliding one key across submits the highlighted neighbor once");
  press(368,380);
  ck(!kbOpen,"the inset OK key submits only on a direct tap");
  kbOpen=false;
  // A move row would snap x=109 to 233, the first pixel of the BALLS cell.
  // Battle input must use FIGHT even if the moves card is still open.
  cardOpen=battleOpen=btlWild=true;
  cardPage=2; btlMenu=0;
  press(109,308);
  ck(btlMenu==1,"a moves card under a battle cannot redirect FIGHT to BALLS");
  cardOpen=battleOpen=btlWild=false;
  cardPage=btlMenu=0;
  openClock(); settingsPage=SET_TOUCH;
  press(233,145);
  ck(!loaded().enabled && loaded().calibrated,"disabling assistance retains the profile");
  openClock(); press(331,300); clockD=10; clockMo=5;
  press(242,220);
  ck(clockD==10 && clockMo==5,"disabled assistance restores the original gap");
  settingsPage=SET_TOUCH;
  press(233,145); press(233,285);
  ck(loaded().enabled && !loaded().calibrated,"reset removes the calibration and preserves assist");
  // Exercise real menu transitions and inspect the framebuffer before release.
  clockOpen=false;
  pet.dbgHatchAs(6,false);
  pet.sleeping=false;
  while (pet.hasLearnOffer()) pet.declineLearn();
  constexpr uint16_t cyan=0x171b, green=0x6f0d;
  auto hold = [](int x,int y) { finger(x,y,true); render(); };
  auto lift = [](int x,int y) { finger(x,y,false); render(); };
  bathOpen=true; pet.soapCount=0;
  hold(310,160);
  ck(bathOpen && pixel(249,141)==cyan,"shower is highlighted before use");
  hold(370,160); lift(370,160);
  ck(bathOpen && pixel(249,141)!=cyan && pixel(249,141)!=green,"cancelled drag clears the preview");
  hold(310,235);
  ck(pixel(249,219)!=cyan,"bubble bath stays disabled without soap");
  lift(310,235);
  bathOpen=false;
  trainOpen=true;
  hold(150,165);
  ck(trainOpen && pixel(86,160)==cyan,"game category previews before opening");
  lift(150,165);
  ck(!trainOpen && fpMenuCat==1 && pixel(87,145)!=cyan && pixel(87,145)!=green,
     "category acknowledgement cannot light the first game");
  hold(150,155);
  ck(fpMenuCat==1 && pixel(87,145)==cyan,"individual game previews on contact");
  hold(210,155); lift(210,155);
  fpMenuCat=0;
  startSack();
  hold(233,22);
  ck(sackOpen && pixel(224,22)==cyan,"instant game keeps its exit visible until release");
  hold(233,100); lift(233,100);
  ck(sackOpen,"sliding off the exit keeps playing");
  press(233,22);
  ck(!sackOpen,"release on exit leaves the game");
  mapOpen=true; mapPage=0;
  hold(154,210);
  ck(mapOpen && pixel(86,210)==cyan,"map highlights the selected destination");
  lift(154,210);
  ck(!mapOpen && placeScene==3,"release enters the center");
  hold(290,402);
  ck(placeScene==3 && pixel(254,391)==cyan,"center back button previews before leaving");
  lift(290,402);
  ck(!placeScene,"center closes on release");

  pet.setLevel(41);
  pet.relearnFromLevel();
  startTrainerBattle(3,false);
  // Measure the background area, since translated labels vary in width.
  auto highlightedCell = [&](int left, int top) {
    int painted=0;
    for (int y=top+4; y<top+40; ++y)
      for (int x=left+4; x<left+156; ++x)
        if (pixel(x,y)==cyan) ++painted;
    return painted>2000;
  };
  hold(150,295);
  ck(btlMenu==0 && highlightedCell(69,274),"battle fight button previews without opening moves");
  lift(150,295);
  hold(150,295);
  ck(btlMenu==1 && highlightedCell(69,274),"battle move previews without attacking");
  hold(210,295); lift(210,295);
  hold(233,401);
  ck(btlMenu==1 && pixel(151,398)==cyan,"battle back button highlights");
  lift(233,401);
  hold(232,323);
  ck(btlMenu==0 && highlightedCell(69,326) && !highlightedCell(237,326),"battle gap highlights only the matching switch cell");
  lift(232,323);
  hold(150,295);
  ck(btlMenu==2 && !highlightedCell(69,274),"active member cannot be selected for switching");
  lift(150,295);
  battleOpen=false; btlMenu=0;
  pet.relearnFromLevel(); pet.lastLearnLevel=0; pet.learnQCount=0;
  pet.checkLearnGates();
  auto offer=pet.learnOffer();
  hold(230,226);
  ck(offer && pet.learnOffer()==offer && pixel(77,238)==cyan,"learn preview preserves the pending move");
  lift(230,226);
  ck(offer && pet.moves[2]==offer,"release replaces the selected move");
  hold(233,352);
  ck(pet.hasLearnOffer() && pixel(80,346)==cyan,"decline learning previews before release");
  lift(233,352);
  return bad ? 1 : 0;
}

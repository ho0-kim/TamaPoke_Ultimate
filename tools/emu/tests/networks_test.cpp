#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "settings_pages.h"
#include "net_manager.h"
#include "i18n.h"
#include "net_text.h"
#include "cjk.h"
#include <cassert>
#include <cstdio>
#include <string>
uint32_t g_seed=7;
FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0;
volatile bool g_touchDown=false;
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;}
String FakeSerial::readStringUntil(char){return String("");}
void setup(); void render(); void openClock();
void onTap(int16_t,int16_t); void onSwipe(int); void onSwipeV(int);
extern Arduino_Canvas *gfx;
extern uint8_t settingsPage;
extern bool clockOpen;
using namespace networks;

static void storageTests() {
  Preferences p;
  p.begin("wifi",false);
  p.putString("ssid","Prior");
  p.putString("pass","prior-test-only");
  p.putBool("wx",true);
  p.putShort("tz",540);
  Manager m;
  Preferences::writeBudget()=0;
  m.begin();
  assert(m.damaged && p.isKey("pass") && !p.isKey("/wifi0.bin") && m.book.count==1);
  Preferences::writeBudget()=1;
  m.begin();
  assert(!m.damaged && p.isKey("pass") && p.isKey("/wifi0.bin"));
  Preferences::writeBudget()=-1;
  m.begin();
  assert(m.book.count==1 && m.book.find("Prior")==0 && !p.isKey("pass"));
  assert(!strcmp(m.book.items[0].key,"prior-test-only"));
  assert(!strstr(m.reply("list"),"prior-test-only"));
  assert(m.command("put 1 1 1 41 3132333435363738",true)==Invalid);
  assert(m.command("try 1 1 1 41 3132333435363738",true)==Working);
  assert(m.command("del 1 0",false)==Busy);
  assert(m.finish(Auth)==Auth && m.book.count==1);
  assert(m.command("try 1 1 1 41 3132333435363738",true)==Working);
  assert(m.finish(Success)==Saved && m.book.count==2);
  assert(!strstr(m.reply("list"),"3132333435363738"));
  assert(m.command("put 2 1 1 41 keep",false)==Saved && !strcmp(m.book.items[1].key,"12345678"));
  assert(m.command("put 3 1 1 4100 keep",false)==Invalid);
  assert(m.command("put 3 1 1 42 keep",false)==Invalid);
  assert(m.command("move 3 1 0",false)==Saved && m.book.find("Prior")==1);
  assert(m.command("del 3 0",false)==Stale);
  Preferences::writeBudget()=0;
  assert(m.command("del 4 0",false)==Storage && m.book.count==2);
  Preferences::writeBudget()=-1;
  Manager fresh;
  fresh.begin();
  assert(fresh.book.count==2 && fresh.book.find("A")==0);
  assert(m.command("del 4 0",false)==Saved && m.book.count==1);
  assert(p.getBool("wx",false) && p.getShort("tz",0)==540);
  for(int i=1;i<capacity;i++) {
    Profile entry{};
    snprintf(entry.name,sizeof(entry.name),"sample-%02d",i);
    assert(m.edit(i,entry,false)==Saved);
  }
  Profile extra{"Overflow","",Auto};
  assert(m.edit(capacity,extra,false)==Full);
  assert(m.edit(5,extra,false)==Saved);
  fresh.begin();
  assert(fresh.book.count==10 && fresh.book.find("Overflow")==5);
  assert(m.edit(0,extra,false)==Invalid);
  const char *valid=p.isKey("/wifi0.bin")?"/wifi0.bin":"/wifi1.bin";
  const char *broken=p.isKey("/wifi0.bin")?"/wifi1.bin":"/wifi0.bin";
  p.putBytes(broken,"torn",4);
  fresh.begin();
  assert(!fresh.damaged && fresh.book.count==10 && !p.isKey(broken));
  p.putBytes(valid,"bad",3);
  fresh.begin();
  assert(fresh.damaged && fresh.save(m.book)==Storage);
  p.clear();
  Book preview;
  assert(preview.put(0,Profile{"TestNet","",Auto})==Saved);
  p.putBytes("profiles",&preview,offsetof(Book,items)+sizeof(Profile));
  fresh.begin();
  assert(!fresh.damaged && fresh.book.find("TestNet")==0 && !p.isKey("profiles"));
  p.clear();
  puts("PASS migration, power cuts, atomic edits, stale revisions, no credentials, ten profiles");
}
static void scheduleTests() {
  assert(period(100,false,false,0)==30*minute && period(60,false,false,0)==30*minute);
  assert(period(59,false,false,0)==60*minute && period(30,false,false,0)==60*minute);
  assert(period(29,false,false,0)==120*minute && period(15,false,false,0)==120*minute);
  assert(!period(14,false,false,0) && period(5,true,false,0)==30*minute);
  assert(!period(100,true,true,0) && !period(100,true,false,4));
  int attempts=0;
  for(uint32_t t=0;t<1440*minute;t+=retryDelay(++attempts)) {}
  assert(attempts==11 && retryDelay(6)==180*minute);
  assert(!needGps(1200,true,20,false) && needGps(1200,true,500,false));
  assert(needGps(100,true,20,true) && needGps(21600,true,0,false));
  Book b;
  Profile home{"Home","",Auto}, cell{"Metered","",Auto|Metered};
  b.put(0,cell); b.put(1,home);
  History h[capacity]{};
  Cache cached{"Home",1,{}};
  assert(fastIndex(b,cached,h,4)==1);
  assert(score(home,1,h[1],-70,0)>score(cell,0,h[0],-40,0));
  assert(score(home,1,h[1],-86,0)==-10000);
  h[1].fail(Auth,0xfffffff0);
  assert(h[1].blocked(100) && !h[1].blocked(65000));
  h[1].fail(Auth,65000);
  assert(h[1].blocked(999999) && fastIndex(b,cached,h,999999)<0);
  puts("PASS battery thresholds, retry schedule, GPS reuse, candidate order, auth cooldown and wraparound");
}
static void screen(const char *tag) {
  gfx->frameReady=false;
  render();
  assert(gfx->frameReady);
  if (!getenv("NET_SHOTS")) return;
  std::string path=std::string(getenv("NET_SHOTS"))+"/"+tag+".ppm";
  FILE *f=fopen(path.c_str(),"wb");
  assert(f);
  int inset=Arduino_Canvas::BAND?28:0;
  fprintf(f,"P6\n%d %d\n255\n",gfx->_w-2*inset,gfx->_hd+2*Arduino_Canvas::BAND);
  for(int y=-Arduino_Canvas::BAND;y<gfx->_hd+Arduino_Canvas::BAND;y++)
    for(int x=inset;x<gfx->_w-inset;x++){
      auto c=gfx->buffer()[y*gfx->_w+x];
      fputc((c>>11)*255/31,f);fputc(((c>>5)&63)*255/63,f);fputc((c&31)*255/31,f);
    }
  fclose(f);
}
static void menus() {
  setup();
  extern Pet pet;
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  if (pet.isEgg()) pet.dbgHatchAs(6,false);
  while (pet.hasLearnOffer()) pet.declineLearn();
  openClock();
  onSwipe(1);onSwipe(1);
  assert(settingsPage==SET_WIFI);
  for(int l=0;l<LANG_COUNT;l++) {
    setLang((Lang)l);
    for (int i=0;i<networkUi::NumberOfLabels;i++) {
      auto s=networkUi::label(i);
      assert(s && *s);
      CjkState st;
      for (const unsigned char *c=(const unsigned char*)s;*c;c++)
        if (cjkFeed(st,*c)==2) assert(cjkGlyph(st.cp));
    }
    char tag[16];snprintf(tag,sizeof(tag),"root-%d",l);screen(tag);
  }
  setLang(LANG_KO);
  auto tap=[](int row){onTap(233,110+54*row);};
  tap(1);tap(4);screen("name");
  onTap(92,132);onTap(300,387);screen("password");
  for(int i=0;i<8;i++)onTap(92,132);
  onTap(300,387);
  assert(net.job==Trial && !strcmp(net.pending.items[0].name,"a") && !strcmp(net.pending.items[0].key,"aaaaaaaa"));
  net.finish(Success);
  screen("saved");onTap(230,389);tap(1);screen("list");tap(0);screen("entry");
  tap(1);assert(!(net.book.items[0].flags&Auto));
  tap(3);tap(3);assert(net.book.items[0].flags&Metered);
  onTap(233,382);tap(4);onTap(233,382);
  assert(net.book.count==1);
  tap(4);tap(2);assert(!net.book.count);
  onTap(233,382);
  tap(2);assert(net.job==Scan);
  net.found=1;
  strcpy(net.nearby[0].name,"Test cafe");
  net.nearby[0].open=true;
  net.finish(Success);
  screen("scan-ready");screen("scan");tap(0);screen("public");
  tap(3);assert(net.job==Trial && !net.pending.items[0].key[0]);net.finish(Offline);
  onTap(233,380);tap(3);screen("options");tap(2);assert(net.book.rate==1);
  tap(0);assert(net.book.off);tap(0);assert(!net.book.off);
  tap(1);screen("consent");onTap(155,380);tap(4);screen("status");
  onSwipeV(1);assert(!clockOpen);
  puts("PASS eight translations, screen flush, keyboard, flags, scan, cancel, delete, rate and power");
}
int main(){storageTests();scheduleTests();menus();}

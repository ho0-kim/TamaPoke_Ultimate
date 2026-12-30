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
#include "link.h"

struct Board {
  Pet p;
  Link link;
  NvsStore store;
  void open(int dex) {
    nvs().clear();
    p.begin();
    p.dbgHatchAs(dex,false);
    p.setLevel(38);
    p.gainExperience(31);
    p.fullness = p.joy = p.energy = p.hygiene = 90;
    p.coins = 75;
    if (dex==95) { p.prepareEvolution(208); p.prepareEvolution(208); }
    p.saveNow();
    store = nvs();
  }
  bool advance() {
    nvs() = store;
    bool ok = link.trade.advance(p);
    store = nvs();
    return ok;
  }
  void start(Board &peer, uint32_t id) {
    link.begin(false,"");
    link.ctx = &peer.link;
    link.send = [](void *ctx, const uint8_t *buf, uint8_t n) {
      Link *other = static_cast<Link *>(ctx);
      other->onPacket(buf,n);
      other->onPacket(buf,n);
    };
    link.startTrade(p,id);
  }
};

int main() {
  Board a,b;
  a.open(95); b.open(64);
  const uint8_t coat=a.p.evoEquipped;
  a.p.evoBag.add(coat);
  a.p.rename("LOCAL");
  a.start(b,123); b.start(a,456);
  auto pass = [&](unsigned tick) {
    a.link.tick(tick);
    b.link.tick(tick);
    return a.advance() && b.advance();
  };
  for (unsigned t=0; t<3000; t+=700) pass(t);
  ck(a.link.trade.paired() && b.link.trade.paired(),"radio protocol exchanges both immutable offers");
  ck(!b.link.trade.peer.offer.mon.nick[0] && a.p.nick[0], "the offer omits the local nickname");
  auto badPacket=b.link.trade.local;
  badPacket.version++;
  ck(!a.link.trade.receive(badPacket), "version mismatch is refused");
  badPacket=b.link.trade.local;
  badPacket.phase=TradePhase::Applied;
  ck(!a.link.trade.receive(badPacket), "a premature completion cannot skip confirmation");
  badPacket=b.link.trade.local;
  badPacket.offer.mon.dex=0;
  ck(!a.link.trade.receive(badPacket),"invalid species refused");
  badPacket=b.link.trade.local;
  badPacket.reply=789;
  ck(!a.link.trade.receive(badPacket),"stale session refused");
  badPacket=b.link.trade.local;
  badPacket.offer.mon.level=39;
  ck(!a.link.trade.receive(badPacket),"an offer cannot change during confirmation");
  ck(a.link.trade.confirm(a.p),"first owner confirms");
  pass(3500);
  ck(a.p.speciesId==95 && b.p.speciesId==64,"one-sided approval never transfers");
  b.p.evoBag.counts[coat-1] = UINT16_MAX;
  ck(!b.link.trade.confirm(b.p), "a full stack blocks confirmation without consuming either copy");
  b.p.evoBag.counts[coat-1] = 1;
  ck(b.link.trade.confirm(b.p),"second owner confirms");
  for (unsigned t=4200;t<=9800;t+=700) pass(t);
  ck(a.link.trade.complete() && b.link.trade.complete(),"both acknowledge despite duplicate frames");
  ck(a.p.speciesId==64 && b.p.speciesId==95 && a.p.levelProgress()==31 && b.p.levelProgress()==31,
     "real partner exchange preserves partial EXP");
  ck(a.p.evoBag.count(coat)==1 && b.p.evoBag.count(coat)==2 && b.p.evoEquipped==coat, "held item changes hands once");
  ck(a.p.evolveTo(65) && b.p.evolveTo(208) && b.p.evoBag.count(coat)==1,"peer trade substitutes for cord but respects held item");
  nvs()=b.store;
  Pet loaded; loaded.begin();
  ck(loaded.speciesId==95 && loaded.evoBag.count(coat)==2 && loaded.canEvolveNow() && !PartnerTrade::recover(loaded), "trade reloads without replay");
  struct OldReceipt { TradeOffer from, to; uint16_t committed; };
  struct NewReceipt { OldReceipt offers; EvolutionBag after; };
  Preferences prefs;
  prefs.begin("tamapoke",false);
  NewReceipt replay{{b.link.trade.local.offer, a.link.trade.local.offer, 1},loaded.evoBag};
  prefs.putBytes("swapDue",&replay,sizeof(replay));
  Pet resumed;
  resumed.begin();
  ck(resumed.evoBag.count(coat)==2 && resumed.evoEquipped==coat && !nvs().count("swapDue"),
     "power loss after writing counts cannot credit the same item twice");
  uint64_t flags=0;
  prefs.putBytes("evbag",&flags,sizeof(flags));
  prefs.putBytes("swapDue",&replay.offers,sizeof(replay.offers));
  Pet old;
  old.begin();
  ck(old.evoBag.count(coat)==1 && old.evoEquipped==coat && !nvs().count("swapDue"),
     "an older committed trade receipt restores the held item once");
  Board c,d;
  c.open(588); d.open(616);
  Board e,f;
  e.open(588); f.open(64);
  e.start(f,11); f.start(e,22);
  for (unsigned t=0; t<9800; t+=700) {
    e.link.tick(t);
    if (t!=3500 && t!=4200) f.link.tick(t);
    if (t==2100) { e.link.trade.confirm(e.p); f.link.trade.confirm(f.p); }
    e.advance();
    f.advance();
  }
  ck(e.link.trade.complete() && f.link.trade.complete(), "the exchange resumes after missed transmissions");
  ck(f.p.speciesId==588 && !f.p.canEvolveNow(), "a different partner does not qualify for a paired evolution");
  c.start(d,55); d.start(c,88);
  for(unsigned t=0;t<2100;t+=700){ c.link.tick(t); d.link.tick(t); }
  c.link.trade.confirm(c.p); d.link.trade.confirm(d.p);
  for(unsigned t=2100;t<4900;t+=700) {
    c.link.tick(t); d.link.tick(t);
    if (c.link.trade.local.phase==TradePhase::Mutual && c.link.trade.peer.phase==TradePhase::Mutual) break;
    c.advance(); d.advance();
  }
  Preferences::writeBudget()=0;
  ck(!c.advance() && c.p.speciesId==588,"failed journal keeps the offered partner");
  Preferences::writeBudget()=-1;
  ck(c.advance() && c.link.trade.local.phase==TradePhase::Prepared,"bilateral consent saved before replacement");
  nvs()=c.store;
  Pet pending; pending.begin();
  ck(pending.speciesId==588 && !nvs().count("swapDue"), "reboot before peer storage confirmation keeps the original");
  ck(d.advance() && d.link.trade.local.phase==TradePhase::Prepared, "other board records its reservation");
  ck(c.link.trade.receive(d.link.trade.local), "peer confirms its stored offer");
  Preferences::writeBudget()=6;
  ck(!c.advance(), "power loss during replacement interrupts the save");
  ck(nvs().count("swapDue"),"an interrupted commit keeps its recovery receipt");
  Preferences::writeBudget()=-1;
  Pet reboot; reboot.begin();
  ck(reboot.speciesId==616 && reboot.evolveTo(617),"saved exchange recovers after interruption with the matching counterpart");
  return bad ? 1 : 0;
}

// Exercise the same sprite decoder as the device, including IDs above 255.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "party.h"
#include "sdmon.h"
#include "restored_ids.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>
#include <unistd.h>
uint32_t g_seed=7; FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0,g_touchY=0; volatile bool g_touchDown=false;
uint32_t millis(){return 0;}
void FakeESP::restart(){exit(0);}
int FakeSerial::available(){return 0;} String FakeSerial::readStringUntil(char){return String("");}
// sfxPlay comes from host_impl.cpp here -- this test links the host, not the sketch
void emuSetSpriteDir(const char *);
static int bad=0;
static void ck(bool ok,const char*w){printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++;}

static void damagedFiles() {
  char dir[] = "./sprite-test-XXXXXX";
  if (!mkdtemp(dir)) { ck(false, "create private sprite fixtures"); return; }
  emuSetSpriteDir(dir);
  using Bytes = std::vector<uint8_t>;
  const std::string sprite = std::string(dir) + "/p001.bin";
  const std::string index = std::string(dir) + "/thumbs.bin";
  auto write = [](const std::string &path, const Bytes &b) {
    std::ofstream f(path, std::ios::binary);
    f.write(reinterpret_cast<const char *>(b.data()), b.size());
    if (!f) std::abort();
  };
  const Bytes valid = {'T','P','K','2', 1, 1,0, 0,0, PMD_IDLE,1,2,1, 0,0, 0,255};
  PmdMon m;
  write(sprite, valid);
  ck(m.load(1) && m.has(PMD_IDLE) && m.acts[0].ms[0] == 100 && m.acts[0].base == 1,
     "zero duration falls back, transparent bottom row does not move the feet");
  auto rejects = [&](const Bytes &broken, const char *why) {
    write(sprite, broken);
    ck(!m.load(1) && !m.loaded && !m.blob && !m.acts[0].data, why);
    m.unload();
  };
  Bytes b = valid; b[4] = 2;
  rejects(b, "a declared action cannot be missing");
  b.insert(b.end(), valid.begin()+9, valid.end());
  rejects(b, "an action ID cannot occur twice");
  b = valid; b[9] = PMD_SLEEP;
  rejects(b, "every sprite needs an idle pose");
  b = valid; b.back() = 1;
  rejects(b, "nontransparent pixels index the palette");
  b = valid; b.pop_back();
  rejects(b, "a truncated frame is rejected");
  b = valid; b[12] = 25;
  rejects(b, "frame count fits the timing array");
  write(sprite, valid);
  ck(m.load(1, true), "missing shiny still falls back to normal");
  m.unload();

  const std::string shiny = std::string(dir) + "/ps001.bin";
  write(shiny, Bytes{});
  ck(!m.load(1, true) && !m.loaded, "a present but empty shiny is damaged, not missing");
  std::remove(shiny.c_str());

  const Bytes thumbsFile = {'T','P','T','H', 1,0, 10,0,0,0, 1,1,1, 0,0,0};
  SdThumbs th;
  write(index, thumbsFile);
  ck(th.load() && th.get(1), "a complete thumbnail loads");
  b = thumbsFile; b.resize(6);
  write(index, b);
  ck(!th.load() && !th.loaded && !th.get(1) && !th.data, "an incomplete table clears stale state");
  b = thumbsFile; b[6] = 6;
  ck(!thumbAt(b.data(), b.size(), 1, 1), "thumbnail cannot point into its own table");
  b = thumbsFile; b.back() = 1;
  write(index, b);
  ck(!th.load() || !th.get(1), "thumbnail palette overflow is rejected");
  write(index, Bytes{'T','P','T','H'});
  ck(!th.load() && !th.loaded, "a header needs a count");
  th.unload();
  std::remove(sprite.c_str());
  std::remove(index.c_str());
  rmdir(dir);
  emuSetSpriteDir(SPRITE_DIR);
}

int main(){
  damagedFiles();
  emuSetSpriteDir(SPRITE_DIR);

  // the exact creature that was reported, and the exact one it turned into
  {
    PmdMon a, b;
    bool okA = a.load(258, false);      // MARSHTOMP
    bool okB = b.load(2, false);        // IVYSAUR
    ck(okA, "a Hoenn sprite loads at all");
    ck(okA && a.dex == 258, "and it is MARSHTOMP, not whatever 258 truncates to");
    if (okA && okB) {
      bool same = a.palCount == b.palCount &&
                  !memcmp(a.pal, b.pal, a.palCount * sizeof(uint16_t));
      ck(!same, "MARSHTOMP's pixels are not IVYSAUR's");
    }
    a.unload(); b.unload();
  }

  // EVERY species: asked for by number, comes back as itself
  {
    int identical = 0, symbols = 0;
    int loaded = 0, wrong = 0, missing = 0, noIdle = 0;
    for (int16_t d = 1; d <= DEX_COUNT; d++) {
      PmdMon m;
      if (!m.load(d, false)) { missing++; continue; }
      loaded++;
      if (!m.has(PMD_IDLE)) ++noIdle;
      uint16_t normal[256];
      const unsigned colors = m.palCount;
      memcpy(normal, m.pal, colors * sizeof(*normal));
      if (m.numberedIcon()) ++symbols;
      if (!m.load(d, true) || !m.has(PMD_IDLE) || m.dex != d) ++noIdle;
      if (colors == m.palCount && !memcmp(normal, m.pal, colors * sizeof(*normal))) ++identical;
      if (m.dex != d) { wrong++; if (wrong < 4) printf("      asked %d, got %d\n", d, m.dex); }
      m.unload();
    }
    printf("      %d sprites loaded, %d missing from the pack\n", loaded, missing);
    ck(loaded == DEX_COUNT && missing == 0, "all national IDs load from the bundled packs");
    ck(noIdle == 0, "all normal and shiny requests resolve to an idle animation");
    ck(thumbs.load() && thumbs.count == DEX_COUNT, "thumbnail index covers all species");
    ck(identical == 0, "each shiny has its own palette");
    int iconCount = 0;
    for (int d = 1; d <= DEX_COUNT; ++d)
      if (numberedThumb(thumbs.get(d))) ++iconCount;
    ck(iconCount == 0 && symbols == 0, "no numbered emblems remain in sprites or gallery");
    int complete = 0;
    for (int16_t d : RESTORED_IDS) {
      PmdMon regular, shiny;
      bool ok = regular.load(d) && shiny.load(d, true) && regular.palCount == shiny.palCount &&
                memcmp(regular.pal, shiny.pal, regular.palCount * sizeof(uint16_t));
      for (int a = 0; ok && a < PMD_NACTS; ++a) {
        const auto &r = regular.acts[a], &s = shiny.acts[a];
        int size = r.w * r.h;
        ok = r.frames >= 2 && r.frames == s.frames && r.w == s.w && r.h == s.h &&
             !memcmp(r.data, s.data, size * r.frames) &&
             memcmp(r.data, r.data + size, size * (r.frames - 1));
      }
      if (ok) ++complete;
      regular.unload(); shiny.unload();
    }
    ck(complete == 42, "42 restored pairs play every action with distinct motion and matching geometry");
    int gaps = 0;
    for (int16_t d = 1; d <= DEX_COUNT; d++) if (!thumbs.get(d)) ++gaps;
    ck(!gaps, "every species has a thumbnail");
    ck(wrong == 0, "every species that loads is the species that was asked for");
  }

  // Compare actual palettes to detect truncation inside the file path.
  {
    int checked = 0, collided = 0;
    for (int16_t d = 256; d <= DEX_COUNT; d++) {
      PmdMon hi, lo;
      if (!hi.load(d, false)) continue;
      const int16_t truncated = static_cast<uint8_t>(d);
      if (!truncated || !lo.load(truncated, false)) { hi.unload(); continue; }
      checked++;
      if (hi.palCount == lo.palCount &&
          !memcmp(hi.pal, lo.pal, hi.palCount * sizeof(uint16_t))) {
        if (collided < 3) printf("      dex %d draws the same pixels as %d\n", d, truncated);
        collided++;
      }
      hi.unload(); lo.unload();
    }
    printf("      compared %d species past 255 against their wrap-around twin\n", checked);
    ck(checked == DEX_COUNT - 255 - DEX_COUNT / 256, "every nonzero 8-bit alias was checked");
    ck(collided == 0, "no high ID draws the species it would truncate to");
  }

  // and nonsense is refused rather than opening some other creature's file
  {
    PmdMon m;
    ck(!m.load(0, false), "dex 0 loads nothing");
    ck(!m.load(-1, false), "nor a negative dex");
    ck(!m.load(9999, false), "nor one past the table");
  }

  printf("%s\n", bad?"FAILURES":"all good");
  return bad?1:0;
}

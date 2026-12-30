// Checks the positional STRINGS table: a language row with too few entries is
// zero-padded by the compiler with no diagnostic, which silently shifts every
// string after the gap. Check the bitmap subset for every non-ASCII glyph,
// including French accents and the gender signs in species names.
#include "Arduino.h"
#include "Preferences.h"
// linked against the same core as every other suite, so it needs the same
// hardware stubs even though it only exercises the string table
uint32_t g_seed = 1;
FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
bool wasPressed = false;
uint32_t millis() { return 0; }
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
void sfxPlay(uint8_t) {}
#include "i18n.h"
#include "battle_hall.h"
#include "cjk.h"
#include "field_guide.h"
#include "moves.h"
#include "evolution.h"
#include "trainers.h"
#include <cstdio>
#include <cstring>
#include <string>

// STRINGS is file-static, so go through the same accessor the firmware uses.
static const char *LANG[] = { "ES", "EN", "FR", "DE", "IT", "PT", "ZH", "KO", "JA" };

int main() {
  int bad = 0;
  for (int l = 0; l < LANG_COUNT; l++)
    for (int s = 0; s < STR_COUNT; s++) {
      setLang((Lang)l);
      const char *v = T((StrId)s);
      if (!v) { printf("NULL  %s index %d\n", LANG[l], s); bad++; continue; }
      CjkState st;
      for (const unsigned char *p = (const unsigned char *)v; *p; p++) {
        if (*p < 0x80) { st.need = 0; continue; }
        if (cjkFeed(st, *p) == 2 && !cjkGlyph(st.cp)) {
          printf("NO GLYPH  %s index %d U+%04X: \"%s\"  (run tools/gen_cjk.py)\n", LANG[l], s, (unsigned)st.cp, v);
          bad++; break;
        }
      }
    }
  // The guide keeps going past Alola where the playable selector offers "All".
  const char *unova[] = {"Teselia", "Unova", "Unys", "Einall", "Unima", "Unova", "合众地区", "하나지방", "イッシュ地方"};
  const char *all[] = {"Todas", "All", "Toutes", "Alle", "Tutte", "Todas", "全部", "전체", "すべて"};
  const char *korean[] = {"관동지방", "성도지방", "호연지방", "신오지방", "하나지방",
                          "칼로스지방", "알로라지방", "가라르지방", "팔데아지방"};
  constexpr int regions = sizeof(korean) / sizeof(korean[0]);
  static_assert(regions == 9 && sizeof(unova)/sizeof(*unova) == LANG_COUNT);
  for (int l = 0; l < LANG_COUNT; ++l) {
    setLang((Lang)l);
    auto checkText = [&](const char *value) {
      CjkState st;
      if (!value || !*value || !strcmp(value, "???")) {
        printf("Missing battle label in %s\n", LANG[l]);
        ++bad;
        return;
      }
      for (const unsigned char *p = (const unsigned char *)value; *p; ++p)
        if (cjkFeed(st, *p) == 2 && !cjkGlyph(st.cp)) {
          printf("Missing glyph %s U+%04x: %s\n", LANG[l], (unsigned)st.cp, value);
          ++bad;
        }
      if (st.need) ++bad;
    };
    for (int i = 0; i < hall::Count; ++i) checkText(hall::text((hall::Label)i));
    for (int r = 0; r < regions; ++r)
      for (int i = 0; i < TRAINER_COUNT; ++i)
        for (bool place : {false,true}) checkText(gymLabel(r, i, place));
    if (l == LANG_JA && (strcmp(gymLabel(0, 0), "タケシ") || strcmp(gymLabel(8, 7), "グルーシャ"))) ++bad;
    if (l == LANG_KO && (strcmp(gymLabel(0,0),"웅") || strcmp(gymLabel(0,0,true),"회색시티") || strcmp(gymLabel(7, 5), "마쿠와") || strcmp(gymLabel(8, 7), "그루샤"))) ++bad;
    if (strcmp(playableRegionName(REGION_ALL), all[l]) ||
        strcmp(guideRegionName(4), unova[l]) ||
        !strcmp(guideRegionName(REGION_ALL), all[l]) ||
        strcmp(guideRegionName(regions), "???") || strcmp(playableRegionName(REGION_ALL + 1), "???")) {
      printf("Wrong region column or range for %s\n", LANG[l]);
      bad++;
    }
    for (int r = 0; r <= regions; ++r) {
      const char *name = r == regions ? playableRegionName(REGION_ALL) : guideRegionName(r);
      CjkState st;
      bool ok = name && *name && strcmp(name, "???");
      if (ok && r < REGION_ALL) ok = !strcmp(name, playableRegionName(r));
      if (ok && l == LANG_KO && r < regions) ok = !strcmp(name, korean[r]);
      for (const unsigned char *p = (const unsigned char *)name; ok && *p; ++p)
        if (cjkFeed(st, *p) == 2 && !cjkGlyph(st.cp)) ok = false;
      if (!ok || st.need) {
        printf("Bad region label %s #%d\n", LANG[l], r);
        bad++;
      }
    }
  }
  printf("%d localized region labels checked\n", LANG_COUNT * (regions + 1));
  const char *bolt[] = {"Rayo", "Thunderbolt", "Tonnerre", "Donnerblitz",
                        "Fulmine", "Relâmpago", "十万伏特", "10만볼트", "１０まんボルト"};
  const char *fire[] = {"Fuego", "Fire", "Feu", "Feuer", "Fuoco", "Fogo", "火", "불꽃", "ほのお"};
  for (int l = 0; l < LANG_COUNT; ++l) {
    setLang((Lang)l);
    if (strcmp(moveName(MV_THUNDERBOLT), bolt[l]) || strcmp(typeName(T_FIRE), fire[l]) ||
        strcmp(moveName(MV_NONE), "-") || strcmp(moveName(-1), "???") ||
        strcmp(moveName(MOVE_COUNT), "???") || strcmp(typeName(T_NONE), "?")) {
      printf("Wrong move or type column or range for %s\n", LANG[l]);
      bad++;
    }
    auto checkLabel = [&](const char *s, int maxWidth) {
      CjkState st;
      bool ok = s && *s && *s != '?' && cjkCols(s) * 6 <= maxWidth;
      for (const unsigned char *p = (const unsigned char *)s; ok && *p; ++p)
        if (cjkFeed(st, *p) == 2 && !cjkGlyph(st.cp)) ok = false;
      if (!ok || st.need) {
        printf("Bad battle label %s %s\n", LANG[l], s ? s : "(null)");
        bad++;
      }
    };
    for (int m = 1; m < MOVE_COUNT; ++m) checkLabel(moveName(m), 140);
    for (int t = 0; t < TYPE_COUNT; ++t) checkLabel(typeName(t), 110);
  }
  printf("%d move names and %d type names checked\n", LANG_COUNT * (MOVE_COUNT - 1), LANG_COUNT * TYPE_COUNT);
  // Species names also require accents, punctuation and gender signs outside ZH/KO.
  const char *first[] = {"Bulbasaur", "Bulbasaur", "Bulbizarre", "Bisasam",
                         "Bulbasaur", "Bulbasaur", "妙蛙种子", "이상해씨", "フシギダネ"};
  const char *paradox[] = {"Colmilargo", "Great Tusk", "Fort-Ivoire", "Riesenzahn",
                           "Grandizanne", "Great Tusk", "雄伟牙", "위대한엄니", "イダイナキバ"};
  for (int l = 0; l < LANG_COUNT; l++) {
    setLang((Lang)l);
    for (const auto &item : EVO_ITEMS) {
      CjkState st;
      bool ok = item[l] && *item[l];
      if (ok) for (const unsigned char *p = (const unsigned char *)item[l]; *p; p++)
        if (cjkFeed(st, *p) == 2 && !cjkGlyph(st.cp)) ok = false;
      if (!ok || st.need) { printf("Invalid item in %s: %s\n", LANG[l], item[l]); bad++; }
    }
    if (strcmp(speciesName(1), first[l]) || strcmp(speciesName(984), paradox[l]) ||
        strcmp(speciesName(0), "???") || strcmp(speciesName(guideCount + 1), "???")) {
      printf("Wrong species name column or range for %s\n", LANG[l]);
      bad++;
    }
    for (int id = 1; id <= guideCount; id++) {
      const char *name = speciesName(id);
      CjkState st;
      bool ok = *name && strcmp(name, "???") && strlen(name) <= 18;
      for (const unsigned char *p = (const unsigned char *)name; *p; p++)
        if (cjkFeed(st, *p) == 2 && !cjkGlyph(st.cp)) ok = false;
      if (!ok || st.need) {
        printf("Bad species label %s #%d %s\n", LANG[l], id, name);
        bad++;
      }
    }
  }
  printf("%d localized labels checked\n", LANG_COUNT * guideCount);
  // a translation must take the same printf arguments as the English original,
  // or snprintf reads the wrong type off the stack
  auto spec = [](const char *v) {
    std::string r;
    for (; *v; v++)
      if (*v == '%') {
        v++;
        while (*v && !strchr("sudclx%", *v)) v++;
        if (!*v) break;
        if (*v != '%') r += *v;
      }
    return r;
  };
  for (int s = 0; s < STR_COUNT; s++) {
    setLang(LANG_EN);
    std::string want = spec(T((StrId)s));
    for (int l = 0; l < LANG_COUNT; l++) {
      setLang((Lang)l);
      if (spec(T((StrId)s)) != want) {
        printf("FORMAT  %s index %d: \"%s\" takes different arguments than EN\n", LANG[l], s, T((StrId)s));
        bad++;
      }
    }
  }
  printf("%s: %d languages x %d strings\n", bad ? "FAIL" : "PASS", LANG_COUNT, STR_COUNT);
  return bad ? 1 : 0;
}

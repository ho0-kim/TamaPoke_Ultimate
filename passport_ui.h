#pragma once
#include "field_guide.h"

// Drawn as a subpage of the step panel. The excavation uses the same modal
// input path, including when a swipe starts near the edge of the grid.
static bool bookOpen = false;
static bool digOpen = false;
static bool heavyTool = false;
static Mina excavation;
static uint8_t foundCoins = 0;
static uint8_t foundShards = 0;

static const char *bookTitle() {
  static const char *const titles[LANG_COUNT] = {
    "Pasaporte", "Passport", "Passeport", "Reisepass",
    "Passaporto", "Passaporte", "旅行记录", "여행 기록", "旅の記録"
  };
  return titles[gLang];
}

static void bookButton(int x, int y, int w, const char *text, bool enabled) {
  const uint16_t fill = enabled ? C565(0x19, 0x62, 0x76) : UI_TRACK_TEXT;
  pressPaint.rect(x, y, w, 38, 12, fill, enabled);
  uiTextFit(UIF_SMALL, x + w / 2, uiMidY(UIF_SMALL, y, 38), text, UI_WHITE, 1, w - 12);
}

static uint16_t guideId = 0;

static void renderGuide() {
  drawPanelBase();
  const GuideEntry entry = guideEntry(guideId);
  uint8_t region = 0;
  while (region + 1 < Passport::regions && guideId >= guideFirst(region + 1)) region++;
  char title[52];
  snprintf(title, sizeof(title), "%s  #%04u", guideRegionName(region), guideId);
  uiTextFit(UIF_SMALL, CX, 107, title, UI_TRACK_TEXT, 1, 260);
  uiTextFit(UIF_MID, CX, 140, speciesName(guideId), UI_INK, 1, 310);
  if (entry.second == T_NONE) drawTypeChipBig(196, 151, entry.first);
  else {
    drawTypeChipBig(121, 151, entry.first);
    drawTypeChipBig(248, 151, entry.second);
  }
  static const char *const labels[] = { "HP", "ATK", "DEF", "SpA", "SpD", "SPE" };
  for (int i = 0; i < 6; i++) {
    int y = 189 + i * 17;
    uiText(UIF_TINY, 99, y, labels[i], UI_INK, 0);
    drawPmBar(151, y - 9, 164, 8, entry.stats[i], 255, typeColor(entry.first));
    char value[6];
    snprintf(value, sizeof(value), "%u", entry.stats[i]);
    uiText(UIF_TINY, 366, y, value, UI_INK, 2);
  }
  static const char *const buttons[] = { "-10", "-1", "+1", "+10" };
  for (int i = 0; i < 4; i++) bookButton(93 + i * 71, 285, 67, buttons[i], true);
  bookButton(108, 336, 120, T(S_CLOSE), true);
  bookButton(238, 336, 120, T(S_CHOOSE_REGION), true);
  gfx->flush();
}

static void guideTap(int x, int y) {
  if (y >= 336 && y < 374) {
    if (x >= 108 && x < 228) guideId = 0;
    if (x >= 238 && x < 358) {
      uint8_t next = 1;
      while (next < Passport::regions && guideId >= guideFirst(next)) next++;
      guideId = guideFirst(next % Passport::regions);
    }
  } else if (y >= 285 && y < 323 && x >= 93 && x < 377) {
    static const int jumps[] = { -10, -1, 1, 10 };
    guideId = 1 + (guideId - 1 + guideCount + jumps[(x - 93) / 71]) % guideCount;
  }
}

static void renderBook() {
  if (guideId) { renderGuide(); return; }
  drawPanelBase();
  const Passport &book = pet.passport;
  char line[64];
  snprintf(line, sizeof(line), "%s  %u", bookTitle(), (unsigned)book.stops);
  uiTextFit(UIF_MID, CX, 116, line, UI_INK, 1, 270);

  // Nine stops on the map. The current region's three dots are its stamps.
  const uint8_t region = book.region();
  for (uint8_t i = 0; i < Passport::regions; i++) {
    int x = CX + (i - 4) * 34;
    int y = 153 - (i & 1) * 12;
    if (i) gfx->drawLine(x - 34, 153 - ((i - 1) & 1) * 12, x, y, UI_TRACK_TEXT);
  }
  for (uint8_t i = 0; i < Passport::regions; i++) {
    int x = CX + (i - 4) * 34;
    int y = 153 - (i & 1) * 12;
    uint16_t color = i < region ? UI_BAR_OK : UI_TRACK_TEXT;
    gfx->fillCircle(x, y, i == region ? 13 : 8, i == region ? UI_BAR_WARN : color);
    if (i == region) gfx->drawCircle(x, y, 13, UI_INK);
  }
  snprintf(line, sizeof(line), "%s   %u/3", guideRegionName(region), (unsigned)book.leg() + 1);
  uiTextFit(UIF_SMALL, CX, 192, line, UI_INK, 1, 290);
  drawPmBar(96, 203, 274, 12, book.progress, book.goal(), UI_BAR_OK);
  snprintf(line, sizeof(line), "%s   %u / %u", T(S_STEPS_TITLE), book.progress, book.goal());
  uiTextFit(UIF_SMALL, CX, 239, line, UI_INK, 1, 284);
  snprintf(line, sizeof(line), "%s +250   /   %s +500", T(S_TOURNAMENT), T(S_PLACE_TRIP));
  uiTextFit(UIF_TINY, CX, 262, line, UI_TRACK_TEXT, 1, 300);
  const bool claimable = book.ready() && book.digs < Passport::maxDigs;
  bookButton(87, 277, 142, T(S_CLAIM), claimable);
  snprintf(line, sizeof(line), "%s  %u/9", T(S_PLACE_MINE), book.digs);
  bookButton(237, 277, 142, line, book.digs > 0);
  bookButton(101, 331, 128, T(S_CLOSE), true);
  bookButton(237, 331, 128, "DEX 1025", true);
  drawFpToast();
  gfx->flush();
}

static constexpr int digCell = 30;
static constexpr int digLeft = CX - MINA_W * digCell / 2;
static constexpr int digTop = 104;

static uint16_t digColor(int x, int y) {
  static const uint16_t earth[] = { 0x2165, 0xa3e7, 0xbc68, 0xd54a, 0xe60d, 0xeeb1, 0xff36 };
  if (excavation.terra[y][x]) return earth[excavation.terra[y][x]];
  for (uint8_t i = 0; i < excavation.nObj; i++) {
    const MinaObj &item = excavation.obj[i];
    if (!excavation.ocupa(item, x, y)) continue;
    if (item.ferro) return 0x8410;
    return MINA_TBL[item.q].id == 0 ? 0x77ff : 0xff20;
  }
  return earth[0];
}

static void renderDig() {
  drawPanelBase();
  char status[48];
  int left = MINA_AGUENTA - excavation.golpes;
  snprintf(status, sizeof(status), "%d / %d     +%u %s     +%u *", left > 0 ? left : 0,
           MINA_AGUENTA, foundCoins, T(S_COINS), foundShards);
  uiTextFit(UIF_TINY, CX, 97, status, UI_INK, 1, 268);
  for (int y = 0; y < MINA_H; y++) {
    for (int x = 0; x < MINA_W; x++) {
      gfx->fillRoundRect(digLeft + x * digCell, digTop + y * digCell,
                         digCell - 2, digCell - 2, 4, digColor(x, y));
    }
  }
  if (!excavation.acabou()) bookButton(106, 347, 120, heavyTool ? "3x3  -2" : "+  -1", true);
  bookButton(240, 347, 120, T(excavation.acabou() ? S_DONE : S_CLOSE), true);
  gfx->flush();
}

static void digTap(int x, int y) {
  if (y >= 347 && y < 385) {
    if (x >= 240 && x < 360) digOpen = false;
    if (x >= 106 && x < 226) heavyTool = !heavyTool;
    return;
  }
  if (excavation.acabou() || x < digLeft || y < digTop ||
      x >= digLeft + MINA_W * digCell || y >= digTop + MINA_H * digCell) return;
  uint16_t revealed = 0;
  excavation.bate((x - digLeft) / digCell, (y - digTop) / digCell, heavyTool, &revealed);
  for (uint8_t i = 0; i < excavation.nObj; i++) {
    if (!(revealed & (1u << i))) continue;
    bool shard = MINA_TBL[excavation.obj[i].q].id == 0;
    if (shard) foundShards++;
    else foundCoins += 5;
    pet.awardFind(shard);
  }
  sfxPlay(revealed ? SFX_MEDAL : SFX_PICK);
}

static void bookTap(int x, int y) {
  if (guideId) { guideTap(x, y); return; }
  if (y >= 331 && y < 369) {
    if (x >= 101 && x < 229) bookOpen = false;
    if (x >= 237 && x < 365) guideId = guideFirst(pet.passport.region());
    return;
  }
  if (y < 277 || y >= 315) return;
  if (x >= 87 && x < 229) {
    sfxPlay(pet.claimStamp() ? SFX_MEDAL : SFX_DENY);
  } else if (x >= 237 && x < 379 && !parentBlocksPlay()) {
    if (!pet.spendDig()) { sfxPlay(SFX_DENY); return; }
    excavation.nova((uint32_t)random(0x7fffffff), 1);
    heavyTool = false;
    foundCoins = foundShards = 0;
    digOpen = true;
    sfxPlay(SFX_TAP);
  }
}

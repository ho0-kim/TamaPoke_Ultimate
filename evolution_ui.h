#pragma once
#include "evolution_lines.h"

static_assert(sizeof(EVO_ITEMS[0])/sizeof(EVO_ITEMS[0][0]) == LANG_COUNT, "Translate every item");

static constexpr GrowthButton guidePrev = {86, 60, 53, 51}, guideNext = {327, 60, 53, 51};
static constexpr GrowthButton guideCancel = {94, 355, 133, 51}, guideConfirm = {239, 355, 133, 51};
static constexpr GrowthButton ruleAction = {93, 269, 280, 53};
static constexpr GrowthButton ruleSingle = {120, 332, 226, 49};
static constexpr GrowthButton ruleBack = {106, 332, 119, 49}, ruleLater = {241, 332, 119, 49};
static constexpr uint8_t formsPerPage = 4;
static int16_t guideTarget;
static bool guideCanConfirm;

static constexpr uint16_t guideBlue = 0x1B72, guideSelection = 0xD75F;
static constexpr uint16_t guideMet = 0x2389, guideMissing = 0xC9E5;

static GrowthButton guideRow(int row, int count) {
  const int step = count == 2 ? 84 : count == 3 ? 74 : 59;
  return {52, 234 - min(count, int(formsPerPage)) * step / 2 + row * step, 362, step - 5};
}

struct GuideOptions {
  int16_t ids[EEVEE_EVO_COUNT];
  uint8_t count;

  GuideOptions() : count(pet.evolutionTargets(ids)) {
    // Keep friendship branches together across page breaks.
    for (int i = 1; i < count; i++) {
      int j = i;
      const int16_t id = ids[i];
      while (j && pet.pathTo(ids[j-1])->bond > pet.pathTo(id)->bond) {
        ids[j] = ids[j-1];
        --j;
      }
      ids[j] = id;
    }
  }
  const EvolutionRule &at(int i) const { return *pet.pathTo(ids[i]); }
  bool ready(int i) const { return pet.canEvolveNow() && pet.evolutionReady(at(i)); }
  bool selected() const { return branchIndex < count && ids[branchIndex] == guideTarget; }
  void select(int index, bool detail) const {
    branchIndex = index;
    guideTarget = ids[index];
    guideCanConfirm = ready(index);
    openChoice(detail ? CH_RULE : CH_BRANCH);
  }
  void firstChoice(int first, int end) const {
    for (int i = first; i < end && i < count; ++i) {
      if (ready(i)) { select(i, count == 1); return; }
    }
    select(first, count == 1);
  }
};

static void openEvolutionGuide() {
  GuideOptions list;
  if (!list.count) return;
  cardOpen = false;
  list.firstChoice(0, list.count);
}

static bool moveGuidePage(int step) {
  GuideOptions list;
  if (!list.selected() || list.count <= formsPerPage) return false;
  const int pages = (list.count + formsPerPage - 1) / formsPerPage;
  int first = ((branchIndex / formsPerPage + pages + step) % pages) * formsPerPage;
  list.firstChoice(first, first + formsPerPage);
  return true;
}

static void evolveSelected(int16_t target) {
  const int16_t old = pet.speciesId;
  if (pet.evolveTo(target)) { evoPmd.load(old, pet.shiny); audioCry(pet.speciesId); }
}

static void guideTap(uint8_t kind, int x, int y) {
  GuideOptions list;
  if (!list.selected() || pet.frozen || pet.atWork() || pet.evolving()) return;
  const auto &r = list.at(branchIndex);
  const bool ready = list.ready(branchIndex);
  if (kind == CH_BRANCH) {
    if (guideCancel.hit(x,y)) {
      if (pet.evolutionOffered()) pet.deferEvolution(false);
      else { cardOpen = true; cardPage = 3; }
      return;
    }
    if (list.count > formsPerPage && (guidePrev.hit(x,y) || guideNext.hit(x,y))) {
      moveGuidePage(guidePrev.hit(x,y) ? -1 : 1);
      return;
    }
    const int first = branchIndex / formsPerPage * formsPerPage;
    for (int i = 0; i < formsPerPage && first + i < list.count; ++i) {
      if (guideRow(i, list.count-first).hit(x,y)) {
        list.select(first+i, first+i == branchIndex);
        return;
      }
    }
    if (guideConfirm.hit(x,y)) {
      if (ready && guideCanConfirm && r.task != EvoTask::Coins) evolveSelected(r.target);
      else list.select(branchIndex, true);
      return;
    }
    list.select(branchIndex, false);
    return;
  }
  const bool later = ready && pet.evolutionOffered();
  if ((later ? ruleBack : ruleSingle).hit(x,y)) {
    if (list.count > 1) list.select(branchIndex, false);
    else { cardOpen = true; cardPage = 3; }
    return;
  }
  if (later && ruleLater.hit(x,y)) { pet.deferEvolution(false); return; }
  if (!pet.sleeping && ruleAction.hit(x,y) && ready == guideCanConfirm) {
    if (ready) { evolveSelected(r.target); return; }
    if (r.task == EvoTask::Trade && pet.evoEquipped == r.item && !pet.taskReady(r)) {
      startTripFromMap();
      return;
    }
    if (r.item) pet.prepareEvolution(r.target);
  }
  list.select(branchIndex, true);
}

static void ruleMark(int x, int y, bool ok) {
  gfx->fillCircle(x, y, 9, ok ? guideMet : guideMissing);
  for (int k = -1; k <= 1; k++) {
    if (ok) {
      gfx->drawLine(x-5,y+k,x-2,y+3+k,UI_WHITE);
      gfx->drawLine(x-2,y+3+k,x+5,y-4+k,UI_WHITE);
    } else {
      gfx->drawLine(x-4,y-4+k,x+4,y+4+k,UI_WHITE);
      gfx->drawLine(x-4,y+4+k,x+4,y-4+k,UI_WHITE);
    }
  }
}

static void drawEvolutionGuide() {
  GuideOptions list;
  if (!list.selected()) return;
  gfx->fillScreen(UI_BG_DAY);
  char text[80];
  const unsigned pages = (list.count + formsPerPage - 1) / formsPerPage;
  const unsigned page = branchIndex / formsPerPage;
  uiTextFit(UIF_MID, CX, 46, speciesName(pet.speciesId), UI_INK, 1, 245);
  if (pages > 1) {
    guidePrev.draw("<", UI_WHITE, UI_INK);
    guideNext.draw(">", UI_WHITE, UI_INK);
    snprintf(text, sizeof(text), "%u / %u", page+1, pages);
    uiText(UIF_SMALL, CX, 434, text, UI_INK, 1);
  }
  uiTextFit(UIF_SMALL, CX, 77, T(S_EV_LIST), UI_INK, 1, pages > 1 ? 184 : 288);
  bool shared = !pet.sleeping && pet.evolutionWindowOpen();
  if (pet.sleeping) snprintf(text, sizeof(text), "%s", T(S_ST_RESTING));
  else if (pet.daily()) snprintf(text, sizeof(text), "%s", T(S_MODE_EVERY));
  else {
    const unsigned floor = pet.evolutionLevel(1);
    if (pet.level() < floor) {
      shared = false;
      snprintf(text, sizeof(text), "Lv.%u/%u   %s %u/40", pet.level(), floor, T(S_EV_NEEDS), pet.lowestStat());
    } else snprintf(text, sizeof(text), "Lv.%u  %s %u/40", pet.level(), T(S_EV_NEEDS), pet.lowestStat());
    if (uiTextWidth(UIF_TINY, text) > 156)
      snprintf(text, sizeof(text), "Lv.%u/%u   %u/40", pet.level(), floor, pet.lowestStat());
  }
  const int w = min(156, uiTextWidth(UIF_TINY, text));
  ruleMark(CX - (w+24)/2 + 9, 99, shared);
  uiTextFit(UIF_TINY, CX+12, 104, text, UI_INK, 1, 156);
  for (int row = 0; row < formsPerPage; row++) {
    const int index = page * formsPerPage + row;
    if (index >= list.count) break;
    const auto &r = list.at(index);
    const auto b = guideRow(row, list.count - page*formsPerPage);
    const bool selected = index == branchIndex;
    const int cy = b.y + b.h / 2;
    const uint16_t border = selected ? guideBlue : UI_TRACK_TEXT;
    pressPaint.rect(b.x, b.y, b.w, b.h, 13, selected ? guideSelection : UI_WHITE);
    gfx->drawRoundRect(b.x, b.y, b.w, b.h, 13, border);
    if (selected) gfx->drawRoundRect(b.x+1, b.y+1, b.w-2, b.h-2, 12, border);
    const auto *icon = thumbs.get(r.target);
    if (icon) drawThumb(icon, 36, cy-40, 1, !pet.isRegistered(r.target));
    const RuleLines lines(pet, r, true);
    int nameSpace = 121;
    for (int j = 0; j < lines.count; ++j)
      nameSpace = min(nameSpace, RuleLines::pairWidth - uiTextWidth(UIF_TINY, lines.entries[j].label));
    const int nameWidth = uiTextFit(UIF_SMALL, 97, cy+6, speciesName(r.target), UI_INK, 0, nameSpace);
    if (!lines.count) {
      uiTextFit(UIF_SMALL, 374, cy+6, T(S_MODE_EVERY), UI_INK, 2, RuleLines::pairWidth - nameWidth);
      ruleMark(391, cy, list.ready(index));
    }
    int y = cy - (lines.count > 1 ? 12 : 0);
    for (int j = 0; j < lines.count; ++j, y += 24) {
      uiTextFit(UIF_SMALL, 374, y+6, lines.entries[j].label, UI_INK, 2, RuleLines::pairWidth - nameWidth);
      ruleMark(391, y, lines.entries[j].met);
    }
  }
  guideCanConfirm = list.ready(branchIndex) && list.at(branchIndex).task != EvoTask::Coins;
  guideCancel.draw(T(pet.evolutionOffered() ? S_LATER : S_EV_BACK), UI_WHITE, UI_INK);
  guideConfirm.draw(T(guideCanConfirm ? S_EV_DO : S_EV_DETAIL), guideCanConfirm ? UI_BAR_OK : guideSelection, UI_INK);
}

static void drawRule() {
  GuideOptions list;
  if (!list.selected()) return;
  const auto &r = list.at(branchIndex);
  gfx->fillScreen(UI_BG_DAY);
  uiTextFit(UIF_SMALL, CX, 48, speciesName(pet.speciesId), UI_INK, 1, 228);
  uiTextFit(UIF_MID, CX, 87, speciesName(r.target), guideBlue, 1, 258);
  gfx->fillRoundRect(63, 100, 340, 160, 16, UI_WHITE);
  char text[100];
  const RuleLines lines(pet, r, false);
  const int stride = lines.count > 4 ? 30 : 36;
  int row = 186 - (lines.count - 1) * stride / 2;
  for (int j = 0; j < lines.count; ++j, row += stride) {
    ruleMark(86, row-6, lines.entries[j].met);
    uiTextFit(UIF_SMALL, 105, row, lines.entries[j].label, UI_INK, 0, RuleLines::detailWidth);
  }
  const bool ready = list.ready(branchIndex);
  guideCanConfirm = ready;
  if (pet.sleeping) uiTextFit(UIF_SMALL, CX, 296, T(S_ST_RESTING), UI_INK, 1, 278);
  else if (ready) {
    if (r.task == EvoTask::Coins) snprintf(text, sizeof(text), "%s  -%u", T(S_EV_DO), r.amount);
    ruleAction.draw(r.task == EvoTask::Coins ? text : T(S_EV_DO), UI_BAR_OK, UI_INK);
  } else if (r.task == EvoTask::Trade && pet.evoEquipped == r.item && !pet.taskReady(r)) {
    ruleAction.draw(T(S_EV_NPC), UI_BAR_WARN, UI_INK);
  } else if (r.item && (!r.gender || r.gender == pet.evolutionGender())) {
    if (!pet.hasEvoItem(r.item)) {
      snprintf(text, sizeof(text), "%s  %u  (%s %lu)", T(S_EV_BUY), Pet::EVO_ITEM_PRICE, T(S_COINS), (unsigned long)pet.coins);
      ruleAction.draw(text, pet.coins >= Pet::EVO_ITEM_PRICE ? UI_BAR_WARN : UI_BG_DAY, UI_INK);
    } else ruleAction.draw(T(pet.evoEquipped == r.item ? S_EV_TAKE : S_EV_GIVE), UI_BG_DAY, UI_INK);
  } else uiTextFit(UIF_TINY, CX, 296, T(S_EV_PENDING), UI_INK, 1, 278);
  if (ready && pet.evolutionOffered()) {
    ruleBack.draw(T(S_EV_BACK), UI_WHITE, UI_INK);
    ruleLater.draw(T(S_LATER), UI_WHITE, UI_INK);
  } else ruleSingle.draw(T(S_EV_BACK), UI_WHITE, UI_INK);
}

#pragma once

namespace evoBagUI {
static constexpr const char *title[] = {
  "Objetos evolutivos", "Evolution items", "Objets d'évolution", "Entwicklungsitems",
  "Strumenti evolutivi", "Itens de evolução", "进化道具", "진화 도구", "進化の道具"
};
static constexpr const char *use[][LANG_COUNT] = {
  {"Se gasta al evolucionar", "Evolution uses one", "Consommé à l'évolution", "Verbrauch bei Entwicklung",
   "Si consuma evolvendo", "Gasta um ao evoluir", "进化时消耗一个", "장착 후 진화하면 1개 소모", "持たせて進化すると1個消費"},
  {"Equipar e intercambiar", "Hold during a trade", "Tenir lors de l'échange", "Beim Tausch tragen",
   "Da tenere nello scambio", "Segure durante a troca", "携带后交换", "장착한 채로 교환", "持たせて交換"},
  {"Dar y cambiar con PNJ", "Give for an NPC trade", "Donner puis échanger (PNJ)", "Für NPC-Tausch geben",
   "Dai e scambia con PNG", "Equipe e troque com NPC", "携带后与NPC交换", "장착 후 NPC와 교환", "持たせてNPCと交換"},
  {"Agitar 5 veces", "Shake 5 times", "Secouer 5 fois", "5-mal schütteln",
   "Scuoti 5 volte", "Agite 5 vezes", "摇动5次", "기기를 5번 흔들기", "本体を5回振る"},
  {"No compatible", "Can't equip", "Incompatible", "Nicht möglich",
   "Non adatto", "Não pode usar", "无法装备", "장착 불가", "持たせられない"}
};
static_assert(sizeof(title)/sizeof(*title) == LANG_COUNT, "Translate the evolution bag");

constexpr int perList = 4, perDetail = 3;
static constexpr GrowthButton prev{96,334,56,48}, next{314,334,56,48};
static constexpr GrowthButton back{162,334,142,48}, action{90,279,286,48};
static constexpr GrowthButton row(int i) { return {76,125+51*i,314,47}; }
static uint8_t selected, detailPage;
struct Pair { uint16_t base, rule; };
constexpr unsigned mostUses() {
  unsigned counts[EVO_ITEM_COUNT+1] = {}, largest = 0;
  for (auto &r : EVOLUTION_RULES)
    if (r.item && ++counts[r.item] > largest) largest = counts[r.item];
  return largest;
}
static Pair pairs[mostUses()];
static unsigned pairCount;

static void selectItem(uint8_t item) {
  selected = item;
  pairCount = detailPage = 0;
  for (int base=1; item && base<=DEX_COUNT; ++base) {
    for (uint16_t i=EVO_OFFSETS[base]; i<EVO_OFFSETS[base+1]; ++i)
      if (EVOLUTION_RULES[i].item == item) pairs[pairCount++] = {uint16_t(base),i};
  }
}

static uint8_t owned(int index) {
  for (uint8_t id=1; id<=EVO_ITEM_COUNT; ++id)
    if (pet.hasEvoItem(id) && index-- == 0) return id;
  return 0;
}

static int pages() {
  if (selected) return (pairCount + perDetail - 1) / perDetail;
  int n = 0;
  for (uint8_t id=1; id<=EVO_ITEM_COUNT; ++id) n += pet.hasEvoItem(id);
  return n ? (n+perList-1)/perList : 1;
}

static void turn(int step) {
  uint8_t &page = selected ? detailPage : bagPage;
  const int n = pages();
  page = (page + n + step) % n;
}

static bool canEquip() {
  if (!pet.canSwap() || pet.frozen || !pet.hasEvoItem(selected)) return false;
  if (pet.evoEquipped == selected) return true;
  for (unsigned i=0; i<pairCount; ++i)
    if (pairs[i].base == pet.speciesId && pet.canGiveEvoItem(EVOLUTION_RULES[pairs[i].rule])) return true;
  return false;
}

static void detail() {
  const auto &first = EVOLUTION_RULES[pairs[0].rule];
  int hint = first.task == EvoTask::Trade ? (first.held ? 1 : 2) : first.task == EvoTask::Spin ? 3 : 0;
  char label[112];
  snprintf(label,sizeof(label),"%s  x%u",EVO_ITEMS[selected-1][gLang],pet.evoBag.count(selected));
  uiTextFit(UIF_SMALL,CX,103,label,UI_INK,1,295);
  uiTextFit(UIF_SMALL,CX,132,use[hint][gLang],guideBlue,1,305);
  for (int i=0; i<perDetail; ++i) {
    unsigned k = detailPage*perDetail+i;
    if (k >= pairCount) break;
    const auto &p = pairs[k];
    const auto &r = EVOLUTION_RULES[p.rule];
    int y = 149+i*42;
    const bool active = p.base == pet.speciesId && pet.canGiveEvoItem(r);
    gfx->fillRoundRect(75,y,316,39,9,active ? guideSelection : UI_BG_DAY);
    const char *extra = r.gender ? T(r.gender == 1 ? S_EV_GIRL : S_EV_BOY) :
                        r.time == EvoTime::Any ? "" : T(r.time == EvoTime::Day ? S_EV_DAY : S_EV_NIGHT);
    snprintf(label,sizeof(label),"%s%s%s",speciesName(p.base),*extra ? " " : "",extra);
    uiTextFit(UIF_SMALL,152,uiMidY(UIF_SMALL,y,39),label,UI_INK,1,143);
    uiText(UIF_SMALL,CX,uiMidY(UIF_SMALL,y,39),">",UI_INK,1);
    uiTextFit(UIF_SMALL,314,uiMidY(UIF_SMALL,y,39),speciesName(r.target),UI_INK,1,143);
  }
  const bool enabled = canEquip();
  const char *verb = enabled ? T(pet.evoEquipped == selected ? S_EV_TAKE : S_EV_GIVE) : use[4][gLang];
  snprintf(label,sizeof(label),"%s  %s",speciesName(pet.speciesId),verb);
  pressPaint.rect(action.x,action.y,action.w,action.h,14,enabled ? guideBlue : UI_TRACK_TEXT,enabled);
  uiTextFit(UIF_SMALL,CX,uiMidY(UIF_SMALL,action.y,action.h),label,UI_WHITE,1,action.w-16);
}

static void list() {
  uiTextFit(UIF_SMALL,CX,104,title[gLang],UI_INK,1,308);
  if (!owned(0)) uiTextFit(UIF_SMALL,CX,228,T(S_BAG_EMPTY),UI_INK,1,286);
  for (int i=0; i<perList; ++i) {
    uint8_t id = owned(bagPage*perList+i);
    if (!id) break;
    auto b = row(i);
    bool held = id == pet.evoEquipped;
    pressPaint.rect(b.x,b.y,b.w,b.h,12,held ? guideSelection : UI_BG_DAY);
    int mid = uiMidY(UIF_SMALL,b.y,b.h);
    if (held) {
      gfx->drawLine(82,mid,88,mid+6,UI_INK);
      gfx->drawLine(88,mid+6,98,mid-7,UI_INK);
    }
    uiTextFit(UIF_SMALL,held ? 104 : 88,mid,EVO_ITEMS[id-1][gLang],UI_INK,0,held ? 192 : 208);
    char qty[10];
    snprintf(qty,sizeof(qty),"x%u",pet.evoBag.count(id));
    uiTextFit(UIF_SMALL,379,mid,qty,guideBlue,2,78);
  }
}

static void draw() {
  drawPanelBase();
  if (selected && !pet.hasEvoItem(selected)) selectItem(0);
  const int n = pages();
  if (!selected && bagPage >= n) bagPage = 0;
  if (selected) detail(); else list();
  if (n > 1) {
    prev.draw("<",UI_BG_DAY,UI_INK);
    next.draw(">",UI_BG_DAY,UI_INK);
    char line[64];
    snprintf(line,sizeof(line),"%s  %d/%d",T(S_EV_BACK),(selected ? detailPage : bagPage)+1,n);
    back.draw(line,UI_WHITE,UI_INK);
  } else back.draw(T(S_EV_BACK),UI_WHITE,UI_INK);
  gfx->flush();
}

static void tap(int x, int y) {
  if (back.hit(x,y) || !inPanel(x,y)) {
    if (selected) selectItem(0);
    else bagCat = -1;
  } else if (pages()>1 && (prev.hit(x,y) || next.hit(x,y))) {
    turn(prev.hit(x,y) ? -1 : 1);
  } else if (selected) {
    if (!action.hit(x,y) || !canEquip() || !pet.equipEvoItem(selected)) return;
  } else {
    for (int i=0; i<perList; ++i)
      if (row(i).hit(x,y)) {
        selectItem(owned(bagPage*perList+i));
        break;
      }
  }
  sfxPlay(SFX_TAP);
}
}

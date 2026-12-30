#pragma once
// Included after the sketch so touch routing shares each screen's geometry.
// Only explicitly listed controls can acquire a nearby touch.
enum AssistPage : uint8_t {
  AS_NONE, AS_HOME, AS_MENU, AS_TIME, AS_DATE, AS_LANGUAGE, AS_KEYS, AS_PARTY,
  AS_MOVES, AS_PICK, AS_VOLUME, AS_BRIGHT, AS_STARTER, AS_WEATHER, AS_ALARM, AS_TOUCH, AS_NET_KEYS
};

static uint8_t assistPage() {
  // onTap routes a battle before any card still open underneath it.
  // Never snap a battle or squad selection to another screen's buttons.
  if (journey::page || battleOpen || pickOpen || lanOpen || gymOpen) return AS_NONE;
  if (alarmRinging || gStandbyOn || confirmUntil || choiceUntil || releaseConfirm ||
      tripCallAsk || hatAdjust || feedMenuUntil || pet.ceremony || shopOpen || bagOpen)
    return AS_NONE;
  switch (uiCurrentScreen()) {
    case SCR_MAIN:
      return pet.isEgg() || pet.tripTale || bathUntil || sweepUntil ? AS_NONE : AS_HOME;
    case SCR_MENU: return weatherPage ? AS_WEATHER : menuOpen ? AS_MENU : AS_NONE;
    case SCR_CLOCK:
      if (settingsPage == SET_TIME) return clockDateMode ? AS_DATE : AS_TIME;
      if (settingsPage == SET_ALARM) return AS_ALARM;
      if (settingsPage==SET_WIFI && (networkUi::page==networkUi::NameInput || networkUi::page==networkUi::KeyInput)) return AS_NET_KEYS;
      if (settingsPage == SET_TOUCH && calStage == TC_IDLE) return AS_TOUCH;
      if (settingsPage == SET_LANG) return AS_LANGUAGE;
      if (settingsPage == SET_VOLUME) return AS_VOLUME;
      if (settingsPage == SET_BRIGHT) return AS_BRIGHT;
      return AS_NONE;
    case SCR_KEYBOARD: return AS_KEYS;
    case SCR_PARTY: return partyPick || partyDetail || boxSel || boxSwapFrom ? AS_NONE : AS_PARTY;
    case SCR_CARD: return cardPage == 2 ? AS_MOVES : AS_NONE;
    case SCR_MOVEPICK: return AS_PICK;
    case SCR_STARTER: return AS_STARTER;
    default: return AS_NONE;
  }
}

static tap::Target assistedTarget(uint8_t page, tap::Point p) {
  tap::Picker hit(p);
  switch (page) {
    case AS_HOME:
      for (int i=0; i<BTN_COUNT; ++i) hit.disk(buttons[i].cx, buttons[i].cy, BTN_HIT+9);
      hit.rect(WX_BUTTON_X-46, WX_BUTTON_Y-28, 93, 57, 5);
      break;
    case AS_MENU:
      for (int i=0; i<MENU_ROWS; ++i)
        if (i != 3) hit.rect(MENU_X+18, MENU_ROW_Y(i), MENU_W-35, MENU_ROW_H+1, 5);
      break;
    case AS_DATE:
    case AS_ALARM:
    case AS_TIME: {
      bool date = page == AS_DATE;
      if (date) for (int i=0; i<DATE_ORDER_COUNT; ++i)
        hit.rect(DATE_ORDER_X(i),DATE_ORDER_Y,DATE_ORDER_W,DATE_ORDER_H,4);
      for (int i=0; i<(date ? 3 : 2); ++i)
        hit.rect(fieldX(date,i),fieldY(date),fieldW(date),FIELD_BOTTOM-fieldY(date),5);
      for (int x : STEP_X) hit.rect(x,STEP_Y,STEP_W,STEP_H,8);
      if (page == AS_ALARM) hit.rect(ALM_SW_X,ALM_SW_Y,ALM_SW_W+1,ALM_SW_H+1,0);
      else for (int i=-1; i<=1; ++i) hit.rect(CX-49+i*98,278,98,45,3);
      break;
    }
    case AS_TOUCH:
      for (int y : {123,191,259}) hit.rect(CX-125,y,251,56,0);
      break;
    case AS_VOLUME:
    case AS_BRIGHT:
      hit.rect(VOLS_MINUS_X, VOL_ROW_Y, VOL_BTN_W, VOL_BTN_H, 4);
      hit.rect(VOLS_PLUS_X, VOL_ROW_Y, VOL_BTN_W, VOL_BTN_H, 4);
      if (page == AS_VOLUME) {
        hit.rect(SND_SW_X,SND_SW_Y,SND_SW_W,SND_SW_H);
        hit.rect(SND_TEST_X,SND_SW_Y,SND_SW_W,SND_SW_H);
      }
      break;
    case AS_LANGUAGE:
      for (int i=0; i<LANG_COUNT; ++i) {
        int x,y; langCell(i,x,y);
        hit.rect(x,y,LANG_CELL_W,LANG_CELL_H);
      }
      break;
    case AS_NET_KEYS:
      for (int i=0;i<30;i++)
        hit.rect(networkUi::keyX(i),networkUi::keyY(i),networkUi::keyWidth(i),44,3);
      break;
    case AS_KEYS:
      for (int i=0; i<28; ++i)
        hit.rect(keyX(i), KB_Y+i/KB_COLS*KB_H, keyWidth(i/KB_COLS), KB_H, 4);
      break;
    case AS_PARTY:
      for (int i=0; i<PARTY_SLOTS; ++i)
        hit.rect(PARTY_GRID_X+i%2*(PARTY_CELL_W+10), PARTY_GRID_Y+i/2*(PARTY_CELL_H+8),
                 PARTY_CELL_W+1, PARTY_CELL_H+1, 5);
      break;
    case AS_MOVES:
      for (int i=0; i<MOVE_SLOTS; ++i) hit.rect(70,MOVE_ROW_Y(i),327,51,6);
      break;
    case AS_PICK: {
      uint8_t moves[64];
      int left = learnableList(moves, sizeof(moves)) - movePickPage*MOVE_PICK_PER_PAGE;
      for (int i=0; i<MOVE_PICK_PER_PAGE && i<left; ++i) hit.rect(70,MOVE_PICK_Y(i),327,51,6);
      break;
    }
    case AS_STARTER:
      for (int i=0; i<starterCountShown(pet.region); ++i)
        hit.rect(70,STARTER_ROW_Y+i*(STARTER_ROW_H+STARTER_ROW_GAP),327,STARTER_ROW_H+1,6);
      break;
    case AS_WEATHER:
      if (weatherFresh(millis())) for (int i=0; i<4; ++i) hit.rect(CX-96+i*48,400,48,28,4);
      break;
  }
  if (uiCurrentScreen() == SCR_CLOCK)
    hit.rect(SET_OK_X,SET_OK_Y,SET_OK_W+1,SET_OK_H+1,0);
  tap::Target result = hit.pick();
  if (result.circle) for (int i=0; i<BTN_COUNT; ++i)
    if (buttons[i].cx == result.cx() && uiButtonDisabled(i)) return {};
  return result;
}

static bool rawOnly(uint8_t page, tap::Point p) {
  // Never shift a tap on the last two keys, retirement, or a disabled control.
  if (page == AS_KEYS && p.y >= KB_Y+4*KB_H && p.x >= keyX(28)) return true;
  if (page == AS_MENU && p.y >= MENU_ROW_Y(3) && p.y <= MENU_ROW_Y(3)+MENU_ROW_H) return true;
  if (page == AS_WEATHER && p.y < 400) return true;
  if (page == AS_HOME) {
    if (homeEvo.hit(p.x,p.y) && showEvolution()) return true;
    if (gymButtonHit(p.x,p.y) || gymDialHit(p.x,p.y) || stepPlateHit(p.x,p.y) ||
        teamButtonHit(p.x,p.y) || topBarHit(p.x,p.y)) return true;
    if (p.y >= FAR_BTN_Y && p.y <= FAR_BTN_Y+FAR_BTN_H &&
        (pet.canRunawayNow() || pet.wantFarewellButton())) return true;
    for (int i=0; i<BTN_COUNT; ++i) {
      int dx = p.x-buttons[i].cx, dy = p.y-buttons[i].cy;
      if (dx*dx+dy*dy <= BTN_HIT*BTN_HIT && uiButtonDisabled(i)) return true;
    }
  }
  return false;
}

static uint8_t heldPage = AS_NONE;
static bool acquired = false, exactTap = false;
static uint32_t flashUntil = 0;
static int firstRow = -1;

static bool editorPage(uint8_t page) {
  return page == AS_DATE || page == AS_TIME || page == AS_ALARM;
}

// Let a finger reach the adjacent home icon or key, stopping short of the
// swipe threshold. The clock preview can be read without auto-repeating.
static bool previewActive(uint32_t duration) {
  int limit = heldPage == AS_KEYS || heldPage == AS_NET_KEYS || heldPage == AS_HOME ? 76 : 52;
  return touchTrace.peak < limit && duration < (editorPage(heldPage) && !exactTap ? 4000U : 1500U);
}

static void updateAssistedTap(bool first) {
  if (first) {
    flashUntil = 0;
    heldPage = swallowGesture || !touchProfile.enabled ? AS_NONE : assistPage();
    if (heldPage && rawOnly(heldPage,touchTrace.first)) heldPage = AS_NONE;
    acquired = false;
    firstRow = -1;
    highlight = {};
    // The calibration screen, OK and the alarm toggle never get relocated.
    const auto &at = touchTrace.first;
    exactTap = heldPage == AS_TOUCH ||
      (uiCurrentScreen() == SCR_CLOCK && at.y >= SET_OK_Y) ||
      (heldPage == AS_ALARM && at.y >= ALM_SW_Y);
  }
  if (!heldPage) return;
  if (!previewActive(millis()-tStart) || holdFired || heldPage != assistPage()) {
    highlight = {};
    return;
  }
  // A quick slide out must also cancel when the rolling median is still
  // inside the original control on the last poll before lift.
  if (editorPage(heldPage) && firstRow == STEP_Y) {
    auto last = touchProfile.correct(touchTrace.last);
    if (assistedTarget(heldPage,last).y != STEP_Y) { highlight = {}; return; }
  }
  const auto &raw = touchTrace.filtered;
  tap::Point p = exactTap ? raw : touchProfile.correct(raw);
  tap::Target next = assistedTarget(heldPage,p);
  // Sliding off a step button must not change a field, unit, or format.
  // Raw-only controls can only be activated where the press started.
  if (next.valid() && (next.y == SET_OK_Y || (heldPage == AS_ALARM && next.y == ALM_SW_Y)) &&
      uiCurrentScreen() == SCR_CLOCK && !exactTap) next = {};
  if (exactTap && (!next.valid() || next.x > touchTrace.first.x || next.y > touchTrace.first.y ||
      touchTrace.first.x >= next.x+next.w || touchTrace.first.y >= next.y+next.h)) next = {};
  if (editorPage(heldPage) && next.valid() && firstRow >= 0 && next.y != firstRow) next = {};
  if (next.valid() && firstRow < 0) firstRow = next.y;
  // Resist small reversals at a shared boundary while sliding across controls.
  if (highlight.valid() && next.valid() && next.x != highlight.x &&
      abs(2*p.x - next.cx() - highlight.cx()) <= 6 && abs(next.cy()-highlight.cy()) < 16)
    return;
  if (highlight.valid() && next.valid() && next.y != highlight.y &&
      abs(2*p.y - next.cy() - highlight.cy()) <= 6 && next.cx() == highlight.cx())
    return;
  highlight = next;
  acquired |= next.valid();
}

// A preview is computed on copies so even a leap-day clamp can be cancelled.
static void previewStep(char *out, size_t n, int dir) {
  if (heldPage == AS_DATE) {
    int y=clockY, m=clockMo, d=clockD;
    dateStep(y,m,d,dateFocus,dir);
    int v[] = {d,m,y};
    snprintf(out,n,"%s  %02d/%02d/%02d",DATE_UNITS[gLang][dateFocus],
             v[dateField(gDateOrder,0)],v[dateField(gDateOrder,1)],v[dateField(gDateOrder,2)]);
  } else {
    bool alarm = heldPage == AS_ALARM;
    int h = alarm ? pet.alarmH : clockH, m = alarm ? pet.alarmM : clockM;
    stepTime(h,m,alarm,dir);
    const char *unit = T((alarm ? alarmFocus : timeFocus) ? S_MIN : S_HOUR);
    if (alarm || gClock24) snprintf(out,n,"%s  %02d:%02d",unit,h,m);
    else snprintf(out,n,"%s  %02d:%02d %s",unit,h%12 ? h%12 : 12,m,h<12 ? "AM" : "PM");
  }
}

// Put the label clear of a fingertip. The clock preview replaces its title.
static void touchBadge(const char *text, int y, bool key = false) {
  int w = key ? 76 : heldPage == AS_MENU ? 208 : 246, h = key ? 64 : 46;
  int x = CX-w/2;
  gfx->fillRoundRect(x,y,w,h,18,UI_INK);
  gfx->drawRoundRect(x+2,y+2,w-4,h-4,16,C565(61,229,209));
  const UiFont &font = key ? UIF_BIG : UIF_SMALL;
  uiTextFit(font,CX,uiMidY(font,y,h),text,UI_WHITE,1,w-18);
}

static void drawTouchPreview() {
  if (!heldPage || !highlight.valid() || heldPage != assistPage()) return;
  bool flash = !wasPressed;
  if (flash && !timeOn(millis(),flashUntil)) return;
  const auto &b = highlight;
  const uint16_t color = flash ? C565(110,226,110) : C565(34,225,219);
  {
    WView v(b.circle ? WBOT_DY : 0);
    // Tint the rendered pixels in place so text and icon details survive.
    int x = b.circle ? b.cx()-BTN_HALF : b.x;
    int y = b.circle ? b.cy()-BTN_HALF : b.y;
    int w = b.circle ? 2*BTN_HALF : b.w, h = b.circle ? 2*BTN_HALF : b.h;
    if (heldPage == AS_KEYS) { w -= 6; h -= 6; }
    if (x < 0 || y < 0 || x+w > LCD_WIDTH || y+h > LCD_HEIGHT) return;
    int radius = editorPage(heldPage) && b.y == STEP_Y ? 22 : heldPage == AS_KEYS ? 6 : 12;
    uint16_t *fb = gfx->getFramebuffer();
    for (int row=2; row<h-2; ++row) {
      int edge = row < h/2 ? row : h-1-row;
      int inset = edge < radius ? 2+(radius-edge)*(radius-edge)/radius : 2;
      uint16_t *line = fb+(y+row)*LCD_WIDTH+x;
      for (int col=inset; col<w-inset; ++col)
        if ((line[col] & 0x07e0) > 0x0200) line[col] = lerp565(line[col],color,flash ? 2 : 3,8);
    }
    for (int i=0; i<4; ++i)
      gfx->drawRoundRect(x+i,y+i,w-i*2,h-i*2,radius-i,i==0 || i==3 ? UI_INK : color);
  }
  if (flash) return;
  char label[64];
  if (b.circle) {
    static const StrId names[] = {S_FOOD_TITLE,S_SLEEP_TITLE,S_BATH_TITLE,S_TRAIN,S_MAP_TITLE};
    for (int i=0; i<BTN_COUNT; ++i) if (b.cx()==buttons[i].cx) touchBadge(T(names[i]),247);
  } else if (heldPage == AS_KEYS) {
    int row = (b.y-KB_Y)/KB_H;
    int key = row*KB_COLS+(b.x-keyLeft(row))/keyWidth(row);
    char letter[] = {KB_KEYS[key],0};
    touchBadge(letter,18,true);
  } else if (heldPage == AS_MENU) {
    menuRowLabel((b.y-MENU_ROW_Y(0))/(MENU_ROW_H+MENU_ROW_GAP),label,sizeof(label));
    touchBadge(label,b.y < 190 ? 390 : 28);
  } else if (editorPage(heldPage) && b.y == STEP_Y) {
    previewStep(label,sizeof(label),stepAt(b.cx(),b.cy()));
    touchBadge(label,22);
  }
}

// Always dispatch through onTap, including the page's own guards.
static void finishAssistedTap(uint32_t dt) {
  if (heldPage && heldPage != assistPage()) return;
  if (heldPage && acquired) {
    if (previewActive(dt) && highlight.valid()) {
      onTap(highlight.cx(),highlight.cy());
      if (heldPage == assistPage()) flashUntil = millis()+190;
    }
    return;
  }
  if (editorPage(heldPage)) return;  // no invisible edits outside the preview
  if (dt < 1500 && touchTrace.peak < 40) {
    pressPaint.accepted();
    onTap(tX0,tY0);
  }
}

// Calibration always uses uncorrected taps, including the reset and cancel buttons.
enum TouchLabel { TL_TITLE, TL_ASSIST, TL_START, TL_RESET, TL_AIM, TL_CANCEL, TL_SAVE,
                  TL_REPEAT, TL_FAILED, TL_MISS, TL_COUNT };
static const char *touchLabel(TouchLabel id) {
  static const char *const labels[LANG_COUNT][TL_COUNT] = {
    {"Toque","Ayuda","Calibrar","Restablecer","Toca el centro","Cancelar","Guardar","Reintentar","Error al guardar","Intenta de nuevo"},
    {"Touch","Assist","Calibrate","Reset","Tap the center","Cancel","Save","Try again","Save failed","Try again"},
    {"Tactile","Aide","Calibrer","Reinitialiser","Touchez le centre","Annuler","Enregistrer","Reessayer","Echec sauvegarde","Reessayer"},
    {"Touch","Hilfe","Kalibrieren","Zuruecksetzen","Mitte antippen","Abbrechen","Speichern","Nochmal","Speicherfehler","Nochmal"},
    {"Tocco","Aiuto","Calibra","Ripristina","Tocca il centro","Annulla","Salva","Riprova","Errore salvataggio","Riprova"},
    {"Toque","Ajuda","Calibrar","Redefinir","Toque no centro","Cancelar","Salvar","Tentar de novo","Erro ao salvar","Tente de novo"},
    {"触摸校准","辅助","开始校准","重置","点击圆心","取消","保存","重试","保存失败","请重试"},
    {"터치 보정","터치 도움","개인 보정 시작","보정값 초기화","원 중심을 누르세요","취소","저장","다시 측정","저장 실패","다시 누르세요"},
    {"タッチ補正", "タッチ補助", "個人設定を開始", "補正をリセット", "円の中心をタップ", "キャンセル", "保存", "やり直す", "保存失敗", "再度タップ"}
  };
  return labels[gLang][id];
}

static void touchButton(int y, const char *s, bool active) {
  gfx->fillRoundRect(CX-125,y,250,56,17,active ? UI_BAR_OK : UI_WHITE);
  gfx->drawRoundRect(CX-125,y,250,56,17,UI_INK);
  uiTextFit(UIF_SMALL,CX,uiMidY(UIF_SMALL,y,56),s,UI_INK,1,228);
}

static void renderTouchSettings() {
  char buf[72];
  if (calStage == TC_COLLECT) {
    uiTextFit(UIF_SMALL,CX,51,touchLabel(calMiss ? TL_MISS : TL_AIM),calMiss ? UI_BAR_BAD : UI_INK,1,229);
    tap::Point p = touchCal.target();
    gfx->fillCircle(p.x,p.y,31,UI_WHITE);
    gfx->drawCircle(p.x,p.y,31,UI_INK);
    gfx->drawCircle(p.x,p.y,18,UI_INK);
    gfx->fillCircle(p.x,p.y,7,UI_BAR_OK);
    gfx->drawCircle(p.x,p.y,7,UI_INK);
    snprintf(buf,sizeof(buf),"%d / %d",touchCal.count+1,tap::Calibration::N);
    uiText(UIF_SMALL,CX,432,buf,UI_INK,1);
  } else {
    uiTextFit(UIF_BIG,CX,66,touchLabel(TL_TITLE),UI_INK,1,244);
    bool show = calStage == TC_REVIEW || (calStage == TC_IDLE && touchProfile.calibrated);
    tap::Point bias = calStage == TC_REVIEW ? touchCal.result : touchProfile.offset;
    if (show) snprintf(buf,sizeof(buf),"X %+d   Y %+d px",-bias.x,-bias.y);
    else snprintf(buf,sizeof(buf),"X 0   Y 0 px");
    if (calStage != TC_RETRY)
      uiTextFit(UIF_SMALL,CX,calStage == TC_IDLE ? 107 : 172,calSaveError ? touchLabel(TL_FAILED) : buf,UI_INK,1,290);
    if (calStage == TC_IDLE) {
      snprintf(buf,sizeof(buf),"%s  %s",touchLabel(TL_ASSIST),T(touchProfile.enabled ? S_SND_ON : S_SND_OFF));
      touchButton(123,buf,touchProfile.enabled);
      touchButton(191,touchLabel(TL_START),true);
      touchButton(259,touchLabel(TL_RESET),false);
    } else {
      touchButton(221,touchLabel(calStage == TC_REVIEW ? TL_SAVE : TL_REPEAT),true);
    }
  }
  if (calStage != TC_IDLE) touchButton(359,touchLabel(TL_CANCEL),false);
}

static bool storeTouchProfile(tap::Profile next) {
  Preferences prefs;
  calSaveError = !prefs.begin("touch",false) || prefs.putUInt("profile",next.pack()) != sizeof(uint32_t);
  prefs.end();
  if (calSaveError) { sfxPlay(SFX_DENY); return false; }
  touchProfile = next;
  return true;
}

static void touchSettingsTap(int x, int y) {
  auto button = [&](int top) { return abs(x-CX) <= 125 && y >= top && y < top+56; };
  if (calStage != TC_IDLE && button(359)) {
    calStage = TC_IDLE;
    calSaveError = false;
  } else if (calStage == TC_COLLECT) {
    calMiss = !touchCal.record({(int16_t)x,(int16_t)y});
    if (calMiss) { sfxPlay(SFX_DENY); return; }
    if (touchCal.count == tap::Calibration::N) calStage = touchCal.solve() ? TC_REVIEW : TC_RETRY;
  } else if ((calStage == TC_IDLE && button(191)) || (calStage == TC_RETRY && button(221))) {
    touchCal = {};
    calMiss = calSaveError = false;
    calStage = TC_COLLECT;
  } else if (calStage == TC_REVIEW && button(221)) {
    if (!storeTouchProfile({true,true,touchCal.result})) return;
    calStage = TC_IDLE;
  } else if (calStage == TC_IDLE && button(123)) {
    auto next = touchProfile;
    next.enabled = !next.enabled;
    if (!storeTouchProfile(next)) return;
  } else if (calStage == TC_IDLE && button(259)) {
    if (!storeTouchProfile({touchProfile.enabled,false,{}})) return;
  } else return;
  sfxPlay(SFX_TAP);
}

// The acknowledgement must not light a different action in the same spot
// after a menu transition. Distinguish subpages sharing a screen ID too.
static uint32_t buttonView() {
  uint32_t view = uint32_t(uiCurrentScreen()) << 24;
  auto page = [view](uint8_t group, uint8_t a = 0, uint8_t b = 0) {
    return view | (uint32_t(group) << 16) | (uint32_t(a) << 8) | b;
  };
  if (pickOpen) return page(29,pickPage,lineup.editing);
  if (hall::page) return page(28,hall::page,hall::region);
  if (cardOpen) return page(27,cardPage);
  if (weatherPage) return page(1,weatherPage);
  if (partyOpen) return page(2,releaseConfirm,boxOpen ? boxDetail : partyDetail);
  if (galleryOpen) return page(3,galleryPage,galleryDetail != 0);
  if (battleOpen) return page(4,btlMenu,btlMsgCount);
  if (clockOpen) return page(5,settingsPage,settingsPage==SET_WIFI?(int)networkUi::page:(int)calStage);
  if (shopOpen) return page(6,shopCat,mirrorItem >= 0 ? 2 : shopConfirm >= 0);
  if (bagOpen) return page(7,bagCat);
  if (foodOpen) return page(8,foodCat);
  if (bathOpen) return page(9);
  if (sleepOpen) return page(10);
  if (hubOpen) return page(11,hubPage);
  if (stepsOpen) return page(12,bookOpen,digOpen || guideId);
  if (mapOpen) return page(13,mapPage);
  if (gymCardOpen) return page(14);
  if (albumOpen) return page(15,albumDlg);
  if (diaryOpen) return page(16);
  if (missionsOpen) return page(17,questView);
  if (choresOpen) return page(18);
  if (piggyOpen) return page(19);
  if (menuOpen) return page(20);
  if (placeScene) return page(21,placeScene,schoolMode);
  if (tourOpen) return page(22,tourPhase);
  if (fpOpen) return page(23,fpGame);
  if (sackOpen || scrubOpen) return page(26,sackOpen,scrubOpen);
  if (fpMenuCat || arcadeView) return page(24,fpMenuCat,arcadeView);
  if (pet.hasLearnOffer()) return page(25,pet.learnOffer());
  return page(0,choiceKind,(choiceKind == CH_BRANCH || choiceKind == CH_RULE) ? branchIndex : (tripCallAsk || confirmUntil));
}

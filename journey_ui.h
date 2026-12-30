#pragma once
#include "journey_art.h"

namespace journey {
static constexpr uint16_t sea = 0x12f0, leaf = 0x044e, coral = 0xb249;
static void button(int x, int y, int w, const char *s, uint16_t c = sea, bool active = true) {
  pressPaint.rect(x,y,w,UI_TAP_MIN,14,active ? c : UI_TRACK_TEXT,active);
  uiTextFit(UIF_SMALL,x+w/2,uiMidY(UIF_SMALL,y,UI_TAP_MIN),s,UI_WHITE,1,w-10);
}
static void say(const char *s) {
  fpShowToast(S_PLACE_TRIP, UI_BAR_OK);
  snprintf(fpToastText,sizeof(fpToastText),"%s",s);
}
static void mark() {
  const auto &a = pet.itinerary;
  if (pet.stampPlace()) {
    const int n = a.stamps.count(), r = region(a.place);
    char msg[72];
    if (a.stamps.count(r) == size(r)) snprintf(msg,sizeof(msg),"+100 %s",T(S_COINS));
    else if (n % 5 == 0) snprintf(msg,sizeof(msg),"+1 %s",T(S_BALL_ULTRA));
    else snprintf(msg,sizeof(msg),"%s  %d / %d",word(Stamp),n,total);
    say(msg);
    sfxPlay(SFX_MEDAL);
  } else { zone = region(a.place); page = a.mode == Short ? Map : Menu; }
}
static void homeArt() {
  const auto &a = pet.itinerary;
  landscape(a.place,pet.lastSeenEpoch,powerFxAllowed(gPowerLevel) ? millis() : 0,a.stamps.has(a.place));
}
static void controls() {
  if (pet.onTrip()) {
    char time[36];
    unsigned left = pet.jobUntil - pet.lastSeenEpoch;
    snprintf(time,sizeof(time),T(S_TRIP_LEFT_FMT),left/60,left%60);
    gfx->fillRoundRect(155,111,156,34,12,UI_WHITE);
    uiTextFit(UIF_SMALL,CX,uiMidY(UIF_SMALL,111,34),time,UI_INK,1,146);
    button(TRIP_RECALL_X,TRIP_CALL_Y,TRIP_CALL_W,T(S_TRIP_CALL),coral);
  }
  button(TRIP_ATLAS_X,TRIP_CALL_Y,TRIP_CALL_W,word(Atlas));
}
static bool mainTap(int x, int y) {
  if (!pet.itinerary.away() || pet.isEgg() || pet.ceremony || pet.evolving() || confirmUntil || feedMenuUntil) return false;
  if (x >= 70 && x <= 142 && y >= 181 && y <= 242) { mark(); return true; }
  if (x >= TRIP_ATLAS_X && x < TRIP_ATLAS_X+TRIP_CALL_W && y >= TRIP_CALL_Y && y < TRIP_CALL_Y+TRIP_CALL_H) {
    zone = region(pet.itinerary.place);
    page = pet.onTrip() ? Map : Menu;
    return true;
  }
  return false;
}
static int dotX(int i) { return 111 + ((i/6)%2 ? 5-i%6 : i%6)*49; }
static int dotY(int i) { return 159 + (i/6)*34 + (i%3)*4; }
static void atlas() {
  const auto &a = pet.itinerary;
  char line[90];
  snprintf(line,sizeof(line),"%s %d  /  %s %d",word(Visited),a.visited.count(),word(Stamp),a.stamps.count());
  uiTextFit(UIF_SMALL,CX,103,line,UI_TRACK_TEXT,1,244);
  snprintf(line,sizeof(line),"%s  %d / %d",guideRegionName(zone),a.stamps.count(zone),size(zone));
  uiTextFit(UIF_MID,CX,132,line,UI_INK,1,264);
  gfx->fillRoundRect(82,141,302,150,20,0xc75e);
  for (int i=0;i<size(zone);++i) {
    int x=dotX(i), y=dotY(i);
    gfx->fillCircle(x,y,19,0xaed1);
    if (i) gfx->drawLine(dotX(i-1),dotY(i-1),x,y,0x348f);
  }
  for (int i=0;i<size(zone);++i) {
    int id=index(zone,i), x=dotX(i), y=dotY(i);
    gfx->fillCircle(x,y,8,UI_INK);
    gfx->fillCircle(x,y,6,a.stamps.has(id) ? coral : a.visited.has(id) ? UI_WHITE : 0x9d34);
    if (id==a.place) {
      gfx->drawCircle(x,y,12,UI_INK);
      gfx->fillTriangle(x,y-19,x+12,y-14,x,y-9,coral);
    }
  }
  snprintf(line,sizeof(line),"%s %d/%d",word(Postcards),a.visited.count(zone),size(zone));
  button(86,299,50,"<"); button(141,299,184,line,leaf,a.visited.count(zone)); button(330,299,50,">");
  button(158,344,150,T(S_BACK));
}
static void turn(int step) {
  if (page==Map) zone = (zone + regions + step)%regions;
  else if (page==Card) {
    for (int i=1;i<=size(zone);i++) {
      const int slot = (card/regions + size(zone) + step*i)%size(zone);
      if (pet.itinerary.visited.has(index(zone,slot))) { card=index(zone,slot); break; }
    }
  }
}
static void postcard() {
  const bool stamped = pet.itinerary.stamps.has(card);
  landscape(card,pet.lastSeenEpoch,0,stamped);
  gfx->fillRect(0,312,466,154,UI_WHITE);
  char line[96];
  snprintf(line,sizeof(line),"%s   #%03d",guideRegionName(zone),card+1);
  gfx->fillRoundRect(98,53,270,42,14,UI_WHITE);
  uiTextFit(UIF_SMALL,CX,81,line,UI_INK,1,232);
  name(line,sizeof(line),card);
  uiTextFit(UIF_MID,CX,343,line,UI_INK,1,266);
  button(101,356,48,"<"); button(154,356,158,T(S_BACK)); button(317,356,48,">");
}
static void menu() {
  auto &a = pet.itinerary;
  char line[96];
  if (!a.away()) {
    uiTextFit(UIF_MID,CX,123,T(S_PLACE_TRIP),UI_INK,1,236);
    snprintf(line,sizeof(line),"%s  %u/2",word(DayTrip),pet.tripsLeft());
    button(104,140,258,line);
    uiTextFit(UIF_TINY,CX,201,"30 - 60 min   /   07:00 - 20:00",UI_TRACK_TEXT,1,265);
    button(104,211,258,word(LongTrip),leaf);
    snprintf(line,sizeof(line),"%s   07:00",word(Tomorrow));
    uiTextFit(UIF_TINY,CX,272,line,UI_TRACK_TEXT,1,260);
    snprintf(line,sizeof(line),"%s   %d/%d",word(Atlas),a.stamps.count(),total);
    button(104,285,258,line);
    button(158,338,150,T(S_CLOSE),coral);
    return;
  }
  const int id = a.place;
  name(line,sizeof(line),id);
  uiTextFit(UIF_SMALL,CX,106,line,UI_INK,1,252);
  snprintf(line,sizeof(line),"%s  /  %s",guideRegionName(region(id)),typeName(type(id)));
  uiTextFit(UIF_SMALL,CX,134,line,sea,1,270);
  if (a.longTrip()) {
    const char *goal = task(id)==CatchFish ? T(S_FISH) : task(id)==Meal ? T(S_FOOD_TITLE) : word(Win);
    snprintf(line,sizeof(line),"%s %d/1   %s %d/1",word(Stamp),a.stamps.has(id),goal,a.activity || a.completed.has(id));
    uiTextFit(UIF_SMALL,CX,163,line,UI_INK,1,285);
    const bool ready = a.activity && a.stamps.has(id) && !a.completed.has(id);
    snprintf(line,sizeof(line),"%s  +15  +1 %s",a.completed.has(id) ? "OK" : T(S_CLAIM),T(S_BALL_GREAT));
    button(90,174,286,line,leaf,ready);
    button(90,225,139,T(S_PLACE_GRASS));
    button(237,225,139,T(S_FISH),sea,water(terrain(id)));
    snprintf(line,sizeof(line),"%s   07:00",word(a.mode==Tour ? Return : CancelReturn));
    button(90,276,286,line,coral);
  }
  button(104,327,127,word(Atlas));
  button(235,327,127,T(S_CLOSE));
}
void render() {
  if (page==Card) postcard();
  else {
    drawPanelBase();
    if (page==Map) atlas(); else menu();
  }
  drawFpToast();
}
void tap(int x, int y) {
  auto &a = pet.itinerary;
  auto hit = [&](int left, int top, int w) { return x>=left && x<left+w && y>=top && y<top+UI_TAP_MIN; };
  if (page==Card) {
    if (hit(101,356,48)) turn(-1);
    else if (hit(317,356,48)) turn(1);
    else if (hit(154,356,158)) page=Map;
    return;
  }
  if (page==Map) {
    if (hit(86,299,50)) turn(-1);
    else if (hit(330,299,50)) turn(1);
    else if (hit(158,344,150)) page=a.mode==Short ? Closed : Menu;
    else if (hit(141,299,184) || (x>=82 && x<384 && y>=141 && y<291)) {
      if (!a.visited.count(zone)) { sfxPlay(SFX_DENY); return; }
      card=index(zone,size(zone)-1);
      turn(1);
      for (int i=0;i<size(zone);i++) {
        if (abs(x-dotX(i))<=21 && abs(y-dotY(i))<=16) {
          if (!a.visited.has(index(zone,i))) { sfxPlay(SFX_DENY); return; }
          card=index(zone,i);
        }
      }
      page=Card;
    }
    return;
  }
  if (!a.away()) {
    if (hit(104,140,258)) {
      if (startTripFromMap()) {
        page=Closed;
        char line[48]; name(line,sizeof(line),a.place); say(line);
      }
    } else if (hit(104,211,258)) {
      pollPetClock(true);
      if (fpBlockedBySick()) return;
      if (pet.isEgg() || pet.ceremony) { sfxPlay(SFX_DENY); return; }
      if (pet.startTour(random(65536))) {
        page=Closed;
        char line[48]; name(line,sizeof(line),a.place); say(line);
      } else fpShowToast(pet.sleeping ? S_WILD_ASLEEP : S_NO_SPRITES,UI_BAR_WARN);
    } else if (hit(104,285,258)) page=Map;
    else if (hit(158,338,150)) page=Closed;
    return;
  }
  if (hit(104,327,127)) { zone=region(a.place); page=Map; }
  else if (hit(235,327,127)) page=Closed;
  else if (a.longTrip()) {
    if (hit(90,174,286) && pet.claimPlace()) {
      sfxPlay(SFX_MEDAL);
      char msg[80];
      uint8_t item = souvenir(a.place);
      snprintf(msg,sizeof(msg),"%s  x%u",EVO_ITEMS[item-1][gLang],pet.evoBag.count(item));
      say(msg);
    } else if (hit(90,276,286)) pet.toggleReturn();
    else if (hit(90,225,139)) {
      hall::terrain=type(a.place);
      if (startWildBattle()) page=Closed;
      hall::terrain=T_NONE;
    } else if (hit(237,225,139) && water(terrain(a.place)) && !fpBlockedBySick() && !pet.sleeping && !pet.isEgg()) {
      page=Closed;
      schoolReset();
      enterPlaceFamily();
      placeScene=PLACE_LAKE;
      fishPhase=FISH_IDLE;
      placeMsgUntil=placeAnimUntil=0;
      fishShow=placeFriend=0;
    }
  }
}
}

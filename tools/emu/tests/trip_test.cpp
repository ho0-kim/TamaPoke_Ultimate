// Phase 45: the Pokemon trip, on the real sketch.
#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "audio.h"
#include "party.h"
#include "moves.h"
#include "battle.h"
#include "i18n.h"
#include <vector>
#include <chrono>
#include <thread>

uint32_t g_seed = 0x7819;
FakeSerial Serial;
FakeESP ESP;
FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }

void setup(); void loop();
extern Pet pet;
extern Arduino_Canvas *gfx;
void emuSetMillis(uint32_t ms);
void rtcSetEpoch(uint32_t epoch);
extern bool mapOpen, tripCallAsk, sackOpen, fpOpen, battleOpen;
extern uint8_t mapPage;
extern uint32_t fpToastUntil, lastInteract;
extern char fpToastText[48];
bool startTripFromMap();
bool fpBlockedBySick();
bool startWildBattle();
void onTap(int16_t x, int16_t y);

static int bad = 0;
static void ck(bool ok, const char *what) {
  printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
  if (!ok) bad++;
}
static void pumpMs(int ms) {
  for (int i = 0; i < ms / 30; i++) {
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    loop();
  }
}
static void click(int x, int y) {
  g_touchX = x; g_touchY = y; g_touchDown = true;
  emuFireInterrupt();
  pumpMs(150);
  g_touchDown = false;
  emuFireInterrupt();
  pumpMs(90);
}

static const uint32_t DAY = 86400, D0 = 20000 * DAY + 10 * 3600;   // 10:00

static void fresh(Pet &p) {
  p.begin();
  p.dbgHatchAs(1, false);
  p.lastSeenEpoch = D0;
  p.sleeping = false; p.ceremony = CER_NONE; p.sickness = SICK_NONE;
  p.jobKind = JOB_NONE; p.jobUntil = 0; p.jobDay = 0;
  p.tripsToday = 0; p.tripDay = 0; p.tripTale = 0; p.tripFriend = 0; p.tripCoins = 0; p.tripBackFlash = false;
  p.fullness = p.joy = p.energy = p.hygiene = 60;
  p.wildBalls[0] = p.wildBalls[1] = 0; p.wildCharges = 0;
  p.foodCount[FOOD_COOKIE] = 0; p.seedCount = 0; p.soapCount = 0;
  p.bond = 10; p.poops = 0;
  p.stepDay = 0; p.stepCount = 0; p.stepGoalsDone = 0; p.stepGoalNew = 0;
}

static void storyTests() {
  uint8_t count[TALE_KINDS] = { 0 };
  for (int r = 0; r < 100; r++) count[Pet::tripTaleForRoll((uint8_t)r)]++;
  ck(count[TALE_COINS] == 25 && count[TALE_BALL] == 15 && count[TALE_FRIEND] == 20, "coins 25%, a ball 15%, a friend 20%");
  ck(count[TALE_COOKIE] == 10 && count[TALE_SEED] == 10 && count[TALE_SOAP] == 5, "cookie 10%, seed 10%, soap 5%");
  ck(count[TALE_GRASS] == 10 && count[TALE_GREAT] == 5, "an encounter 10%, a Great Ball 5%");
  ck(count[TALE_NONE] == 0, "and every roll tells a story");
  ck(Pet::tripCoinsForRoll(0) == 5 && Pet::tripCoinsForRoll(5) == 10 && Pet::tripCoinsForRoll(6) == 5, "5 to 10 coins");
  ck(Pet::tripSecsForRoll(0) == 1800 && Pet::tripSecsForRoll(1800) == 3600 && Pet::tripSecsForRoll(1801) == 1800, "30 to 60 minutes");

  Pet p; fresh(p);
  uint32_t c = p.coins;
  p.payTale(TALE_COINS, 3, 0);
  ck(p.coins >= c + 8 && p.tripCoins == 8 && p.tripTale == TALE_COINS, "coins pay what the story says");
  ck(p.joy == 65, "every trip gives +5 joy");
  ck(p.tripBackFlash, "and it announces itself");
  p.payTale(TALE_BALL, 0, 0);    ck(p.wildBalls[0] == 1 && p.tripCoins == 0, "a Poke Ball");
  p.payTale(TALE_GREAT, 0, 0);   ck(p.wildBalls[1] == 1, "a Great Ball");
  p.payTale(TALE_COOKIE, 0, 0);  ck(p.foodCount[FOOD_COOKIE] == 1, "a cookie");
  p.payTale(TALE_SEED, 0, 0);    ck(p.seedCount == 1, "a seed");
  p.payTale(TALE_SOAP, 0, 0);    ck(p.soapCount == 1, "a soap");
  p.wildCharges = 3;
  p.payTale(TALE_GRASS, 0, 0);   ck(p.wildCharges == 4, "an encounter, above the limit of 3");
  p.joy = 50; p.bond = 10;
  memset(p.dexReg, 0, sizeof(p.dexReg));
  p.payTale(TALE_FRIEND, 0, 1234);
  ck(p.joy == 65 && p.bond == 13 && p.tripFriend > 0, "a friend: +10 joy and +3 bond, on top");
  ck(!p.isRegistered(p.tripFriend), "a friend it only met stays out of the Pokedex");
  p.wildBalls[0] = BALL_STACK_MAX; p.wildBalls[1] = BALL_STACK_MAX;
  p.foodCount[FOOD_COOKIE] = FOOD_STACK_MAX; p.seedCount = FOOD_STACK_MAX; p.soapCount = FOOD_STACK_MAX;
  p.payTale(TALE_BALL, 0, 0); p.payTale(TALE_GREAT, 0, 0); p.payTale(TALE_COOKIE, 0, 0); p.payTale(TALE_SEED, 0, 0); p.payTale(TALE_SOAP, 0, 0);
  ck(p.wildBalls[0] == BALL_STACK_MAX && p.wildBalls[1] == BALL_STACK_MAX && p.foodCount[FOOD_COOKIE] == FOOD_STACK_MAX
     && p.seedCount == FOOD_STACK_MAX && p.soapCount == FOOD_STACK_MAX, "full stacks stay at 99");
}

static void limitTests() {
  { Pet p; fresh(p);
    ck(p.tripsLeft() == 2, "2 trips a day");
    ck(p.startTrip(0) && p.onTrip() && p.jobUntil == D0 + 1800, "it leaves");
    ck(p.tripsLeft() == 1, "one left");
    ck(!p.startTrip(0), "not while it is away");
    p.lastSeenEpoch = p.jobUntil; p.callBackTrip();
    ck(p.startTrip(1800) && p.jobUntil == p.lastSeenEpoch + 3600, "the second");
    p.callBackTrip();
    ck(p.tripsLeft() == 0 && !p.startTrip(0) && !p.onTrip(), "no third");
    p.lastSeenEpoch = D0 + DAY;
    ck(p.tripsLeft() == 2 && p.startTrip(0), "the next day there are 2 again");
  }
  { Pet p; fresh(p); p.sleeping = true; ck(!p.startTrip(0), "asleep: it stays"); }
  { Pet p; fresh(p); p.sickness = SICK_COLD; ck(!p.startTrip(0), "sick: it stays"); }
  { Pet p; fresh(p); p.ceremony = CER_FAREWELL; ck(!p.startTrip(0), "in a ceremony: it stays"); }
  { Pet p; fresh(p); p.speciesId = -1; ck(!p.startTrip(0), "an egg: it stays"); }
  { Pet p; fresh(p); p.startJob(JOB_CAFE);
    ck(p.atWork() && !p.startTrip(0) && p.tripsLeft() == 2, "at work: it stays, and no trip is used");
    ck(!p.onTrip(), "a job is not a trip");
  }
  { Pet p; fresh(p); p.startTrip(0);
    ck(!p.startJob(JOB_CAFE), "away on a trip: no job");
    ck(!p.jobDoneToday(), "and the job is still free today");
  }
  { Pet p; fresh(p); p.lastSeenEpoch = 20000 * DAY + 19 * 3600 + 59 * 60;
    ck(p.startTrip(0), "19:59: it can still leave");
  }
  { Pet p; fresh(p); p.lastSeenEpoch = 20000 * DAY + 20 * 3600;
    ck(!p.startTrip(0) && p.tripsLeft() == 2, "20:00: too late, and nothing is used");
  }
  { Pet p; fresh(p); p.lastSeenEpoch = 20000 * DAY + 6 * 3600 + 59 * 60;
    ck(!p.startTrip(0), "06:59: too early");
  }
  { Pet p; fresh(p); p.lastSeenEpoch = 20000 * DAY + 7 * 3600;
    ck(p.startTrip(0), "07:00: it can leave");
  }
  { Pet p; fresh(p); p.lastSeenEpoch = 0;
    ck(!p.startTrip(0), "no clock: it stays");
  }
}

static void awayTests() {
  { Pet p; fresh(p);        // needs pause
    p.startTrip(0);
    p.lastSeenEpoch += 300;
    for (int i = 0; i < 5; i++) p.dbgTick();
    ck(p.fullness == 60 && p.joy == 60 && p.energy == 60 && p.hygiene == 60, "needs do not drop while away");
    ck(!p.needBeepDue(1000000), "and it does not beep for them");
  }
  { Pet p; fresh(p);        // home
    p.startTrip(0);
    uint32_t back = p.jobUntil;
    p.lastSeenEpoch = back;
    p.dbgTick();
    ck(!p.onTrip() && p.jobKind == JOB_NONE, "it comes home on time");
    ck(p.tripTale != TALE_NONE, "with a story");
    ck(!p.jobDoneToday(), "which does not use up the job");
    uint8_t t = p.tripTale;
    int16_t f = p.tripFriend;
    p.tripBackFlash = false;
    { Pet q; q.begin();     // unplugged right after
      ck(q.tripTale == t && q.tripFriend == f, "the story survives an unplug");
      ck(!q.tripBackFlash, "(the chime is only for the moment it arrives)");
      q.lastSeenEpoch = back + 60;
      uint8_t j = q.joy;
      q.dbgTick();
      ck(q.tripTale == t && q.joy <= j, "and is not paid twice");
    }
    p.readTale();
    Pet r; r.begin();
    ck(r.tripTale == TALE_NONE, "reading it clears it, for good");
  }
  { Pet p; fresh(p);        // the ball was off when it was due
    p.startTrip(0);
    Pet q; q.begin();
    ck(q.jobKind == JOB_TRIP && q.onTrip() == (q.lastSeenEpoch < q.jobUntil), "a trip under way survives a restart");
    q.lastSeenEpoch = q.jobUntil + 3 * 3600;
    q.dbgTick();
    ck(q.jobKind == JOB_NONE && q.tripTale != TALE_NONE, "and if it is overdue it comes home at the next start");
  }
  { Pet p; fresh(p);        // call back
    p.startTrip(0);
    uint32_t c = p.coins;
    uint8_t j = p.joy;
    p.callBackTrip();
    ck(!p.atWork() && p.tripTale == TALE_NONE && p.coins == c && p.joy == j, "called back: no story and no reward");
    ck(p.tripsLeft() == 1, "and it still counts");
    p.lastSeenEpoch += 7200;
    p.dbgTick();
    ck(p.tripTale == TALE_NONE, "and no story turns up later");
  }
  { Pet p; fresh(p);        // the clock moves
    p.startTrip(1800);
    p.lastSeenEpoch -= 10 * DAY;
    p.dbgTick();
    ck(!p.atWork() && p.jobKind == JOB_NONE, "a clock moved back cannot keep it away");
  }
  { Pet p; fresh(p);
    p.startTrip(0);
    p.lastSeenEpoch += 10 * DAY;
    p.dbgTick();
    ck(!p.atWork() && p.tripTale != TALE_NONE, "a clock moved forward brings it home");
  }
  { Pet p; fresh(p);        // step goals wait
    p.startTrip(0);
    p.fullness = 50;
    p.addSteps(2500);
    ck(p.stepGoalsDone == 0 && p.fullness == 50, "a step goal waits while it is away");
    ck(p.stepsToday() == 2500, "though the steps still count");
    p.lastSeenEpoch = p.jobUntil;
    p.dbgTick();
    p.claimStepGoals();
    ck(p.stepGoalsDone == 1, "and it pays once it is home");
  }
  { Pet p; fresh(p);        // a job still pays as it did
    p.startJob(JOB_CAFE);
    uint32_t c = p.coins;
    p.lastSeenEpoch = p.jobUntil;
    p.dbgTick();
    ck(p.coins > c && p.jobDoneFlash && p.tripTale == TALE_NONE, "a job still pays, with no story");
  }
  { Pet p; fresh(p);        // a save from before trips
    p.startJob(JOB_POST);
    { Preferences pr; pr.begin("tamapoke", false);
      pr.remove("tpn"); pr.remove("tpd"); pr.remove("tpt"); pr.remove("tpf"); pr.remove("tpc"); pr.end(); }
    Pet q; q.begin();
    q.lastSeenEpoch = D0;
    ck(q.tripTale == TALE_NONE && q.tripsLeft() == 2, "an old save has no trips taken");
    ck(q.jobKind == JOB_POST, "and keeps a job under way");
  }
}

static void flowTests() {
  rtcSetEpoch(D0);
  pet.dbgHatchAs(1, false);
  pet.ceremony = CER_NONE; pet.sleeping = false; pet.sickness = SICK_NONE;
  pet.lastSeenEpoch = D0;
  pet.jobKind = JOB_NONE; pet.jobUntil = 0; pet.tripsToday = 0; pet.tripDay = 0; pet.tripTale = 0;
  while (pet.hasLearnOffer()) pet.declineLearn();
  pumpMs(120);
  mapPage = 2;
  mapOpen = true;
  lastInteract = millis();
  click(233 - 152 + 74, 76 + 52 + 26);   // the first tile on page 3
  ck(!pet.onTrip() && !mapOpen, "the Trip tile opens the route picker without spending a trip");
  click(233,161);
  ck(pet.onTrip(), "short trip sends it off");
  ck(!mapOpen, "and closes the map");
  ck(fpToastUntil != 0 && fpToastText[0] != 0, "departure names the destination");
  fpToastUntil=0;
  click(98,200);
  ck(pet.itinerary.stamps.has(pet.itinerary.place), "tap the short trip landmark");
  fpToastUntil=0;
  click(356,286);
  click(231,315);
  click(234,373);
  click(230,365);
  ck(pet.onTrip() && !tripCallAsk, "atlas and postcard round trip does not recall the companion");
  mapPage = 0;

  ck(fpBlockedBySick(), "games are blocked while it is away");
  ck(!startWildBattle() && !battleOpen, "and wild fights");
  fpToastUntil = 0; pumpMs(60);

  lastInteract = millis();
  click(105, 266 + 20);                  // Call back
  ck(tripCallAsk && pet.onTrip(), "Call back asks first");
  lastInteract = millis();
  click(298, 278);                       // NO
  ck(!tripCallAsk && pet.onTrip(), "NO leaves it away");
  lastInteract = millis();
  click(105, 266 + 20);
  lastInteract = millis();
  click(168, 278);                       // YES
  ck(!pet.onTrip() && !tripCallAsk && pet.tripTale == TALE_NONE, "YES brings it home, with no story");

  // the story card
  pet.payTale(TALE_COINS, 2, 0);
  pumpMs(60);
  ck(pet.tripTale == TALE_COINS, "the story is waiting");
  pumpMs(120);
  ck(!pet.tripBackFlash, "the chime has played");
  lastInteract = millis();
  click(233, 200);
  ck(pet.tripTale == TALE_NONE, "a tap closes the story");
  ck(!pet.onTrip(), "and does nothing else");

  // too late, through the tile
  rtcSetEpoch(20000 * DAY + 20 * 3600 + 60);
  pet.tripsToday = 0; pet.tripDay = 0;
  ck(!startTripFromMap() && !pet.onTrip(), "the tile says it is too late at night");
  pet.lastSeenEpoch = D0;
}

static std::vector<uint16_t> signLine(uint32_t ms) {
  emuSetMillis(ms);
  gfx->frameReady = false;
  loop();
  ck(gfx->frameReady, "the home screen flushes without a tap");
  std::vector<uint16_t> line;
  for (int y = 220; y < 255; ++y) {
    const uint16_t *row = gfx->buffer() + y * gfx->_w;
    line.insert(line.end(), row + 150, row + 316);
  }
  return line;
}

static void countdownTests() {
  setLang(LANG_KO);
  const uint32_t base = (millis() / 1000 + 8) * 1000 + 100;
  emuSetMillis(base - 4000);
  lastInteract = millis();
  const uint32_t back = 20000 * DAY + 14 * 3600 + 57 * 60;
  pet.jobKind = JOB_TRIP;
  pet.jobUntil = back;
  pet.lastSeenEpoch = back - 904;
  rtcSetEpoch(pet.lastSeenEpoch);
  loop();  // let outstanding album notifications clear before sampling the sign
  fpToastUntil = 0;
  auto quarter = signLine(base);
  auto next = signLine(base + 1000);
  ck(quarter != next, "the trip sign rolls from 15:00 to 14:59");
  auto a = signLine(base + 3000);
  auto b = signLine(base + 4000);
  ck(pet.jobUntil - pet.lastSeenEpoch == 896, "the countdown uses current RTC seconds");
  ck(a != b, "the trip sign advances from 14:57 to 14:56 without touch");
  ck(pet.onTrip() && pet.jobUntil == back, "drawing leaves the return time intact");
  pet.jobKind = JOB_CAFE;
  auto work = signLine(base + 5000);
  ck(work == signLine(base + 6000), "a regular job keeps its fixed return time");

  pet.jobKind = JOB_TRIP;
  pet.passport.stops = 2;
  pet.passport.progress = 0;
  rtcSetEpoch(back - 2);
  auto last = signLine(base + 7000);
  ck(pet.onTrip() && pet.lastSeenEpoch == back - 1, "the sign stays until the final second");
  auto home = signLine(base + 8000);
  ck(!pet.onTrip() && last != home, "the sign disappears at the deadline");
  ck(pet.jobKind == JOB_NONE && pet.tripTale != TALE_NONE && pet.passport.progress == 500,
     "the return story and reward arrive with the final frame");
  pet.dbgTick();
  ck(pet.passport.progress == 500, "the next minute cannot pay the trip twice");
}

static void tourTouchTests() {
  rtcSetEpoch(D0);
  pet.lastSeenEpoch = D0;
  pet.tripTale=0;
  pet.jobKind=JOB_NONE;
  pet.itinerary={};
  pet.sleeping=false;
  pet.sickness=SICK_NONE;
  while (pet.hasLearnOffer()) pet.declineLearn();
  mapPage=2;
  mapOpen=true;
  lastInteract=millis();
  click(155,154);
  click(233,230);
  ck(pet.itinerary.longTrip() && !pet.atWork(), "the second choice opens a long journey");
  fpToastUntil=0;
  click(98,200);
  ck(pet.itinerary.stamps.count()==1, "touch the landmark on the long trip");
  fpToastUntil=0;
  click(356,286);
  click(233,298);
  ck(pet.itinerary.mode==journey::Returning, "book the next 07:00 return");
  click(233,298);
  ck(pet.itinerary.mode==journey::Tour, "the same button cancels the booking");
  click(294,350);
  pet.itinerary.home();
  pet.saveNow();
}

static void atlasTests() {
  using namespace journey;
  State route;
  bool combinations[Terrains][18] = {};
  bool unique = true;
  for (int n=0; n<total; ++n) {
    unique &= route.arrive(Tour,D0,511,0);
    const int id = route.place;
    if (id >= total) { unique=false; break; }
    unique &= !combinations[terrain(id)][motif(id)] && route.stamps.add(id);
    combinations[terrain(id)][motif(id)] = true;
    unique &= route.valid() && route.visited.has(id);
  }
  ck(unique && route.stamps.count()==201, "all 201 distinct terrain and landmark pairs before any repeat");
  for (int r=0; r<regions; ++r) {
    State one;
    for (int i=0; i<size(r); ++i) one.arrive(Tour,D0,1<<r,81*i);
    ck(one.visited.count()==size(r) && one.visited.count(r)==size(r), "one enabled region never leaks");
  }
  State empty;
  ck(!empty.arrive(Tour,D0,0,0) && !empty.away(), "no maps without an active region");
  empty.mode=Tour; empty.place=total;
  ck(!empty.valid(), "reject an out-of-range saved location");
  Pet p;
  fresh(p);
  p.itinerary={};
  p.lastSeenEpoch = 20001*DAY + 7*3600 - 1;
  ck(p.startTour(0) && !p.atWork() && !p.startTrip(1) && !p.startJob(JOB_POST),
     "long trips leave care open but exclude jobs and short trips");
  ck(p.itinerary.place==0 && p.eggWeight(7)>p.eggWeight(4), "bay favors water eggs");
  ck(p.stampPlace() && !p.stampPlace() && !p.claimPlace(), "one stamp per site, incomplete quest");
  p.fishCatch();
  ck(p.claimPlace() && p.hasEvoItem(souvenir(0)) && !p.claimPlace(), "a catch and stamp pay the local item once");
  ck(p.itinerary.arrive(Tour,p.lastSeenEpoch,511,108) && p.stampPlace(), "another bay has its own quest");
  p.fishCatch();
  p.evoBag.counts[souvenir(0)-1] = UINT16_MAX;
  ck(!p.claimPlace() && !p.itinerary.completed.has(108), "a full stack keeps the reward claimable");
  p.evoBag.counts[souvenir(0)-1] = 1;
  ck(p.claimPlace() && p.evoBag.count(souvenir(0))==2 && !p.claimPlace(), "same item stacks across destinations");
  Pet q;
  q.begin();
  ck(q.evoBag.count(souvenir(0))==2,"two souvenirs survive a restart");
  ck(q.itinerary.longTrip() && q.itinerary.completed.has(0) && !q.claimPlace(), "restart preserves quest and stamp");
  q.lastSeenEpoch = 20001*DAY + 7*3600;
  q.finishTripIfDue();
  const auto stop = q.itinerary.place;
  q.finishTripIfDue();
  ck(stop!=108 && stop==q.itinerary.place && q.itinerary.visited.count()==3, "07:00 advances exactly one stop");
  q.lastSeenEpoch -= 60;
  q.finishTripIfDue();
  ck(q.itinerary.place==stop, "backwards clock never moves to another stop");
  q.lastSeenEpoch += 60;
  ck(q.toggleReturn() && q.toggleReturn() && q.itinerary.mode==Tour, "can undo a return request");
  q.toggleReturn();
  q.lastSeenEpoch += 3*DAY;
  q.finishTripIfDue();
  ck(!q.itinerary.away() && q.itinerary.visited.count()==3 && !q.tripTale, "offline return without phantom rewards");
  q.itinerary={};
  q.startTour(9);
  q.feedBerry(0);
  ck(q.itinerary.activity && !q.claimPlace() && q.stampPlace() && q.claimPlace(), "meal before the stamp counts");
  q.itinerary={};
  q.itinerary.arrive(Tour,D0,511,0);
  const auto &rule = EVOLUTION_RULES[EVO_OFFSETS[963]];
  q.evoAction = 0;
  ck(!q.taskReady(rule) && q.stampPlace() && q.taskReady(rule), "bay stamp meets the travel route for #963");
  q.itinerary.home();
  ck(!q.taskReady(rule), "site shortcut ends at home");
  q.itinerary={};
  for (int i=0; i<5; ++i) {
    q.itinerary.arrive(Short,D0,1,i*9);
    q.stampPlace();
  }
  ck(q.wildBalls[2]==1, "every fifth stamp adds an Ultra Ball");
  q.itinerary.home();
  q.saveNow();
  nvs().erase("journey");
  Pet old;
  old.begin();
  ck(old.itinerary.valid() && !old.itinerary.away() && !old.itinerary.visited.count(), "missing travel data starts at home");
}

int main() {
  storyTests();
  limitTests();
  awayTests();
  setup();
  pumpMs(120);
  click(233, 108 + 30);
  pumpMs(60);
  click(233, 145);
  if (pet.awaitingStarter()) { printf("FAIL: no starter\n"); return 1; }
  pumpMs(120);
  flowTests();
  tourTouchTests();
  countdownTests();
  atlasTests();
  if (bad) { printf("FAILURES: %d\n", bad); return 1; }
  printf("trip test passed\n");
  return 0;
}

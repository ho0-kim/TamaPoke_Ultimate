#include "Arduino.h"
#include "Arduino_GFX_Library.h"
#include "Preferences.h"
#include "pet.h"
#include "moves.h"
#include "party.h"
#include "i18n.h"
#include <cstdio>

uint32_t g_seed = 7;
FakeSerial Serial;
FakeESP ESP;
FakeWire Wire;
volatile int g_touchX = 0, g_touchY = 0;
volatile bool g_touchDown = false;
void FakeESP::restart() { exit(0); }
int FakeSerial::available() { return 0; }
String FakeSerial::readStringUntil(char) { return String(""); }
void setup();
void loop();
void render();
void onTap(int16_t x, int16_t y);
void rtcSetEpoch(uint32_t epoch);
extern Pet pet;
extern Arduino_Canvas *gfx;

static int bad;
static void check(bool pass, const char *message) {
  printf("%s %s\n", pass ? "PASS" : "FAIL", message);
  if (!pass) bad++;
}

static void screen(const char *name) {
  gfx->frameReady = false;
  render();
  check(gfx->frameReady, name);
}

void emuSetMillis(uint32_t ms);
void onSwipe(int dir);
static constexpr uint32_t noon = 1767225600UL + 12 * 3600;

static void raiseAt(int dex, uint8_t lvl) {
  emuSetMillis(millis() + EVOLVE_ANIM_MS + 1000);
  rtcSetEpoch(noon);
  pet.lastSeenEpoch = noon;
  pet.dbgHatchAs(dex, false);
  pet.setLevel(lvl);
  pet.fullness = pet.joy = pet.energy = pet.hygiene = 80;
  pet.careMistakes = 0;
  pet.sleeping = false;
  while (pet.hasLearnOffer()) pet.declineLearn();
}

extern bool hubOpen, mailOpen;
extern uint8_t hubPage;
void onSwipeV(int dir);
void handleTouch();

static void finger(int x, int y, bool down) {
  g_touchX = x; g_touchY = y; g_touchDown = down;
  emuFireInterrupt();
  handleTouch();
}

static void deliveryTest() {
  pet.giftDay = pet.festDay = 0;
  pet.gifts = {};
  pet.hatsOwned = 0;
  pet.foodCount[FOOD_MILK] = 0;
  pet.lastSeenEpoch = 20811UL * 86400 + 3600;
  pet.festDay = 20811;
  check(pet.deliverGifts() && pet.gifts.count == 1, "legacy automatic milk is not queued again");
  check(!pet.ownsHat(HAT_SANTA) && !pet.deliverGifts(), "pending hat has not been granted");
  pet.begin();
  check(pet.gifts.count == 1 && pet.openGift() == GIFT_CHRISTMAS && pet.ownsHat(HAT_SANTA),
        "unopened gift survives a restart");
  pet.begin();
  check(!pet.gifts.count && pet.gifts.rewards[0] == GIFT_CHRISTMAS && !pet.deliverGifts(),
        "restart retains receipt and both delivery stamps");
  pet.lastSeenEpoch += 86400;
  pet.coins = 0;
  check(pet.deliverGifts() && pet.gifts.count == 2, "Christmas and winter treat arrive together");
  check(pet.openGift() == GIFT_MILK && pet.openGift() == GIFT_COINS && pet.coins == 20,
        "duplicate hat gives coins");
  check(pet.gifts.rewards[1] == GIFT_MILK && pet.gifts.received[1] == 20812, "dated receipts newest first");
  pet.lastSeenEpoch -= 86400;
  check(!pet.deliverGifts() && !pet.openGift(), "clock rollback cannot redeliver");
  uint8_t m = 0, d = 0;
  check(pet.nextGift(m,d) == GIFT_NEWYEAR && m == 1 && d == 1, "calendar wraps at year end");
  pet.lastSeenEpoch = 0;
  check(!pet.deliverGifts() && !pet.nextGift(m,d), "no invented date without the clock");
  pet.lastSeenEpoch = 20814UL * 86400;
  pet.foodCount[FOOD_MILK] = 0;
  for (int i = 0; i <= GiftInbox::capacity; ++i) {
    check(pet.deliverGifts(), "one new daily parcel");
    pet.lastSeenEpoch += 86400;
  }
  check(pet.gifts.count == GiftInbox::capacity && pet.foodCount[FOOD_MILK] == 2,
        "nine treats and a New Year hat auto-grant the two oldest of ten");
  for (int i = 0; i < GiftInbox::capacity; ++i) check(pet.openGift() != GIFT_NONE, "collect queued gift");
  check(pet.ownsHat(HAT_PARTY) && pet.foodCount[FOOD_MILK] == GiftInbox::capacity + 1, "no loss at capacity");
}

static void screenTest() {
  raiseAt(1, 12);
  pet.giftDay = pet.festDay = 0;
  pet.gifts = {};
  pet.hatsOwned = 0;
  onTap(366,72);
  check(hubOpen && !hubPage && pet.gifts.count == 2, "coin opens original hub with both New Year gifts");
  screen("coin hub");
  finger(355, 192, true);
  finger(126, 192, true);
  finger(126, 192, false);
  check(hubOpen && hubPage == 1 && pet.gifts.count == 2, "swipe across buttons opens inbox without claiming");
  screen("inbox");
  finger(233, 165, true);
  check(pet.gifts.count == 2, "hold previews");
  finger(233, 165, false);
  onTap(233,165);
  check(pet.gifts.count == 1 && pet.ownsHat(HAT_PARTY), "release opens once and animation blocks double tap");
  screen("shake");
  emuSetMillis(millis()+500);
  screen("reveal");
  emuSetMillis(millis()+1200);
  pet.joy = 80;
  onTap(233,165);
  check(!pet.gifts.count && pet.joy == 85, "treat grants five joy");
  emuSetMillis(millis()+2000);
  for (int lang = 0; lang < LANG_COUNT; ++lang) {
    setLang((Lang)lang);
    screen("history with next gift");
    onTap(233, 161);
    onSwipe(1);
    check(!hubPage && hubOpen && !pet.gifts.count, "empty tap safe and right swipe returns");
    onTap(350,382);
    check(hubPage && hubOpen, "next arrow");
    onTap(115,382);
    check(!hubPage && hubOpen, "previous arrow");
    onTap(305,108);
    check(hubPage && hubOpen, "gift shortcut");
  }
  onSwipeV(-1);
  check(!hubOpen, "vertical swipe closes");
  onTap(366,72);
  onTap(311,340);
  check(mailOpen && !hubOpen, "mail remains accessible");
}

int main() {
  setup();
  if (pet.awaitingStarter()) pet.chooseStarter(4);
  raiseAt(1, 12);
  deliveryTest();
  screenTest();
  return bad ? 1 : 0;
}

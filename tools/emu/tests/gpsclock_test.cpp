// Build standalone with -std=c++17 -I. or via run.sh gpsclock
#include "gps_time.h"
#include "local_zone.h"
#include "clock_plan.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>

static std::string frame(std::string body) {
  unsigned check = 0;
  for (char c : body) check ^= c;
  char tail[8];
  snprintf(tail, sizeof(tail), "*%02X\r\n", check);
  return "$" + body + tail;
}

static GpsRmc parser;
static GpsFix fix;
static bool parse(const std::string &s) {
  bool ok = false;
  for (char c : s) if (parser.feed(c, fix)) ok = true;
  return ok;
}

int main() {
  const std::string good = frame("GNRMC,150001.000,A,3733.960,N,12658.680,E,0.0,0.0,311226,,,A,V");
  assert(!parse("noise$GPRMC,partial"));
  assert(!parse(good.substr(0, 31)));
  assert(parse(good.substr(31)));
  assert(fix.utc == daysFromCivil(2026, 12, 31)*86400 + 54001);
  assert(fabs(fix.lat - 37.566) < 0.0001 && fabs(fix.lon - 126.978) < 0.0001);
  int seoul = zoneAt(fix.lat, fix.lon);
  assert(seoul == zoneByName("Asia/Seoul"));
  assert(fix.utc + zoneOffset(seoul, fix.utc) == daysFromCivil(2027, 1, 1)*86400 + 1);
  assert(parser.validity() == 'A' && parser.satellites() == -1);
  const auto rmcCount = parser.count();
  const auto noFix = frame("GNGGA,083450.978,,,,,0,00,99.99,,,,,,");
  assert(!parse(noFix) && parser.satellites() == 0);
  const auto locked = frame("GPGGA,150001.00,3733.960,N,12658.680,E,1,07,1.2,0,M,0,M,,");
  assert(!parse(locked) && parser.satellites() == 7 && parser.count() == rmcCount);
  std::string corruptGga = noFix;
  corruptGga[8] ^= 1;
  assert(!parse(corruptGga) && parser.satellites() == 7);
  std::string damaged = good;
  damaged[10] ^= 1;
  assert(!parse(damaged));
  assert(!parse(frame("GNRMC,150001,V,3733.960,N,12658.680,E,,,311226,,,A")));
  assert(parser.validity() == 'V');
  assert(!parse(frame("GPRMC,150001,A,3733.960,N,12658.680,E,,,310226,,,A")));
  assert(!parse(frame("GPRMC,150001,A,3733.960,N,12658.680,E,,,311226,,,S")));
  assert(!parse(frame("GNRMC,150001,A,3760.000,N,12658.680,E,,,311226,,,A")));
  assert(!parse(frame("GNRMC,246001,A,3733.960,N,12658.680,E,,,311226,,,A")));
  assert(!parse(frame("GNRMC,000000,A,,,,,,,311226,,,A")));
  assert(parse(frame("GPRMC,235959,A,3351.000,S,15112.000,E,,,290228,,,A")));
  assert(fix.lat < 0 && zoneAt(fix.lat,fix.lon) == zoneByName("Australia/Sydney"));
  puts("PASS GPS RMC parsing, validity, UTC and local year rollover");

  FixStream stream;
  auto receive = [&](const std::string &msg, uint32_t at) {
    bool valid = false;
    for (char c : msg) if (stream.feed(c, at, fix)) valid = true;
    return valid;
  };
  assert(!receive(frame("GNRMC,150000,V,,,,,,,311226,,,N"), 0));
  assert(stream.parser.count() == 1);
  assert(!receive(good, 1000));
  assert(!receive(good, 2000));  // repeated time
  assert(!receive(frame("GNRMC,150002,A,3733.960,N,12658.680,E,,,311226,,,A"), 2050));
  assert(receive(frame("GNRMC,150003,A,3733.960,N,12658.680,E,,,311226,,,A"), 3050));
  assert(fix.utc == daysFromCivil(2026,12,31)*86400 + 54003);
  puts("PASS receiver without a fix, stale bursts and fresh consecutive fixes");

  uint32_t spring = daysFromCivil(2026,3,8)*86400 + 7*3600;
  int ny = zoneAt(40.7128, -74.0060);
  assert(zoneOffset(ny, spring-1) == -5*3600 && zoneOffset(ny, spring) == -4*3600);
  assert(zoneOffset(zoneAt(27.717, 85.324), spring) == 20700);
  assert(zoneOffset(zoneAt(28.62, 77.2), spring) == 19800);
  assert(zoneOffset(zoneAt(37.56,126.98), spring) == 32400);
  assert(zoneAt(91,0) == -1 && zoneAt(0,-181) == -1);
  for (int lat=-90; lat<=90; lat++) for (int lon=-180; lon<=180; lon++) {
    int zone = zoneAt(lat, lon);
    assert(zone >= 0 && zone < (int)(sizeof(tzdata::names)/sizeof(*tzdata::names)));
  }
  puts("PASS offline zones, fractional UTC offsets, DST switch and world grid");

  ClockDay date;
  uint32_t midnight = daysFromCivil(2027,1,1) * 86400;
  date.reset(midnight-1);
  assert(!date.observe(midnight-1) && !date.observe(0));
  assert(date.observe(midnight+1) && !date.observe(midnight+5));
  date.reset(midnight-1);
  assert(!date.observe(midnight));  // correction moved us back over midnight
  assert(date.observe(midnight+86400));
  date.reset(spring);
  assert(!date.observe(spring+1));
  assert(ClockDay::pollMs(86390) <= 1000);
  ClockPlan plan;
  plan.request();
  assert(plan.phase == ClockPhase::Start);
  plan.phase = ClockPhase::GPS;
  plan.gpsDone(true, true);
  assert(!plan.networkDone(true) && !strcmp(plan.source, "gps"));
  plan.phase = ClockPhase::GPS;
  plan.gpsDone(false, false);
  assert(plan.phase == ClockPhase::Idle && !strcmp(plan.source,"rtc"));
  plan.phase = ClockPhase::GPS;
  plan.gpsDone(false, true);
  assert(plan.phase == ClockPhase::NeedNetwork);
  plan.phase = ClockPhase::Network;
  assert(plan.networkDone(true) && !strcmp(plan.source,"ntp"));
  plan.phase = ClockPhase::Network;
  assert(!plan.networkDone(false) && !strcmp(plan.source,"rtc"));
  plan.phase = ClockPhase::Network;
  plan.manual();
  assert(!plan.networkDone(true) && !strcmp(plan.source,"manual"));
  puts("PASS midnight once, GPS priority, NTP fallback, RTC and manual protection");
}

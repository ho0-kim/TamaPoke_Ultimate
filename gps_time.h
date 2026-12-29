#pragma once
#include <string.h>
#include "clockdate.h"

struct GpsFix {
  uint32_t utc;
  double lat, lon;
};

// LC76G emits RMC with the date, UTC and position from the same fix.
// Ignore incomplete, void, simulated or corrupt sentences, including after an I2C gap.
class GpsRmc {
  char line[112];
  unsigned used = 0;
  unsigned rmc = 0;
  int usedSats = -1;
  char status = '-';

  static int digits(const char *p, int n) {
    int v = 0;
    while (n--) {
      if (*p < '0' || *p > '9') return -1;
      v = v * 10 + (*p++ - '0');
    }
    return v;
  }

  static bool fraction(const char *s, double &value) {
    value = 0;
    if (!*s) return true;
    if (*s++ != '.' || !*s) return false;
    double k = 0.1;
    for (; *s; ++s, k *= 0.1) {
      if (*s < '0' || *s > '9') return false;
      value += (*s - '0') * k;
    }
    return true;
  }

  static bool coordinate(const char *s, const char *dir, bool lat, double &out) {
    int n = lat ? 2 : 3;
    if (strlen(s) < (size_t)n + 2 || strlen(dir) != 1) return false;
    int d = digits(s, n), m = digits(s + n, 2);
    double f;
    if (d < 0 || m < 0 || m >= 60 || !fraction(s + n + 2, f)) return false;
    out = d + (m + f) / 60.0;
    if (out > (lat ? 90 : 180)) return false;
    if (*dir == (lat ? 'S' : 'W')) out = -out;
    else if (*dir != (lat ? 'N' : 'E')) return false;
    return true;
  }

  bool parse(GpsFix &result) {
    if (used < 10 || line[used - 3] != '*') return false;
    bool gga = !memcmp(line + 3, "GGA,", 4);
    if (!gga && memcmp(line + 3, "RMC,", 4)) return false;
    unsigned check = 0;
    for (unsigned i = 1; i < used - 3; ++i) check ^= (uint8_t)line[i];
    const char hex[] = "0123456789ABCDEF";
    if (line[used - 2] != hex[check >> 4] || line[used - 1] != hex[check & 15]) return false;
    line[used - 3] = 0;
    char *f[14] = {line};
    unsigned count = 1;
    for (char *p = line; *p && count < 14; ++p) {
      if (*p == ',') { *p = 0; f[count++] = p + 1; }
    }
    // GGA is diagnostic only. It has neither a date nor a guarantee of a valid fix.
    if (gga) {
      if (count >= 8 && strlen(f[7]) >= 1 && strlen(f[7]) <= 2)
        usedSats = digits(f[7], strlen(f[7]));
      return false;
    }
    if (count < 10) return false;
    ++rmc;
    status = !strcmp(f[2], "A") ? 'A' : !strcmp(f[2], "V") ? 'V' : '-';
    if (strcmp(f[2], "A") || strlen(f[1]) < 6 || strlen(f[9]) != 6) return false;
    if (count > 12 && *f[12] && !strchr("ADFRP", *f[12])) return false;
    int h = digits(f[1], 2), m = digits(f[1]+2, 2), s = digits(f[1]+4, 2);
    int day = digits(f[9], 2), month = digits(f[9]+2, 2), year = 2000 + digits(f[9]+4, 2);
    double subsecond;
    if (h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59 ||
        !fraction(f[1]+6, subsecond) || year < DATE_YEAR_MIN || year > DATE_YEAR_MAX ||
        month < 1 || month > 12 || day < 1 || day > daysInMonth(year, month)) return false;
    GpsFix fix;
    if (!coordinate(f[3], f[4], true, fix.lat) || !coordinate(f[5], f[6], false, fix.lon)) return false;
    fix.utc = daysFromCivil(year, month, day) * 86400UL + h * 3600 + m * 60 + s;
    result = fix;
    return true;
  }

public:
  unsigned count() const { return rmc; }
  int satellites() const { return usedSats; }
  char validity() const { return status; }
  bool feed(char c, GpsFix &fix) {
    if (c == '$') used = 0;
    else if (!used) return false;
    if (c == '\r' || c == '\n') {
      bool ok = parse(fix);
      used = 0;
      return ok;
    }
    if (used == sizeof(line) || c < ' ' || c > '~') used = 0;
    else line[used++] = c;
    return false;
  }
};

struct FixStream {
  GpsRmc parser;
  uint32_t previousUtc = 0, previousAt = 0;

  // Require two advancing fixes received about one second apart.
  bool feed(char c, uint32_t now, GpsFix &fix) {
    GpsFix sample;
    if (!parser.feed(c, sample)) return false;
    bool fresh = previousUtc && sample.utc == previousUtc + 1 &&
                 now - previousAt >= 500 && now - previousAt <= 1600;
    previousUtc = sample.utc;
    previousAt = now;
    if (fresh) fix = sample;
    return fresh;
  }
};

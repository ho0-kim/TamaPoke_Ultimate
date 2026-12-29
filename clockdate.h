#pragma once
#include <stdint.h>
#include <stdio.h>

// The stored preference changes the display order, never the civil date.
enum DateOrder : uint8_t { DATE_DMY, DATE_MDY, DATE_YMD, DATE_ORDER_COUNT };

static inline uint8_t dateField(uint8_t order, int column) {
  // Field numbers match dateStep below.
  static const uint8_t fields[DATE_ORDER_COUNT][3] = {
    {0, 1, 2}, {1, 0, 2}, {2, 1, 0}
  };
  return fields[order][column];
}

static inline void shortDate(char *out, size_t n, uint8_t order, int month, int day) {
  bool dayFirst = order == DATE_DMY;
  snprintf(out, n, "%02d/%02d", dayFirst ? day : month, dayFirst ? month : day);
}

#define DATE_YEAR_MIN 2025
#define DATE_YEAR_MAX 2099

static inline int daysInMonth(int y, int m) {
  static const uint8_t len[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  if (m == 2 && y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) return 29;
  return len[m - 1];
}

// Howard Hinnant's days_from_civil: days since 1970-01-01
static inline uint32_t daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const int era = y / 400;
  const int yoe = y - era * 400;
  const int doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (uint32_t)(era * 146097 + doe - 719468);
}

// One press of - or + (dir) on a field: 0 day, 1 month, 2 year. Each wraps around on its
// own, and the day is pulled back when the month it lands in is shorter.
static inline void dateStep(int &y, int &m, int &d, int field, int dir) {
  if (field == 0) {
    const int n = daysInMonth(y, m);
    d = (d - 1 + dir + n) % n + 1;
    return;
  }
  if (field == 1) m = (m - 1 + dir + 12) % 12 + 1;
  else {
    y += dir;
    if (y > DATE_YEAR_MAX) y = DATE_YEAR_MIN;
    if (y < DATE_YEAR_MIN) y = DATE_YEAR_MAX;
  }
  if (d > daysInMonth(y, m)) d = daysInMonth(y, m);
}

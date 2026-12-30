#include "weather.h"
#include "weather_places.h"
#include <math.h>
#include <initializer_list>
#include <string.h>
#include <stdlib.h>

static WeatherNow gWx;
static uint32_t gWxAt = 0;
static bool gWxHave = false;
static bool gNySnow = true;

// What to draw from what the model says: falling weather needs something falling,
// and grey skies need clouds. Without those fields (an older reply) the code stands.
uint8_t wxHonest(uint8_t kind, bool hasPrecip, uint16_t precip10, bool hasCloud, uint8_t cloud) {
  if (hasPrecip && precip10 < WX_MIN_PRECIP10 && (kind == WX_RAIN || kind == WX_SNOW || kind == WX_STORM))
    kind = WX_CLOUDY;
  if (hasCloud && kind == WX_CLOUDY && cloud < WX_MIN_CLOUD) kind = WX_CLEAR;
  return kind;
}

// WMO 4677 codes as Open-Meteo reports them
uint8_t wmoKind(int code) {
  if (code < 0) return WX_NONE;
  if (code <= 1) return WX_CLEAR;
  if (code <= 3) return WX_CLOUDY;
  if (code == 45 || code == 48) return WX_FOG;
  if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) return WX_RAIN;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return WX_SNOW;
  if (code >= 95 && code <= 99) return WX_STORM;
  return WX_CLOUDY;
}

// Read only the shallow objects and parallel arrays returned by the two APIs.
// Keep ranges within their enclosing object, particularly for multi-city replies.
namespace {
struct Json {
  const char *p = nullptr, *end = nullptr;
  void space() { while (p && p < end && (unsigned char)*p <= 32) ++p; }
  bool eat(char c) { space(); if (!p || p == end || *p != c) return false; ++p; return true; }
  Json take() {
    space();
    if (!p || p == end) return {};
    const char *start = p;
    int depth = 0;
    bool quote = false;
    while (p < end) {
      char c = *p;
      if (quote && c == '\\') { if (++p == end) return {}; }
      else if (c == '"') quote = !quote;
      else if (!quote) {
        if (c == '{' || c == '[') ++depth;
        else if (c == '}' || c == ']') { if (!depth) break; --depth; }
        else if (!depth && (c == ',' || c == ':' || c <= ' ')) break;
      }
      ++p;
      if (!quote && !depth && (*start == '"' || *start == '{' || *start == '[')) break;
    }
    if (quote || depth || p == start) return {};
    return {start, p};
  }
  Json field(const char *name) const {
    Json obj = *this;
    if (!obj.eat('{')) return {};
    do {
      Json key = obj.take();
      if (!key.p || *key.p != '"' || !obj.eat(':')) break;
      Json val = obj.take();
      if (!val.p) break;
      if (key.end - key.p == (int)strlen(name) + 2 && !memcmp(key.p + 1, name, strlen(name))) return val;
    } while (obj.eat(','));
    return {};
  }
  Json item(int i) const {
    Json a = *this;
    if (!a.eat('[')) return {};
    while (i-- > 0) { if (!a.take().p || !a.eat(',')) return {}; }
    return a.take();
  }
  double number(double missing = -999) const {
    if (!p || (*p != '-' && (*p < '0' || *p > '9'))) return missing;
    char *e;
    double v = strtod(p, &e);
    return e == end && isfinite(v) ? v : missing;
  }
  bool stamp(char *out, bool date = false) const {
    if (!p || *p != '"' || end-p < (date ? 12 : 18)) return false;
    const char *s = p + (date ? 6 : 12);
    for (int i : {0,1,3,4}) if (s[i] < '0' || s[i] > '9') return false;
    if (s[2] != (date ? '-' : ':')) return false;
    memcpy(out, s, 5); out[5] = 0;
    if (date) out[2] = '/';
    return true;
  }
};

Json document(const char *s) {
  if (!s) return {};
  Json text{s, s + strlen(s)};
  Json root = text.take();
  text.space();
  return text.p == text.end ? root : Json{};
}
int8_t degrees(double v) { return v < -100 || v > 80 ? WX_UNKNOWN : (int8_t)lround(v); }
uint8_t periods(Json block, WxPeriod *out, uint8_t cap, bool daily) {
  Json times = block.field("time"), codes = block.field("weather_code");
  Json hi = block.field(daily ? "temperature_2m_max" : "temperature_2m");
  Json lo = block.field("temperature_2m_min");
  Json chance = block.field(daily ? "precipitation_probability_max" : "precipitation_probability");
  uint8_t n = 0;
  for (int i = 0; i < cap; ++i) {
    WxPeriod row;
    if (!times.item(i).stamp(row.label, daily)) break;
    row.temp = degrees(hi.item(i).number());
    if (daily) row.low = degrees(lo.item(i).number());
    double c = codes.item(i).number(), prob = chance.item(i).number();
    if (c >= 0 && c <= 99) row.kind = wmoKind((int)c);
    if (prob >= 0 && prob <= 100) row.chance = (int8_t)prob;
    out[n++] = row;
  }
  return n;
}
uint8_t condition(Json current, int code) {
  double rain = current.field("precipitation").number(), clouds = current.field("cloud_cover").number();
  return wxHonest(wmoDrizzle(code) ? WX_CLOUDY : wmoKind(code),
                  rain >= 0 && rain < 5000, rain >= 0 && rain < 5000 ? lround(rain*10) : 0,
                  clouds >= 0 && clouds <= 100, clouds >= 0 && clouds <= 100 ? (int)clouds : 0);
}
}

bool parseOpenMeteo(const char *body, WeatherNow &out) {
  Json root = document(body);
  if (!root.p) return false;
  Json local = *root.p == '[' ? root.item(0) : root;
  Json cur = local.field("current");
  WeatherNow w;
  w.tempC = degrees(cur.field("temperature_2m").number());
  double code = cur.field("weather_code").number();
  if (w.tempC == WX_UNKNOWN || code < 0 || code > 99) return false;
  w.rawCode = (int)code;
  w.kind = condition(cur, w.rawCode);
  cur.field("time").stamp(w.updated);
  w.feels = degrees(cur.field("apparent_temperature").number());
  double hum = cur.field("relative_humidity_2m").number(), wind = cur.field("wind_speed_10m").number();
  if (hum >= 0 && hum <= 100) w.humidity = (int8_t)hum;
  if (wind >= 0 && wind <= 200) w.wind10 = lround(wind*10);
  double rain = cur.field("precipitation").number(), clouds = cur.field("cloud_cover").number();
  if (rain >= 0 && rain < 5000) w.precip10 = lround(rain*10);
  if (clouds >= 0 && clouds <= 100) w.cloud = clouds;
  double off = local.field("utc_offset_seconds").number(-99999);
  if (off >= -50400 && off <= 50400) { w.hasOffset = true; w.utcOffset = (int32_t)off; }
  w.hours = periods(local.field("hourly"), w.hourly, WX_HOURS, false);
  w.days = periods(local.field("daily"), w.daily, WX_DAYS, true);
  Json ny = root.item(1).field("current");
  double nc = ny.field("weather_code").number();
  if (nc >= 0 && nc <= 99) w.nyKind = condition(ny, (int)nc);
  out = w;
  return true;
}

WxPlace wxPlace(double lat, double lon, WxSource source) {
  if (!(lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180)) return {};
  return {(int16_t)lround(lat*100), (int16_t)lround(lon*100), source};
}

bool parseIpPlace(const char *body, WxPlace &out) {
  Json root = document(body);
  Json ok = root.field("success");
  if (!ok.p || ok.end-ok.p != 4 || memcmp(ok.p, "true", 4)) return false;
  out = wxPlace(root.field("latitude").number(), root.field("longitude").number(), WX_IP);
  return out.source == WX_IP;
}

WxPlace wxChoose(WxPlace gps, uint32_t fixedUtc, uint32_t nowUtc, WxPlace ip, WxPlace browser) {
  if (gps.source == WX_GPS) return gps;
  if (gps.source == WX_RECENT && fixedUtc && nowUtc >= fixedUtc && nowUtc - fixedUtc <= 6*3600) return gps;
  return ip.source == WX_IP ? ip : browser;
}

const char *weatherCity(WxPlace place, CityLanguage language) {
  if (place.source == WX_NO_PLACE) return "";
  const WxCity *best = nullptr;
  float scale = cosf(place.lat * 0.000174532925f);
  float limit = 65 * 65;  // about 72 km, never imply the nearest city is an exact address
  for (const auto &c : cities) {
    int dy = c.lat - place.lat;
    if (dy < -65) continue;
    if (dy > 65) break;
    int d = abs(c.lon - place.lon);
    float dx = (d > 18000 ? 36000 - d : d) * scale;
    float dist = dy*dy + dx*dx;
    if (dist < limit) { best = &c; limit = dist; }
  }
  if (!best) return "";
  if (language == CityLanguage::Japanese) return cityNames + best->japanese;
  return cityNames + (language == CityLanguage::Korean ? best->korean : best->name);
}

void weatherSet(const WeatherNow &w, uint32_t atMs) { gWx = w; gWxAt = atMs; gWxHave = true; }
const WeatherNow &weatherLast() { return gWx; }
void weatherClear() { gWxHave = false; gWx = {}; }
bool weatherFresh(uint32_t nowMs) { return gWxHave && nowMs - gWxAt <= WEATHER_FRESH_MS; }
uint8_t weatherShown(uint32_t nowMs) {
  if (!weatherFresh(nowMs)) return WX_NONE;
  // anything really happening here wins; only a plain day borrows New York's snow
  if (gNySnow && gWx.nyKind == WX_SNOW && (gWx.kind == WX_CLEAR || gWx.kind == WX_CLOUDY)) return WX_SNOW_NY;
  return gWx.kind;
}
void weatherSetNySnow(bool on) { gNySnow = on; }
bool weatherNySnow() { return gNySnow; }

bool ssidSameIgnoringCase(const char *a, const char *b) {
  if (!a || !b) return false;
  for (; *a && *b; a++, b++) {
    char x = *a, y = *b;
    if (x >= 'A' && x <= 'Z') x += 32;
    if (y >= 'A' && y <= 'Z') y += 32;
    if (x != y) return false;
  }
  return *a == *b;
}

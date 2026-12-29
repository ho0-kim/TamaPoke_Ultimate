#include "wifisync.h"
#include "weather.h"
#include "weather_roots.h"
#include <sys/time.h>
#include "clock_plan.h"
#include "gps.h"
#include "local_zone.h"
#include <atomic>
#include <esp_sntp.h>
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Preferences.h>
#include <time.h>

#include "net_manager.h"
#include "net_portal.h"

static int16_t gTzMin = 0;
static bool gTzSet = false;
static float gLat = 0, gLon = 0;
static bool gHasPlace = false, weatherEnabled = false;

static volatile uint8_t gState = WIFI_ST_NONE;
static std::atomic<bool> gBusy{false};

static uint32_t gLastSync = 0;

static ClockPlan plan;
static int lastZone = -1;
static uint32_t pendingLocal = 0;
static bool fetchClock = false;
static int requestZone=-1;
static int16_t requestOffset;
static bool useOffset;
static std::atomic<bool> ntpReply{false};
// The loop consumes these results only after the worker releases gBusy.
static uint32_t networkLocal = 0, networkAt = 0;
static bool gWxReady = false;
static WeatherNow gWxNew;

// What went wrong last time, for STATS: which step stopped, the reason the access
// point gave for dropping us, the signal, and the weather request's HTTP code.
enum : uint8_t { DG_NONE = 0, DG_JOIN, DG_NTP, DG_NO_TZ, DG_OK };
static volatile uint8_t gDiagStep = DG_NONE;
static volatile uint16_t gDiagReason = 0;
static volatile int8_t gDiagRssi = 0;
static volatile int16_t gDiagHttp = 0;
static bool gEventsOn = false;

// Only coarse coordinates leave the device. The weather task owns one snapshot;
// a settings change invalidates it without exposing any later location.
static std::atomic<uint32_t> locationVersion{0};
static uint32_t requestedVersion = 0;
static WxPlace requestGps, requestBrowser;
static uint32_t requestUtc = 0;
static bool requestWeather = false, requestSnow = false;
static bool weatherGps = false, gpsChecked = false;
static WxPlace lastGps;
static uint32_t lastGpsUtc = 0;

static bool getWeatherData(const char *url, String &body) {
  if (requestedVersion != locationVersion.load()) return false;
  WiFiClientSecure tls;
  tls.setCACert(weatherRoots);
  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(tls, url)) return false;
  int code = http.GET();
  gDiagHttp = code;
  if (code == 200 && http.getSize() <= 16384) body = http.getString();
  http.end();
  return code == 200 && body.length() && body.length() <= 16384;
}

static bool downloadWeather() {
  time_t now = time(nullptr);
  WxPlace place = wxChoose(requestGps, requestUtc, now, {}, {});
  if (place.source == WX_NO_PLACE) {
    String ip;
    if (getWeatherData("https://ipwho.is/?fields=success,latitude,longitude", ip)) parseIpPlace(ip.c_str(), place);
    place = wxChoose(requestGps, requestUtc, now, place, requestBrowser);
  }
  if (!place.source) return false;
  char url[512];
  int n = snprintf(url, sizeof(url),
    "https://api.open-meteo.com/v1/forecast?latitude=%.2f%s&longitude=%.2f%s"
    "&current=temperature_2m,apparent_temperature,relative_humidity_2m,wind_speed_10m,weather_code,precipitation,cloud_cover"
    "&hourly=temperature_2m,weather_code,precipitation_probability&forecast_hours=12"
    "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
    "&forecast_days=7&wind_speed_unit=ms&timezone=auto",
    place.lat / 100.0, requestSnow ? "," NY_LAT : "", place.lon / 100.0, requestSnow ? "," NY_LON : "");
  String body;
  if (n < 0 || n >= (int)sizeof(url) || !getWeatherData(url, body) ||
      !parseOpenMeteo(body.c_str(), gWxNew)) return false;
  gWxNew.place = place;
  if (gWxNew.hasOffset) {
    unsigned minutes = ((uint32_t)time(nullptr) + gWxNew.utcOffset) % 86400 / 60;
    snprintf(gWxNew.updated, sizeof(gWxNew.updated), "%02u:%02u", minutes / 60, minutes % 60);
  }
  return true;
}

static void rememberWeatherGps(const GpsFix &fix) {
  // TLS needs UTC too, even when the GPS-first clock plan bypasses NTP.
  timeval tv = {(time_t)fix.utc, 0};
  settimeofday(&tv, nullptr);
  if (!weatherEnabled) return;
  WxPlace coarse = wxPlace(fix.lat, fix.lon, WX_GPS);
  if (!coarse.source) return;
  lastGps = coarse;
  lastGpsUtc = fix.utc;
  Preferences p;
  if (p.begin("wifi", false)) {
    p.putShort("wxLat", coarse.lat);
    p.putShort("wxLon", coarse.lon);
    p.putUInt("wxUtc", fix.utc);
    p.end();
  }
}

static void load() {
  Preferences p;
  p.begin("wifi", true);
  gTzSet = p.isKey("tz");
  gTzMin = p.getShort("tz", 0);
  gHasPlace = p.isKey("lat") && p.isKey("lon");
  weatherEnabled = p.getBool("wx", gHasPlace);  // existing GEO users opted in
  lastGpsUtc = weatherEnabled ? p.getUInt("wxUtc", 0) : 0;
  lastGps = {p.getShort("wxLat", 0), p.getShort("wxLon", 0), lastGpsUtc ? WX_RECENT : WX_NO_PLACE};
  gLat = p.getFloat("lat", 0);
  gLon = p.getFloat("lon", 0);
  weatherSetNySnow(p.getBool("nys", true));
  p.end();
  gState = wifiNetwork()[0] ? WIFI_ST_IDLE : WIFI_ST_NONE;
}

void wifiBegin() {
  WiFi.persistent(false);
  networks::net.begin();
  load();
  Preferences p;
  if (p.begin("gpsclock", true)) {
    lastZone = zoneByName(p.getString("zone", "").c_str());
    p.end();
  }
  plan.request();
  if (!gEventsOn) {
    gEventsOn = true;
    WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
      gDiagReason = info.wifi_sta_disconnected.reason;
    }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  }
}

using namespace networks;
static uint32_t stepCount, localEpoch, atFixSteps, gpsAfter;
static int batteryPct=-1;
static bool powered=true, saverMode, forceWeather, movedAp;
static int failures, gpsFailures;
static std::atomic<bool> running{false};
static Job active;
static struct Report {
  Access seen[visible], match[capacity], connected;
  History history[capacity];
  uint8_t count;
  Result outcome;
  int chosen;
  uint32_t scans, joins, elapsed;
  bool moved;
} report;

void wifiContext(int battery,bool usb,bool saver,uint32_t steps,uint32_t epoch) {
  batteryPct=battery; powered=usb; saverMode=saver;
  stepCount=steps; localEpoch=epoch;
}

static void scanRadio() {
  report.scans++;
  int n=WiFi.scanNetworks(false,false,false,220);
  for (int i=0;i<n;i++) {
    Access ap{};
    String name=WiFi.SSID(i);
    if (!name.length() || name.length()>32 || !clean(name.c_str())) continue;
    strcpy(ap.name,name.c_str());
    ap.signal=WiFi.RSSI(i);
    ap.channel=WiFi.channel(i);
    ap.open=WiFi.encryptionType(i)==WIFI_AUTH_OPEN;
    memcpy(ap.mac,WiFi.BSSID(i),6);
    int index=net.book.find(ap.name);
    if (index>=0 && ap.open==!net.book.items[index].key[0]) {
      Access &best=report.match[index];
      if (!best.channel || best.signal<ap.signal) best=ap;
    }
    int j=0;
    while (j<report.count && strcmp(report.seen[j].name,ap.name)) j++;
    if (j==report.count && j<visible) report.seen[report.count++]=ap;
  }
  WiFi.scanDelete();
  report.outcome=n<0?Failed:Success;
}

static bool internetReachable() {
  WiFiClient probe;
  bool ok=probe.connect("api.open-meteo.com",443,2600);
  probe.stop();
  return ok;
}

static Result syncOnline() {
  bool ok=false;
  if (fetchClock || (requestWeather && time(nullptr)<1735689600)) {
    gDiagStep=DG_NTP;
    ntpReply=false;
    esp_sntp_set_time_sync_notification_cb([](struct timeval *) { ntpReply=true; });
    configTime(0,0,"pool.ntp.org","time.google.com");
    uint32_t t0=millis();
    while (!ntpReply && millis()-t0<10000) delay(100);
    esp_sntp_stop();
    esp_sntp_set_time_sync_notification_cb(nullptr);
    time_t utc=time(nullptr);
    if (fetchClock && ntpReply && utc>=1735689600 && utc<4102444800LL) {
      int zone=requestZone;
      if (zone>=0 || useOffset) {
        int32_t off=zone>=0?zoneOffset(zone,utc):requestOffset*60;
        networkLocal=(uint32_t)(utc+off);
        networkAt=millis();
        ok=true;
      } else gDiagStep=DG_NO_TZ;
    }
  }
  if (requestWeather) gWxReady=downloadWeather();
  if (ok || gWxReady) {
    gDiagStep=DG_OK;
    return (!fetchClock || ok) && (!requestWeather || gWxReady)?Success:Failed;
  }
  if (gDiagStep==DG_NO_TZ || gDiagHttp>=400) return Failed;
  return Offline;
}

static Result joinNetwork(int index,const Access *ap,uint32_t waitMs) {
  const Profile &p=(active==Trial?net.pending:net.book).items[index];
  WiFi.disconnect(false,false);
  delay(60);
  gDiagReason=0;
  report.joins++;
  WiFi.begin(p.name,p.key[0]?p.key:nullptr,ap?ap->channel:0,ap?ap->mac:nullptr);
  uint32_t t0=millis();
  while (WiFi.status()!=WL_CONNECTED && millis()-t0<waitMs) {
    if (gDiagReason==202 || gDiagReason==15 || gDiagReason==204 || gDiagReason==201) break;
    delay(100);
  }
  if (WiFi.status()!=WL_CONNECTED)
    return gDiagReason==202 || gDiagReason==15 || gDiagReason==204 ? Auth : Absent;
  Access &info=report.connected;
  strcpy(info.name,p.name);
  info.channel=WiFi.channel();
  info.signal=WiFi.RSSI();
  gDiagRssi=info.signal;
  if (WiFi.BSSID()) memcpy(info.mac,WiFi.BSSID(),6);
  report.moved=net.cached.channel && (strcmp(net.cached.name,p.name) || memcmp(net.cached.mac,info.mac,6));
  if (report.moved && requestGps.source==WX_RECENT) requestGps={};
  Result status=active==Sync?syncOnline():(internetReachable()?Success:Offline);
  if (status==Success || status==Failed) report.chosen=index;
  return status;
}

static void connectBest(uint32_t start) {
  int quick=fastIndex(net.book,net.cached,report.history,start);
  if (quick>=0) {
    Access hint{};
    hint.channel=net.cached.channel;
    memcpy(hint.mac,net.cached.mac,6);
    report.outcome=joinNetwork(quick,&hint,3500);
    if (report.chosen>=0) return;
  }
  WiFi.disconnect(false,false);
  delay(80);
  scanRadio();
  bool tried[capacity]{};
  report.outcome=Absent;
  for (int attempt=0;attempt<3;attempt++) {
    int best=-1, high=-10000;
    for (int i=0;i<net.book.count;i++) {
      const Profile &p=net.book.items[i];
      const Access &ap=report.match[i];
      if (tried[i] || (!ap.channel && !(p.flags&Hidden))) continue;
      int rank=score(p,i,report.history[i],ap.channel?ap.signal:-80,millis());
      if (rank>high) { high=rank; best=i; }
    }
    uint32_t elapsed=millis()-start;
    if (best<0 || elapsed>=20000) break;
    tried[best]=true;
    const Access &ap=report.match[best];
    uint32_t budget=20000-elapsed;
    report.outcome=joinNetwork(best,ap.channel?&ap:nullptr,budget<7000?budget:7000);
    if (report.chosen>=0) return;
    report.history[best].fail(report.outcome,millis());
    WiFi.disconnect(false,false);
  }
}

static void syncTask(void *) {
  uint32_t started=millis();
  gDiagStep=DG_JOIN; gDiagReason=0; gDiagRssi=0; gDiagHttp=0;
  WiFi.mode(net.portal?WIFI_AP_STA:WIFI_STA);
  WiFi.setAutoReconnect(false);
  if (active==Scan) scanRadio();
  else if (active==Sync) connectBest(started);
  else {
    report.outcome=joinNetwork(net.target,nullptr,12000);
    if (active==Test && report.outcome!=Success) report.history[net.target].fail(report.outcome,millis());
  }
  WiFi.disconnect(false,true);
  if (!net.portal) WiFi.mode(WIFI_OFF);
  report.elapsed=millis()-started;
  running=false;
  vTaskDelete(nullptr);
}

static void launch(Job task) {
  active=task;
  memset(&report,0,sizeof(report));
  report.chosen=-1;
  memcpy(report.history,net.history,sizeof(net.history));
  gBusy=true;
  net.radio=true;
  gState=WIFI_ST_BUSY;
  running=true;
  if (xTaskCreate(syncTask,"wifisync",12288,nullptr,1,nullptr)!=pdPASS) {
    report.outcome=Failed;
    running=false;
  }
}

static uint32_t lastAttempt=0;
static void finishJob(uint32_t now) {
  net.radio=false;
  gBusy=false;
  net.scans+=report.scans;
  net.joins+=report.joins;
  net.radioMs+=report.elapsed;
  if (active==Scan) {
    net.found=report.count;
    memcpy(net.nearby,report.seen,sizeof(net.nearby));
  }
  memcpy(net.history,report.history,sizeof(net.history));
  Result r=net.finish(report.outcome);
  if (active==Trial && net.portal && r==Saved) net.portalUntil=now+5000;
  if (report.chosen>=0 && (active!=Trial || r==Saved)) {
    const Access &ap=report.connected;
    strcpy(net.lastName,ap.name);
    net.rssi=ap.signal;
    History &h=net.history[report.chosen];
    h={};
    h.last=localEpoch;
    if (report.moved || !net.cached.channel || net.cached.channel!=ap.channel) {
      if (report.moved && requestGps.source!=WX_GPS) {
        movedAp=true;
        lastGps={};
        lastGpsUtc=0;
      }
      strcpy(net.cached.name,ap.name);
      net.cached.channel=ap.channel;
      memcpy(net.cached.mac,ap.mac,6);
      Preferences p;
      if (p.begin("wifi",false)) { p.putBytes("recent",&net.cached,sizeof(net.cached)); p.end(); }
    }
  }
  gState=r==Success || r==Saved?WIFI_ST_OK:WIFI_ST_FAIL;
  if (active==Sync) {
    if (r==Success) { failures=0; net.lastSync=localEpoch; }
    else if (failures<5) failures++;
    lastAttempt=now;
    if (gWxReady && requestedVersion==locationVersion.load() && weatherEnabled) weatherSet(gWxNew,now);
    gWxReady=false;
    if (plan.networkDone(networkLocal!=0)) {
      pendingLocal=networkLocal+(now-networkAt)/1000;
      gLastSync=net.lastSync=pendingLocal;
    }
  }
  active=None;
}

static void checkWeatherGps(uint32_t nowMs) {
  gpsChecked=true;
  if (gpsStatus()==GpsStatus::Fixed) {
    rememberWeatherGps(gpsResult(nowMs));
    atFixSteps=stepCount;
    gpsAfter=nowMs+30*minute;
    gpsFailures=0;
    movedAp=false;
  } else {
    if (gpsFailures<5) gpsFailures++;
    gpsAfter=nowMs+retryDelay(gpsFailures);
  }
}

void wifiTick(uint32_t nowMs,bool radioBusy) {
  net.locked=radioBusy;
  if (net.portal && (int32_t)(nowMs-net.portalUntil)>=0) net.stop=true;
  if (gBusy && !running) finishJob(nowMs);
  if (net.portal) portalTick(nowMs);
  if (gBusy || radioBusy) return;
  if (net.job!=None) { launch(net.job); return; }
  if (net.portal) return;
  static unsigned previous=0;
  if (previous!=net.revision) {
    previous=net.revision;
    failures=0;
  }
  if (weatherGps && !gpsRunning()) {
    weatherGps=false;
    checkWeatherGps(nowMs);
  }
  if (plan.phase==ClockPhase::Start && !gpsRunning()) {
    gpsStart();
    plan.phase=ClockPhase::GPS;
  }
  if (gpsRunning()) return;
  bool configured=!net.book.off && net.book.count;
  if (plan.phase==ClockPhase::GPS) {
    checkWeatherGps(nowMs);
    if (gpsStatus()==GpsStatus::Fixed) {
      GpsFix fix=gpsResult(millis());
      int zone=zoneAt(fix.lat,fix.lon);
      if (zone>=0) {
        pendingLocal=(uint32_t)((int64_t)fix.utc+zoneOffset(zone,fix.utc));
        if (zone!=lastZone) {
          lastZone=zone;
          Preferences p;
          if (p.begin("gpsclock",false)) { p.putString("zone",tzdata::names[zone]); p.end(); }
        }
      }
    }
    plan.gpsDone(pendingLocal!=0,configured);
    lastAttempt=0;
  }
  if (!configured) {
    lastAttempt=0;
    forceWeather=false;
    net.next=0;
    if (plan.phase==ClockPhase::NeedNetwork) plan.manual();
    return;
  }
  fetchClock=plan.phase==ClockPhase::NeedNetwork;
  uint32_t interval=period(batteryPct,powered,saverMode,net.book.rate);
  bool allowed=weatherEnabled && (interval || forceWeather);
  uint32_t delayMs=failures?retryDelay(failures):interval;
  net.next=allowed?(forceWeather || !lastAttempt?nowMs:lastAttempt+delayMs):0;
  if (!fetchClock && (!allowed || (int32_t)(nowMs-net.next)<0)) return;
  if (!fetchClock && !gpsChecked && gpsStatus()!=GpsStatus::Missing) {
    uint32_t diff=stepCount>=atFixSteps?stepCount-atFixSteps:stepCount;
    uint32_t utc=time(nullptr);
    bool due=needGps(utc-lastGpsUtc,lastGps.source!=WX_NO_PLACE && net.cached.channel,diff,movedAp);
    if (due && (!gpsAfter || (int32_t)(nowMs-gpsAfter)>=0 || movedAp)) {
      movedAp=false;
      weatherGps=true;
      gpsStart();
      return;
    }
  }
  requestedVersion=locationVersion.load();
  requestWeather=allowed;
  requestZone=lastZone;
  if (requestZone<0 && gHasPlace) requestZone=zoneAt(gLat,gLon);
  requestOffset=gTzMin;
  useOffset=gTzSet && gTzMin>=-720 && gTzMin<=840;
  requestSnow=weatherNySnow();
  requestGps=lastGps;
  requestUtc=lastGpsUtc;
  if (requestGps.source==WX_GPS && (!gpsChecked || time(nullptr)>lastGpsUtc+180)) requestGps.source=WX_RECENT;
  if (lastGps.source==WX_GPS) lastGps.source=WX_RECENT;
  requestBrowser=gHasPlace?wxPlace(gLat,gLon,WX_BROWSER):WxPlace{};
  forceWeather=gpsChecked=false;
  if (fetchClock) plan.phase=ClockPhase::Network;
  networkLocal=0;
  net.result=Working;
  launch(Sync);
}

bool wifiBusy() { return gBusy || net.portal || net.job!=None; }

bool wifiTakeTime(uint32_t *localEpoch) {
  if (!pendingLocal) return false;
  if (localEpoch) *localEpoch = pendingLocal;
  pendingLocal = 0;
  return true;
}

bool clockSyncBusy() { return gpsRunning() || plan.phase != ClockPhase::Idle; }
void clockManual() {
  gpsCancel();
  pendingLocal = 0;
  plan.manual();
}

void clockDiag(char *out, size_t n) {
  char gps[190];
  gpsDiag(gps, sizeof(gps));
  static const char *const phases[] = {"idle", "start", "gps", "waiting-radio", "ntp"};
  snprintf(out, n, "source=%s phase=%s %s network_configured=%d last_gps_zone=%s",
           plan.source, phases[(int)plan.phase], gps, !!wifiNetwork()[0],
           lastZone >= 0 ? tzdata::names[lastZone] : "-");
}

bool wifiSetNetwork(const char *ssid,const char *pass) {
  if (net.busy() || net.portal || strlen(ssid)>32 || strlen(pass)>64) return false;
  int i=net.book.find(ssid);
  Profile p{};
  strcpy(p.name,ssid); strcpy(p.key,pass); p.flags=Auto;
  if (net.edit(i<0?net.book.count:i,p,false)!=Saved) return false;
  wifiSyncNow();
  return true;
}
bool wifiWeatherEnabled() { return weatherEnabled; }
bool wifiWeatherUpdating() { return wifiBusy() || gpsRunning() || weatherGps; }
void wifiWeatherRefresh() {
  if (!weatherEnabled || !wifiNetwork()[0] || wifiWeatherUpdating()) return;
  forceWeather=true;
}

bool wifiForget() {
  if (net.busy() || net.portal) return false;
  Book b;
  b.off=net.book.off; b.rate=net.book.rate;
  if (net.save(b)!=Saved) return false;
  gState=WIFI_ST_NONE;
  return true;
}
void wifiSetTz(int16_t minutesEast) {
  Preferences p;
  p.begin("wifi", false);
  p.putShort("tz", minutesEast);
  p.end();
  load();
}

void wifiWeatherSharing(bool enable) {
  ++locationVersion;
  Preferences p;
  p.begin("wifi", false);
  p.putBool("wx", enable);
  if (!enable) {
    for (auto key : {"lat", "lon", "wxLat", "wxLon", "wxUtc"}) if (p.isKey(key)) p.remove(key);
    weatherClear();
  }
  p.end();
  load();
}

void wifiSetPlace(float lat, float lon) {
  if (!wxPlace(lat, lon, WX_BROWSER).source) return;
  ++locationVersion;
  Preferences p;
  p.begin("wifi", false);
  p.putBool("wx", true);
  p.putFloat("lat", lat);
  p.putFloat("lon", lon);
  p.end();
  load();
}

void wifiSetNySnow(bool on) {
  Preferences p;
  p.begin("wifi", false);
  p.putBool("nys", on);
  p.end();
  weatherSetNySnow(on);
}

void wifiSyncNow(bool manual) {
  if (!clockSyncBusy()) plan.request();
  forceWeather=manual && weatherEnabled;
  if (gState == WIFI_ST_FAIL) gState = WIFI_ST_IDLE;
}
uint8_t wifiState() { return !wifiNetwork()[0]?WIFI_ST_NONE:gState==WIFI_ST_NONE?WIFI_ST_IDLE:gState; }

static const char *reasonName(uint16_t r) {
  switch (r) {
    case 0: return "";
    case 2: case 202: return "auth failed (password?)";
    case 15: case 204: return "handshake timeout (password?)";
    case 201: return "network not found (5 GHz only, or too far?)";
    case 200: return "beacon timeout (weak signal)";
    case 203: return "association failed";
    case 8: return "left";
    default: return "see esp_wifi reason codes";
  }
}

void wifiDiag(char *out, size_t n) {
  static const char *STEP[] = { "-", "join", "ntp", "no-timezone", "ok" };
  snprintf(out, n, "step=%s reason=%u %s rssi=%d http=%d", STEP[gDiagStep < 5 ? gDiagStep : 0],
           (unsigned)gDiagReason, reasonName(gDiagReason), (int)gDiagRssi, (int)gDiagHttp);
}

void wifiScanPrint() {
  if (wifiBusy()) { Serial.println("scan: a sync is running, try again"); return; }
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  int n = WiFi.scanNetworks();
  Serial.printf("scan: %d networks (2.4 GHz only: this radio cannot see 5 GHz)\n", n);
  for (int i = 0; i < n; i++)
    Serial.printf("  %-32s ch%-2d %4d dBm %s%s\n", WiFi.SSID(i).c_str(), WiFi.channel(i), WiFi.RSSI(i),
                  WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "open" : "locked",
                  WiFi.SSID(i) == wifiNetwork() ? "  <- yours" : "");
  WiFi.scanDelete();
  WiFi.mode(WIFI_OFF);
}
uint32_t wifiLastSync() { return gLastSync; }
const char *wifiNetwork() { return net.book.off || !net.book.count?"":net.lastName[0]?net.lastName:net.book.items[0].name; }

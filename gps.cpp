#include "gps.h"
#include "imu.h"
#include <Wire.h>
#include <esp32-hal-i2c.h>
#include <atomic>

static std::atomic<GpsStatus> status{GpsStatus::Idle};
static std::atomic<bool> cancel{false};
static std::atomic<uint32_t> received{0}, sentences{0}, errors{0}, uartBytes{0};
static std::atomic<uint32_t> replies{0}, backlog{0};
static std::atomic<int> lastError{0}, wakeState{0};
static std::atomic<int> satellites{-1}, validity{'-'};
static void recordStatus(const GpsRmc &parser) {
  sentences = parser.count();
  satellites = parser.satellites();
  validity = parser.validity();
}
static int bootBytes = -1;
static GpsFix current;
static uint32_t fixedAt;

#ifndef TP_BOARD_206
// LC76G I2C application note, plus the interrupted-transfer recovery
// sequence tested on the Waveshare 1.75-G by Dragon Detector (see CREDITS).
// Hold the board mutex until the whole command/reply pair has finished.
static constexpr uint32_t maxBytes = 16384;
static constexpr uint8_t blockSize = 128;

static bool command(uint8_t offset, uint8_t page, uint8_t count, uint8_t op = 0x51) {
  const uint8_t cmd[] = {offset, page, op, 0xaa, count, 0, 0, 0};
  Wire.beginTransmission(0x50);
  Wire.write(cmd, sizeof(cmd));
  int rc = Wire.endTransmission();
  delay(10);
  if (rc) lastError = rc;
  return rc == 0;
}

static bool reply(uint8_t *bytes, size_t n) {
  const size_t got = Wire.requestFrom((uint8_t)0x54, n);
  size_t i = 0;
  while (Wire.available()) {
    int b = Wire.read();
    if (i < n) bytes[i++] = (uint8_t)b;
  }
  delay(10);
  return got == n && i == n;
}

static bool sendZero() {
  Wire.beginTransmission(0x58);
  Wire.write((uint8_t)0);
  int rc = Wire.endTransmission();
  delay(10);
  return !rc;
}

static bool wakeReceiver(bool recover) {
  uint8_t scratch[4] = {};
  i2cLock();
  if (recover) {
    // The module stays powered across ESP resets. Finish both possible
    // dangling transfer directions. A NACK here is normal.
    reply(scratch, 1);
    sendZero();
  }
  bool ok = command(4, 0, 4);
  if (ok) {
    // A sleeping output FIFO can NACK even the input-space query.
    // A single NUL wakes it without changing GNSS configuration.
    reply(scratch, 4);
    ok = command(0, 0x10, 1, 0x53) && sendZero();
  }
  i2cUnlock();
  wakeState = ok ? 1 : -1;
  return ok;
}

static bool readBlock(uint8_t offset, uint8_t page, uint8_t *out, uint8_t n) {
  i2cLock();
  bool ok = command(offset, page, n);
  if (ok && !reply(out, n)) { lastError = -1; ok = false; }
  i2cUnlock();
  return ok;
}

// GPIO18 is wired to LC76G TX on boards populated with R15. Receive only.
// If there is no RMC stream, leave the expansion header alone after probing.
static GpsStatus tryUart(uint32_t start, GpsStatus fallback) {
  for (uint32_t baud : {115200u, 9600u}) {
    if (cancel) break;
    Serial1.begin(baud, SERIAL_8N1, 18, -1);
    FixStream stream;
    uint32_t at = millis();
    while (!cancel && millis() - start < 90000 &&
           (stream.parser.count() || millis() - at < 2500)) {
      for (int k = 0; k < 256 && Serial1.available(); ++k) {
        int c = Serial1.read();
        if (c < 0) break;
        ++uartBytes;
        if (stream.feed((char)c, millis(), current)) {
          fixedAt = millis();
          recordStatus(stream.parser);
          Serial1.end();
          return GpsStatus::Fixed;
        }
      }
      recordStatus(stream.parser);
      delay(10);
    }
    Serial1.end();
    if (stream.parser.count()) return GpsStatus::NoFix;
  }
  return cancel ? GpsStatus::Idle : fallback;
}

static GpsStatus acquire(uint32_t start) {
  FixStream stream;
  bool discard = true;
  unsigned failures = 0, empty = 0;
  uint32_t lastData = start;
  wakeReceiver(true);
  while (!cancel && millis() - start < 90000) {
    uint32_t waiting = 0;
    bool ok = readBlock(8, 0, (uint8_t *)&waiting, 4);
    if (ok) {
      ++replies;
      if (waiting > maxBytes) return GpsStatus::Error;
      if (waiting > backlog) backlog = waiting;
    }
    if (ok && !waiting) {
      // Once the backlog is empty, new sentences can be trusted for timing.
      discard = false;
      if (++empty >= 5) { wakeReceiver(false); empty = 0; }
      delay(200);
    } else if (ok) {
      empty = 0;
      if (waiting > 2048) { discard = true; stream = FixStream(); }
      while (waiting && !cancel) {
        uint8_t buf[blockSize];
        uint8_t n = waiting < blockSize ? (uint8_t)waiting : blockSize;
        if (!readBlock(0, 0x20, buf, n)) { ok = false; break; }
        received += n;
        waiting -= n;
        lastData = millis();
        if (discard) continue;
        for (uint8_t i = 0; i < n; ++i) {
          if (stream.feed((char)buf[i], millis(), current)) {
            fixedAt = millis();
            recordStatus(stream.parser);
            return GpsStatus::Fixed;
          }
        }
        recordStatus(stream.parser);
      }
      if (ok) discard = false;
    }
    if (!ok) {
      ++errors;
      stream = FixStream();
      discard = true;
      delay(1000);
      if (++failures >= 3) {
        wakeReceiver(true);
        failures = empty = 0;
      }
    } else failures = 0;
    if (millis() - lastData >= 14000)
      return !replies && lastError > 0 ? GpsStatus::Missing : GpsStatus::NoData;
  }
  return cancel ? GpsStatus::Idle : (sentences ? GpsStatus::NoFix : GpsStatus::NoData);
}

static void gpsTask(void *) {
  i2cLock();
  uint32_t hz = Wire.getClock();
  if (hz != 100000) Wire.setClock(100000);
  i2cUnlock();
  uint32_t start = millis();
  GpsStatus result = acquire(start);
  i2cLock();
  if (hz && hz != 100000) Wire.setClock(hz);
  i2cUnlock();
  if (result == GpsStatus::NoData || result == GpsStatus::Missing)
    result = tryUart(start, result);
  status = result;
  vTaskDelete(nullptr);
}
#endif

// Before any sensor starts polling the bus, wake the receiver and check its
// output queue. Never apply buffered time from before this boot.
void gpsPrepare() {
#ifndef TP_BOARD_206
  uint32_t n = 0;
  if (wakeReceiver(true) && readBlock(8, 0, (uint8_t *)&n, 4) && n <= maxBytes)
    bootBytes = (int)n;
#endif
}

void gpsStart() {
  if (gpsRunning()) return;
  cancel = false;
  received = 0;
  replies = backlog = 0;
  uartBytes = 0;
  sentences = 0;
  satellites = -1;
  validity = '-';
  errors = 0;
  lastError = wakeState = 0;
#ifdef TP_BOARD_206
  status = GpsStatus::Missing;
#else
  status = GpsStatus::Searching;
  if (xTaskCreate(gpsTask, "lc76g", 4096, nullptr, 1, nullptr) != pdPASS) status = GpsStatus::Error;
#endif
}

GpsStatus gpsStatus() { return status.load(); }
bool gpsRunning() { return gpsStatus() == GpsStatus::Searching; }
void gpsCancel() { cancel = true; }
GpsFix gpsResult(uint32_t now) {
  GpsFix result = current;
  result.utc += (now - fixedAt) / 1000;
  return result;
}

void gpsDiag(char *buf, size_t n) {
  static const char *const labels[] = {"idle", "searching", "missing", "no-data", "no-fix", "fixed", "error"};
  snprintf(buf, n, "gps=%s boot=%d reads=%lu max=%lu i2c=%lu uart=%lu rmc=%lu valid=%c sats=%d errors=%lu err=%d wake=%d", labels[(int)gpsStatus()], bootBytes,
           (unsigned long)replies.load(), (unsigned long)backlog.load(),
           (unsigned long)received.load(), (unsigned long)uartBytes.load(), (unsigned long)sentences.load(), validity.load(), satellites.load(), (unsigned long)errors.load(),
           lastError.load(), wakeState.load());
}

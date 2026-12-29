#include "imu.h"
#include "imu_fifo.h"
#include "pin_config.h"
#include <Wire.h>
#include <atomic>
// SensorLib 0.5.1's top-level SensorQMI8658.hpp declares a legacy class
// incompatible with the compiled QMI8658 driver. Mixing them crashes begin().
#include <ImuDrv.hpp>

static SensorQMI8658 qmi;
static uint8_t imuAddr = QMI8658_L_SLAVE_ADDRESS;
static bool imuOk = false;

// Sampling runs independently of rendering. The queue preserves sample times,
// and the shared I2C lock keeps IMU reads separate from RTC and PMU traffic.
struct ImuSample { float x, y, z; uint32_t ms; };
static QueueHandle_t imuQ = nullptr;
static SemaphoreHandle_t i2cMx = nullptr;

void i2cLock() {
  if (!i2cMx) i2cMx = xSemaphoreCreateRecursiveMutex();   // first use is in setup(), one task
  if (i2cMx) xSemaphoreTakeRecursive(i2cMx, portMAX_DELAY);
}
void i2cUnlock() { if (i2cMx) xSemaphoreGiveRecursive(i2cMx); }
static std::atomic<uint32_t> imuDropped{0};
static TaskHandle_t imuTaskH = nullptr;
static bool fifoOn = false;                 // FIFO regime: the sensor stores the samples, the poll task is suspended
static uint8_t fifoCtrl = 0;                // FIFO_CTRL as configured, with the read-mode bit clear
static uint32_t fifoLastT = 0;              // time given to the last FIFO sample (never goes back)
static uint32_t settleUntil = 0;            // samples before this time follow a FIFO switch: dropped (IMU_SETTLE_MS)
static std::atomic<uint32_t> fifoFails{0}, fifoTotal{0};

static void imuTask(void *) {
  for (;;) {
    float x, y, z;
    if (imuReadAccel(x, y, z)) {
      ImuSample s = { x, y, z, (uint32_t)millis() };
      if (xQueueSend(imuQ, &s, 0) != pdTRUE) imuDropped++;   // the loop stalled for ~2 s: drop, do not block
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

static bool respondsAt(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

bool imuBegin() {
  i2cLock();                      // creates the lock before the task exists
  // Probe first so the driver is initialized only once, even on the alternate address.
  if (respondsAt(QMI8658_L_SLAVE_ADDRESS)) imuAddr = QMI8658_L_SLAVE_ADDRESS;
  else if (respondsAt(QMI8658_H_SLAVE_ADDRESS)) imuAddr = QMI8658_H_SLAVE_ADDRESS;
  else {
    i2cUnlock();
    Serial.println("QMI8658 not detected");
    return false;
  }
  // SensorLib 0.5.1 maps 56 Hz to CTRL2 ODR 0x07 (62.5 Hz with gyro off).
  // A literal 62.5 selects 0x06 and doubles the rate, breaking FIFO timestamps.
  imuOk = qmi.begin(Wire, imuAddr, IIC_SDA, IIC_SCL) &&
          qmi.configAccel(AccelFullScaleRange::FS_4G, 56.0f) && qmi.enableAccel();
  i2cUnlock();
  Serial.printf("QMI8658 0x%02X: %s\n", imuAddr, imuOk ? "ready" : "init failed");
  if (!imuOk) return false;
  imuQ = xQueueCreate(IMU_BATCH_MAX, sizeof(ImuSample));
  if (imuQ && xTaskCreatePinnedToCore(imuTask, "imu", 3072, nullptr, 1, &imuTaskH, 0) != pdPASS) {
    vQueueDelete(imuQ);
    imuQ = nullptr;   // imuReadBatch falls back to polling from the main loop
  }
  return true;
}

bool imuReadAccel(float &x, float &y, float &z) {
  if (!imuOk) return false;
  int16_t ax, ay, az;
  i2cLock();
  bool ok = qmi.isDataReady(static_cast<uint8_t>(ImuBase::DataReadyMask::ACCEL)) &&
            qmi.readAccelRaw(ax, ay, az);
  i2cUnlock();
  if (!ok) return false;
  x = ax * IMU_G_PER_COUNT;
  y = ay * IMU_G_PER_COUNT;
  z = az * IMU_G_PER_COUNT;
  return true;
}

// ---- the sensor's FIFO (all of it under i2cLock) ----
// Raw register access: the library's reads are too long for the I2C controller's 32-byte FIFO.
static bool rawReg(uint8_t reg, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(imuAddr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)imuAddr, (int)n) != n) return false;
  for (uint8_t k = 0; k < n; k++) buf[k] = Wire.read();
  return true;
}
static bool rawPut(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(imuAddr);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}
// a CTRL9 command with its handshake: STATUSINT bit 7 says done, then ACK
static bool ctrl9(uint8_t cmd) {
  if (!rawPut(0x0A, cmd)) return false;
  bool done = false;
  uint8_t st;
  for (int k = 0; k < 50 && !done; k++) {
    if (rawReg(0x2D, &st, 1) && (st & 0x80)) done = true;
    else delayMicroseconds(100);
  }
  rawPut(0x0A, 0x00);
  for (int k = 0; k < 50; k++) {
    if (rawReg(0x2D, &st, 1) && !(st & 0x80)) break;
    delayMicroseconds(100);
  }
  return done;
}

bool imuFifoActive() { return fifoOn; }
uint32_t imuFifoFailCount() { return fifoFails; }
uint32_t imuFifoSampleCount() { return fifoTotal; }

bool imuFifoEnter() {
  if (fifoOn) return true;
  if (!imuOk || !imuTaskH || fifoFails >= 8) return false;   // too many failures: stay on the poll task
  i2cLock();
  vTaskSuspend(imuTaskH);            // it cannot hold the lock while we do: it takes it only for a read
  // Set the FIFO mode straight in its register with the accelerometer left running: the library's
  // configFIFO() switches the accelerometer off and on, and its output rings for about a second after.
  bool ok = ctrl9(0x04) && rawPut(0x14, 0x0E);          // CTRL_CMD_RST_FIFO, then stream mode with 128 samples
  uint8_t c = 0;
  if (ok) ok = rawReg(0x14, &c, 1) && ((c & 0x03) == 0x02);
  if (ok) {
    fifoCtrl = c & 0x7F;
    fifoOn = true;
    fifoLastT = millis();
    settleUntil = fifoLastT + IMU_SETTLE_MS;
  } else {
    fifoFails++;
    rawPut(0x14, 0x00);
    vTaskResume(imuTaskH);
  }
  i2cUnlock();
  return fifoOn;
}

void imuFifoExit() {
  if (!fifoOn) return;
  i2cLock();
  rawPut(0x14, 0x00);                                // bypass: the plain data registers again
  vTaskResume(imuTaskH);
  fifoOn = false;
  settleUntil = millis() + IMU_SETTLE_MS;
  i2cUnlock();
}

// Everything the sensor stored since the last drain, oldest first. A failed read counts and returns
// what was decoded so far; the loop keeps going.
static uint8_t fifoDrain(float *xyz, uint32_t *ms, uint8_t max) {
  uint32_t now = millis();
  uint8_t got = 0;
  bool ok = true;
  i2cLock();
  uint8_t c[2];
  uint16_t n = 0;
  if (rawReg(0x15, c, 2)) n = imuFifoSamples(c[0], c[1]); else ok = false;
  if (n > max) n = max;
  if (ok && n) {
    ok = ctrl9(0x05);                                   // CTRL_CMD_REQ_FIFO: read mode (no samples enter meanwhile)
    uint8_t buf[IMU_FIFO_CHUNK_SAMPLES * 6];
    for (uint16_t i = 0; ok && i < n;) {
      uint8_t k = (n - i > IMU_FIFO_CHUNK_SAMPLES) ? IMU_FIFO_CHUNK_SAMPLES : (uint8_t)(n - i);
      if (!rawReg(0x17, buf, (uint8_t)(k * 6))) { ok = false; break; }
      for (uint8_t j = 0; j < k; j++, i++) {
        imuDecodeSample(buf + j * 6, xyz + got * 3);
        ms[got] = imuSampleTime(now, n, i, fifoLastT);
        fifoLastT = ms[got];
        got++;
      }
    }
    rawPut(0x14, fifoCtrl);                             // out of read mode: samples enter again
  }
  i2cUnlock();
  if (!ok) fifoFails++;
  fifoTotal += got;
  return got;
}

// drops the samples taken before settleUntil (a FIFO switch can make the output ring for a moment)
static uint8_t settleFilter(float *xyz, uint32_t *ms, uint8_t n) {
  if (!IMU_SETTLE_MS) return n;
  uint8_t w = 0;
  for (uint8_t i = 0; i < n; i++) {
    if ((int32_t)(ms[i] - settleUntil) < 0) continue;
    if (w != i) { xyz[w * 3] = xyz[i * 3]; xyz[w * 3 + 1] = xyz[i * 3 + 1]; xyz[w * 3 + 2] = xyz[i * 3 + 2]; ms[w] = ms[i]; }
    w++;
  }
  return w;
}

uint8_t imuReadBatch(float *xyz, uint32_t *ms, uint8_t max) {
  if (!imuOk || !max) return 0;
  if (fifoOn) return settleFilter(xyz, ms, fifoDrain(xyz, ms, max));
  if (!imuQ) {                                     // no task: one sample a pass, as before
    float x, y, z;
    if (!imuReadAccel(x, y, z)) return 0;
    xyz[0] = x; xyz[1] = y; xyz[2] = z; ms[0] = millis();
    return 1;
  }
  uint8_t n = 0;
  ImuSample s;
  while (n < max && xQueueReceive(imuQ, &s, 0) == pdTRUE) {
    xyz[n * 3] = s.x; xyz[n * 3 + 1] = s.y; xyz[n * 3 + 2] = s.z; ms[n] = s.ms;
    n++;
  }
  return settleFilter(xyz, ms, n);
}

bool imuFifoOn() { return imuQ != nullptr; }
uint32_t imuDroppedCount() { return imuDropped; }

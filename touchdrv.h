#pragma once
// The touch controller behind one small interface, so the sketch does not care which
// board it runs on. 1.75: CST9217 (SensorLib). 2.06: FT3168 (added with the 2.06 build).
#ifndef TP_BOARD_206
#include <TouchDrvCST.hpp>

class TpTouch {
public:
  // Brings the controller up; false if it never answered.
  bool start() {
    drv.setPins(TP_RESET, TP_INT);
    bool ok = false;
    for (int i = 0; i < 3 && !ok; i++) {  // sometimes fails on the first attempt
      ok = drv.begin(Wire, 0x5A, IIC_SDA, IIC_SCL);
      if (!ok) delay(150);
    }
    if (!ok) Serial.println("CST9217 not detected");
    // begin() leaves the chip in command mode (reads the identity and does not leave it);
    // a hardware reset is needed for it to report touches again
    drv.reset();
    drv.setMaxCoordinates(LCD_WIDTH, LCD_HEIGHT);
    drv.setMirrorXY(true, true);  // the panel is mounted rotated 180 degrees
    return ok;
  }
  // Number of points (0 or 1) and the position in canvas coordinates.
  uint8_t getPoint(int16_t *x, int16_t *y, uint8_t n) {
    const auto &points = drv.getTouchPoints();
    if (!n || !points.hasPoints()) return 0;
    const auto &first = points.getPoint(0);
    *x = first.x;
    *y = first.y;
    return 1;
  }
private:
  TouchDrvCST92xx drv;
};
#endif

#ifdef TP_BOARD_206
#include <memory>
#include "Arduino_DriveBus_Library.h"
#include "window206.h"
// FT3168 through Waveshare's Arduino_DriveBus (the library that worked on the bench).
// The chip does not answer until its reset pin is pulsed. Touches come back in canvas
// coordinates (window mode); one in a black bar is ignored.
// how long the touch task waits for the INT notification before looking at the line anyway (ms); the sketch
// lengthens it while the screen is off
inline volatile uint16_t gTpTouchWaitMs = 40;

class TpTouch {
public:
  bool start() {
    pinMode(TP_RESET, OUTPUT);
    digitalWrite(TP_RESET, LOW); delay(20); digitalWrite(TP_RESET, HIGH); delay(150);
    bus = std::make_shared<Arduino_HWIIC>(IIC_SDA, IIC_SCL, &Wire);
    drv.reset(new Arduino_FT3x68(bus, FT3168_DEVICE_ADDRESS, DRIVEBUS_DEFAULT_VALUE, DRIVEBUS_DEFAULT_VALUE, nullptr));
    bool ok = false;
    for (int i = 0; i < 3 && !ok; i++) { ok = drv->begin(); if (!ok) delay(150); }
    if (!ok) Serial.println("FT3168 not detected");
    // Forcing MONITOR (power-mode register 0xA5 = 1, as Waveshare's example does) makes the chip scan
    // slowly all the time; stay ACTIVE and do not let it drop into monitor by itself (0x86 = 0).
    drv->IIC_Write_Device_State(Arduino_IIC_Touch::Device::TOUCH_POWER_MODE,
                                Arduino_IIC_Touch::Device_Mode::TOUCH_POWER_ACTIVE);
    bus->IIC_WriteC8D8(FT3168_DEVICE_ADDRESS, 0x86, 0x00);
    return ok;
  }
  uint8_t getPoint(int16_t *x, int16_t *y, uint8_t) {
    using Value = Arduino_IIC_Touch::Value_Information;
    if ((int)drv->IIC_Read_Device_Value(Value::TOUCH_FINGER_NUMBER) <= 0) return 0;
    int px = (int)drv->IIC_Read_Device_Value(Value::TOUCH_COORDINATE_X);
    int py = (int)drv->IIC_Read_Device_Value(Value::TOUCH_COORDINATE_Y);
    return winTouchBand(px, py, LCD_WIDTH, LCD_HEIGHT, PHYSICAL_PANEL_W, PHYSICAL_PANEL_H, x, y);
  }
private:
  std::shared_ptr<Arduino_IIC_DriveBus> bus;
  std::unique_ptr<Arduino_IIC> drv;
};
#endif

#ifdef ARDUINO_ARCH_ESP32
#include "touch_queue.h"
void i2cLock();     // imu.cpp: the bus is shared with the IMU task
void i2cUnlock();
static TaskHandle_t gTpTouchTask = nullptr;
// the touch interrupt wakes the reader task at once (called from the sketch's ISR)
inline void IRAM_ATTR tpTouchNotifyIsr() {
  if (!gTpTouchTask) return;
  BaseType_t woken = pdFALSE;
  vTaskNotifyGiveFromISR(gTpTouchTask, &woken);
  if (woken) portYIELD_FROM_ISR();
}
extern volatile bool gTouchIrq;

static TouchQueue touchQueue;
static portMUX_TYPE touchMux = portMUX_INITIALIZER_UNLOCKED;

static void tpReadTask(void *arg) {
  auto *device = static_cast<TpTouch *>(arg);
  for (;;) {
#ifdef TP_BOARD_206
    if (!ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(gTpTouchWaitMs)) && digitalRead(TP_INT) != LOW) continue;
    constexpr int quietLimit = 6, interval = 4;
#else
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    constexpr int quietLimit = 1, interval = 16;
#endif
    int quiet = 0;
    do {
      TouchSample point = {};
      i2cLock();
      bool down = device->getPoint(&point.x, &point.y, 1);
      i2cUnlock();
      point.at = millis();
      portENTER_CRITICAL(&touchMux);
      touchQueue.record(down, point);
      if (touchQueue.pending()) gTouchIrq = true;
      portEXIT_CRITICAL(&touchMux);
      quiet = down ? 0 : quiet + 1;
      if (quiet < quietLimit) {
#ifdef TP_BOARD_206
        vTaskDelay(pdMS_TO_TICKS(interval));
#else
        // Prefer the next CST report to polling between reports.
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(interval));
#endif
      }
    } while (quiet < quietLimit);
  }
}

static bool tpReadQueued(int16_t &x, int16_t &y, uint32_t &at) {
  TouchSample point = {};
  portENTER_CRITICAL(&touchMux);
  bool down = touchQueue.read(point);
  gTouchIrq = touchQueue.pending();
  portEXIT_CRITICAL(&touchMux);
  if (down) { x = point.x; y = point.y; at = point.at; }
  return down;
}
#else
inline void IRAM_ATTR tpTouchNotifyIsr() {}
#endif

// Touch stub: the SDL layer writes the mouse position/state into these globals
// and the sketch reads them through the same API as the real CST9217.
#pragma once
#include "Arduino.h"

extern volatile int g_touchX, g_touchY;
extern volatile bool g_touchDown;

class TouchDrvCST92xx {
public:
  void setPins(int, int) {}
  bool begin(class FakeWire &, uint8_t, int, int) { return true; }
  void reset() {}
  void setMaxCoordinates(int, int) {}
  void setMirrorXY(bool, bool) {}
  struct Points {
    int16_t x, y;
    bool pressed;
    bool hasPoints() const { return pressed; }
    const Points &getPoint(uint8_t) const { return *this; }
  };
  Points getTouchPoints() const {
    return {int16_t(g_touchX), int16_t(g_touchY), g_touchDown};
  }
};

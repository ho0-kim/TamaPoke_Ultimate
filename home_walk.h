#pragma once
#include <stdint.h>

namespace homeWalk {
constexpr int ground = 304, horizon = 244;
struct Bounds {
  int left, right, top;
  int x(int v) const { return v < left ? left : v > right ? right : v; }
  int y(int v) const { return v < top ? top : v > ground ? ground : v; }
};
constexpr Bounds home{132,334,horizon}, trip{185,281,262};
struct Footprint {
  int left = 180, right = 286, top = 170, bottom = ground;
  bool contains(int x, int y) const {
    return x >= left-14 && x <= right+14 && y >= top-20 && y <= bottom+12 &&
           y >= 95 && y <= ground;
  }
};
struct Walker {
  int x = 233, y = ground, targetX = 233, targetY = ground;
  bool directed = false, right = true;
  uint32_t lastStep = 0;
  Footprint ink;
  int percent() const { return 72 + (y-horizon)*28/(ground-horizon); }
  int zoom() const { return 120*percent()/100; }
  int cap() const { return 205*percent()/100; }
  void limit(Bounds area) {
    x = area.x(x); y = area.y(y);
    targetX = area.x(targetX); targetY = area.y(targetY);
  }
  void go(int tx, int ty, Bounds area, bool fromTap, uint32_t now) {
    targetX = area.x(tx); targetY = area.y(ty);
    directed = fromTap;
    lastStep = now;
  }
  bool step(uint32_t now, bool saver) {
    const uint32_t dt = now - lastStep;
    if (dt < (saver ? 200u : 40u)) return false;
    lastStep = now;
    const int dx = targetX-x, dy = targetY-y;
    if (dx) right = dx > 0;
    const int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    const int span = ax > ay ? ax : ay;
    const int speed = directed ? 118 : saver ? 19 : 39;
    const int delta = ((dt > 180 ? 180 : dt)*speed + 500)/1000;
    if (span <= delta) {
      x = targetX; y = targetY; directed = false;
      return true;
    }
    x += (dx*delta + (dx < 0 ? -span : span)/2)/span;
    y += (dy*delta + (dy < 0 ? -span : span)/2)/span;
    return false;
  }
};
}

#pragma once
#include <stdint.h>
#include <stdlib.h>

// All distances are in design pixels, after mapping the panel orientation.
namespace tap {
struct Point { int16_t x = 0, y = 0; };

inline int middle(int a, int b, int c) {
  if (a > b) { int t = a; a = b; b = t; }
  return c < a ? a : (c > b ? b : c);
}

// Keep gesture recognition in raw coordinates. A rolling median suppresses a
// single noisy sample and still lets a finger slide to a neighboring control.
struct Trace {
  Point first, last, prev, filtered;
  int peak = 0;
  uint8_t count = 0;
  void begin(Point p) {
    first = last = prev = filtered = p;
    peak = 0;
    count = 1;
  }
  void add(Point p) {
    int dx = abs(p.x - first.x), dy = abs(p.y - first.y);
    if (dx > peak) peak = dx;
    if (dy > peak) peak = dy;
    if (count == 1) {
      filtered.x = (p.x + last.x) / 2;
      filtered.y = (p.y + last.y) / 2;
      count = 2;
    } else {
      filtered.x = middle(prev.x, last.x, p.x);
      filtered.y = middle(prev.y, last.y, p.y);
      count = 3;
    }
    prev = last;
    last = p;
  }
  // 0 = no swipe, signed 1 = horizontal, signed 2 = vertical.
  int swipe(uint32_t duration) const {
    if (duration >= 800) return 0;
    int dx = last.x - first.x, dy = last.y - first.y;
    if (abs(dx) > 80 && abs(dy) < 70 && abs(dx)*4 >= abs(dy)*5) return dx > 0 ? 1 : -1;
    if (abs(dy) > 80 && abs(dx) < 70 && abs(dy)*4 >= abs(dx)*5) return dy > 0 ? 2 : -2;
    return 0;
  }
};

struct Profile {
  bool enabled = true, calibrated = false;
  Point offset;
  Point correct(Point p) const {
    if (enabled && calibrated) { p.x -= offset.x; p.y -= offset.y; }
    return p;
  }
  // A single NVS record avoids mixing axes from two different sessions.
  uint32_t pack() const {
    return 0x54000000UL | (enabled ? 1UL<<17 : 0) | (calibrated ? 1UL<<16 : 0) |
           ((offset.x + 24) << 8) | (offset.y + 24);
  }
  static Profile unpack(uint32_t v) {
    if ((v & 0xfffc0000UL) != 0x54000000UL || ((v>>8)&255) > 48 || (v&255) > 48) return {};
    Profile p;
    p.enabled = v & (1UL<<17);
    p.calibrated = v & (1UL<<16);
    p.offset.x = int((v>>8)&255)-24;
    p.offset.y = int(v&255)-24;
    return p;
  }
};

struct Calibration {
  static constexpr int N = 9;
  int count = 0;
  Point error[N], result;
  Point target() const {
    // Start centrally, alternate sides, leave the bottom for Cancel.
    static const Point marks[N] = {{233,213},{116,105},{350,321},{350,105},{116,321},
                                    {233,105},{233,321},{116,213},{350,213}};
    return marks[count < N ? count : 0];
  }
  bool record(Point p) {
    if (count >= N) return false;
    Point t = target();
    int dx = p.x - t.x, dy = p.y - t.y;
    if (dx*dx + dy*dy > 44*44) return false;
    error[count++] = {(int16_t)dx,(int16_t)dy};
    return true;
  }
  bool solve() {
    if (count != N) return false;
    for (int axis = 0; axis < 2; ++axis) {
      int a[N];
      for (int i = 0; i < N; ++i) {
        int v = axis ? error[i].y : error[i].x, j = i;
        while (j && a[j-1] > v) { a[j] = a[j-1]; --j; }
        a[j] = v;
      }
      (axis ? result.y : result.x) = middle(-24, a[N/2], 24);
    }
    int consistent = 0;
    for (auto p : error) {
      int x = p.x - result.x, y = p.y - result.y;
      if (x*x + y*y <= 22*22) ++consistent;
    }
    return consistent >= 6;
  }
};

struct Target {
  int x = 0, y = 0, w = 0, h = 0;
  bool circle = false;
  bool valid() const { return w > 0; }
  int cx() const { return x + w/2; }
  int cy() const { return y + h/2; }
};

// Resolve only nearby targets on the visible page. A direct hit wins over
// padding. Equally close near misses are left unclaimed. The home arc has
// overlapping disks, so compare actual center distance even inside them.
struct Picker {
  Point p;
  Target best;
  int score = 0x7fffffff;
  bool tie = false;
  explicit Picker(Point at) : p(at) {}
  void offer(Target t, int d) {
    if (d < score) { score = d; best = t; tie = false; }
    else if (d == score) tie = true;
  }
  void rect(int x, int y, int w, int h, int pad = 8) {
    int dx = p.x < x ? x-p.x : p.x >= x+w ? p.x-x-w+1 : 0;
    int dy = p.y < y ? y-p.y : p.y >= y+h ? p.y-y-h+1 : 0;
    int d = dx*dx + dy*dy;
    if (d <= pad*pad) offer({x,y,w,h,false}, d);
  }
  void disk(int x, int y, int r) {
    int dx = p.x-x, dy = p.y-y, d = dx*dx+dy*dy;
    if (d <= r*r) offer({x-r,y-r,2*r,2*r,true}, d);
  }
  Target pick() const { return tie ? Target{} : best; }
};
}  // namespace tap

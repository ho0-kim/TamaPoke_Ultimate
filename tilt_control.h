#pragma once
#include <math.h>
#include <stdint.h>

// Signed QMI8658 axes for screen right/down at display rotation 0.
struct TiltMount {
  enum Axis { X, Y, MinusX, MinusY };
  Axis right, down;

  static constexpr float project(Axis axis, float x, float y) {
    return axis == X ? x : axis == Y ? y : axis == MinusX ? -x : -y;
  }
};

static constexpr TiltMount round175Mount = {TiltMount::MinusY, TiltMount::X};
static constexpr TiltMount watch206Mount = {TiltMount::MinusY, TiltMount::X};
#if defined(TP_BOARD_206) || defined(TP_LAYOUT_206)
static constexpr TiltMount gameMount = watch206Mount;
#else
static constexpr TiltMount gameMount = round175Mount;
#endif

// Accelerations are in g. Only the game input is offset, never the raw IMU stream.
class TiltControl {
public:
  enum State : uint8_t { Idle, Sampling, Centered, Unstable };

  void start(uint32_t now) {
    state = Idle;
    aligned = fresh(now);
    if (aligned) { x0 = x; y0 = y; }
  }

  void request(uint32_t now) {
    state = Sampling;
    since = now;
    count = 0;
  }

  void update(uint32_t now) {
    if (state == Sampling && now - since >= 1200) {
      state = Unstable;
      since = now;
    } else if ((state == Centered || state == Unstable) && now - since >= 700) {
      state = Idle;
    }
  }

  void feed(float ax, float ay, float az, uint32_t at) {
    float gravity = ax * ax + ay * ay + az * az;
    if (!(gravity >= 0.8f * 0.8f && gravity <= 1.2f * 1.2f)) {
      count = 0;
      return;
    }
    x = TiltMount::project(gameMount.right, ax, ay);
    y = TiltMount::project(gameMount.down, ax, ay);
    last = at; seen = true;
    if (state != Sampling) {
      if (!aligned) { x0 = x; y0 = y; aligned = true; }
      return;
    }
    // Ignore samples queued before release and the impulse of lifting a finger.
    uint32_t elapsed = at - since;
    if (elapsed < 80 || elapsed >= 1200) return;
    if (!count || at - previous > 80 || fabsf(x - firstX) > 0.035f ||
        fabsf(y - firstY) > 0.035f || fabsf(az - firstZ) > 0.035f) {
      firstX = x; firstY = y; firstZ = az;
      firstAt = at;
      sumX = sumY = 0;
      count = 0;
    }
    previous = at;
    sumX += x; sumY += y;
    ++count;
    if (count >= 5 && at - firstAt >= 120) {
      x0 = sumX / count; y0 = sumY / count;
      aligned = true;
      state = Centered;
      since = at;
    }
  }

  bool fresh(uint32_t now) const { return seen && now - last < 300; }
  State status() const { return state; }
  float right(uint32_t now) const { return ready(now) ? axis(x - x0) : 0; }
  float down(uint32_t now) const { return ready(now) ? axis(y - y0) : 0; }

private:
  bool ready(uint32_t now) const { return aligned && state != Sampling && fresh(now); }
  static float axis(float v) {
    return fabsf(v) <= 0.04f ? 0 : v - (v > 0 ? 0.04f : -0.04f);
  }

  bool seen = false, aligned = false;
  State state = Idle;
  uint32_t last = 0, since = 0, firstAt = 0, previous = 0;
  float x = 0, y = 0, x0 = 0, y0 = 0;
  float firstX = 0, firstY = 0, firstZ = 0, sumX = 0, sumY = 0;
  uint16_t count = 0;
};

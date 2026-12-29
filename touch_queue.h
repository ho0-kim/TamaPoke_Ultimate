#pragma once
#include <stdint.h>

struct TouchSample {
  int16_t x, y;
  uint32_t at;
};

// Keep both ends of a swipe and every complete tap while a frame is in flight.
// The caller serializes producers and consumers around each operation.
class TouchQueue {
  struct Contact {
    TouchSample first, last;
    bool sent, released;
  };
  static constexpr uint8_t capacity = 6;
  Contact queue[capacity] = {};
  uint8_t head = 0, count = 0;
  bool dropping = false;

public:
  bool pending() const { return count != 0; }

  void record(bool down, TouchSample point) {
    if (dropping) { dropping = down; return; }
    if (count) {
      auto &tail = queue[(head + count - 1) % capacity];
      if (!tail.released) {
        if (down) tail.last = point;
        else tail.released = true;
        return;
      }
    }
    if (!down) return;
    if (count == capacity) { dropping = true; return; }
    queue[(head + count) % capacity] = {point, point, false, false};
    ++count;
  }

  bool read(TouchSample &point) {
    if (!count) return false;
    auto &contact = queue[head];
    if (!contact.sent) {
      point = contact.first;
      contact.sent = true;
      return true;
    }
    if (!contact.released || contact.first.x != contact.last.x || contact.first.y != contact.last.y) {
      point = contact.first = contact.last;
      return true;
    }
    head = (head + 1) % capacity;
    --count;
    return false;
  }
};

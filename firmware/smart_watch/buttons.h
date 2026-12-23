/*
 * buttons.h - debounced button scanning with short/long press events.
 *
 * Scanning is non-blocking: begin() and update() only read pins and compare
 * timestamps, nothing in here waits. A single call to update() can produce
 * zero, one or several events; the caller drains them with poll().
 */
#ifndef BUTTONS_H
#define BUTTONS_H

#include <Arduino.h>

#include "config.h"

enum ButtonId : uint8_t {
  BTN_SCREEN = 0,
  BTN_RESET,
  BTN_NOTIFY,
  BTN_STEP,
  BTN_COUNT
};

enum PressType : uint8_t { PRESS_SHORT = 0, PRESS_LONG };

struct ButtonEvent {
  ButtonId id;
  PressType type;
};

class Buttons {
 public:
  void begin(uint32_t now_ms);
  void update(uint32_t now_ms);

  // Pops one pending event. Returns false when the queue is empty.
  bool poll(ButtonEvent& out);

  // Debounced level (true = pressed).
  bool isDown(ButtonId id) const;

  // How long the button has been held, 0 when released.
  uint32_t heldMs(ButtonId id, uint32_t now_ms) const;

 private:
  static const uint8_t kQueueSize = 8;

  struct Channel {
    uint8_t pin;
    bool raw;           // last raw sample
    bool stable;        // debounced level
    bool long_sent;     // long press already reported for this hold
    uint32_t raw_change_ms;
    uint32_t down_ms;
  };

  static bool readLevel(uint8_t pin);
  void push(ButtonId id, PressType type);

  Channel channels_[BTN_COUNT];
  ButtonEvent queue_[kQueueSize];
  uint8_t head_;
  uint8_t tail_;
};

#endif  // BUTTONS_H

#include "buttons.h"

namespace {
const uint8_t kPins[BTN_COUNT] = {PIN_BTN_SCREEN, PIN_BTN_RESET, PIN_BTN_NOTIFY,
                                  PIN_BTN_STEP};
}  // namespace

bool Buttons::readLevel(uint8_t pin) {
  bool level = (digitalRead(pin) == HIGH);
#if BUTTONS_ACTIVE_LOW
  return !level;
#else
  return level;
#endif
}

void Buttons::begin(uint32_t now_ms) {
  for (uint8_t i = 0; i < BTN_COUNT; i++) {
    channels_[i].pin = kPins[i];
#if BUTTONS_ACTIVE_LOW
    pinMode(kPins[i], INPUT_PULLUP);
#else
    pinMode(kPins[i], INPUT);
#endif
    channels_[i].raw = readLevel(kPins[i]);
    channels_[i].stable = channels_[i].raw;
    channels_[i].long_sent = false;
    channels_[i].raw_change_ms = now_ms;
    channels_[i].down_ms = 0;
  }
  head_ = 0;
  tail_ = 0;
}

void Buttons::push(ButtonId id, PressType type) {
  uint8_t next = static_cast<uint8_t>((head_ + 1) % kQueueSize);
  if (next == tail_) return;  // queue full: drop, the app is too slow anyway
  queue_[head_].id = id;
  queue_[head_].type = type;
  head_ = next;
}

bool Buttons::poll(ButtonEvent& out) {
  if (tail_ == head_) return false;
  out = queue_[tail_];
  tail_ = static_cast<uint8_t>((tail_ + 1) % kQueueSize);
  return true;
}

void Buttons::update(uint32_t now_ms) {
  for (uint8_t i = 0; i < BTN_COUNT; i++) {
    Channel& ch = channels_[i];
    bool level = readLevel(ch.pin);

    // Any level change restarts the debounce window.
    if (level != ch.raw) {
      ch.raw = level;
      ch.raw_change_ms = now_ms;
    }

    if (ch.raw != ch.stable &&
        (uint32_t)(now_ms - ch.raw_change_ms) >= BTN_DEBOUNCE_MS) {
      ch.stable = ch.raw;
      if (ch.stable) {
        ch.down_ms = now_ms;
        ch.long_sent = false;
      } else if (!ch.long_sent) {
        // Released before the long-press threshold: report a short press.
        push(static_cast<ButtonId>(i), PRESS_SHORT);
      }
    }

    // Long press fires once, while the button is still held.
    if (ch.stable && !ch.long_sent &&
        (uint32_t)(now_ms - ch.down_ms) >= BTN_LONG_PRESS_MS) {
      ch.long_sent = true;
      push(static_cast<ButtonId>(i), PRESS_LONG);
    }
  }
}

bool Buttons::isDown(ButtonId id) const { return channels_[id].stable; }

uint32_t Buttons::heldMs(ButtonId id, uint32_t now_ms) const {
  const Channel& ch = channels_[id];
  if (!ch.stable) return 0;
  return now_ms - ch.down_ms;
}

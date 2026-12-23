#include "clock.h"

void Clock::begin(uint32_t now_ms) {
  hours_ = 0;
  minutes_ = 0;
  seconds_ = 0;
  last_ms_ = now_ms;
  minute_changed_ = false;
}

void Clock::set(uint8_t hours, uint8_t minutes, uint8_t seconds) {
  hours_ = hours % 24;
  minutes_ = minutes % 60;
  seconds_ = seconds % 60;
}

void Clock::setSecondsOfDay(uint32_t seconds_of_day) {
  seconds_of_day %= 86400UL;
  hours_ = (uint8_t)(seconds_of_day / 3600UL);
  minutes_ = (uint8_t)((seconds_of_day % 3600UL) / 60UL);
  seconds_ = (uint8_t)(seconds_of_day % 60UL);
}

void Clock::addSeconds(uint32_t seconds) {
  uint32_t before_minute = secondsOfDay() / 60UL;
  uint32_t now = secondsOfDay() + seconds;
  now %= 86400UL;
  hours_ = (uint8_t)(now / 3600UL);
  minutes_ = (uint8_t)((now % 3600UL) / 60UL);
  seconds_ = (uint8_t)(now % 60UL);
  if (now / 60UL != before_minute) minute_changed_ = true;
}

void Clock::update(uint32_t now_ms) {
  uint32_t elapsed = now_ms - last_ms_;
  if (elapsed < CLOCK_TICK_MS) return;
  uint32_t ticks = elapsed / CLOCK_TICK_MS;
  // Advance by whole seconds only; the remainder stays in last_ms_ so the
  // clock does not drift when update() is called late.
  last_ms_ += ticks * CLOCK_TICK_MS;
  addSeconds(ticks);
}

bool Clock::takeMinuteChanged() {
  bool changed = minute_changed_;
  minute_changed_ = false;
  return changed;
}

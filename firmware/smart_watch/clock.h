/*
 * clock.h - a millis()-driven 24 hour clock.
 *
 * The prototype has no RTC chip, so the time base is the ATmega timer that
 * Arduino exposes through millis(). update() adds whole seconds that have
 * actually elapsed, which means a late call (slow loop, long LCD write)
 * never loses or duplicates a tick, and the caller never blocks.
 */
#ifndef CLOCK_H
#define CLOCK_H

#include <Arduino.h>

#include "config.h"

class Clock {
 public:
  void begin(uint32_t now_ms);

  void set(uint8_t hours, uint8_t minutes, uint8_t seconds);
  void setSecondsOfDay(uint32_t seconds_of_day);

  void update(uint32_t now_ms);

  uint8_t hours() const { return hours_; }
  uint8_t minutes() const { return minutes_; }
  uint8_t seconds() const { return seconds_; }
  uint32_t secondsOfDay() const {
    return (uint32_t)hours_ * 3600UL + (uint32_t)minutes_ * 60UL + seconds_;
  }

  // True once per minute change; reading clears the flag.
  bool takeMinuteChanged();

 private:
  void addSeconds(uint32_t seconds);

  uint8_t hours_;
  uint8_t minutes_;
  uint8_t seconds_;
  uint32_t last_ms_;
  bool minute_changed_;
};

#endif  // CLOCK_H

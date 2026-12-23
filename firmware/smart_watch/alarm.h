/*
 * alarm.h - alarm state machine: idle -> ringing -> (snoozed -> ringing).
 *
 * The buzzer pattern lives in buzzer.cpp; this class only owns the state and
 * the trigger logic, which makes the behaviour easy to test off-target.
 */
#ifndef ALARM_H
#define ALARM_H

#include <Arduino.h>

#include "config.h"

enum AlarmState : uint8_t { ALARM_IDLE = 0, ALARM_RINGING, ALARM_SNOOZED };

class Alarm {
 public:
  void begin(uint32_t now_ms);

  void setTime(uint8_t hours, uint8_t minutes);
  uint8_t hour() const { return hour_; }
  uint8_t minute() const { return minute_; }

  // minute_changed comes from Clock::takeMinuteChanged(); the alarm only
  // evaluates on a minute edge, so it fires once and not on every loop.
  void update(uint32_t now_ms, uint8_t now_hour, uint8_t now_minute,
              bool minute_changed);

  bool dismiss();
  bool snooze(uint32_t now_ms);
  // Silences RINGING or SNOOZED without waiting for it to fire. Used by RESET
  // in run mode and when the alarm time is edited.
  void cancel();

  AlarmState state() const { return state_; }
  bool ringing() const { return state_ == ALARM_RINGING; }
  bool snoozed() const { return state_ == ALARM_SNOOZED; }

  // Seconds left on a snooze, 0 when not snoozing.
  uint16_t snoozeRemainingSeconds(uint32_t now_ms) const;

  // True while the buzzer should sound: ringing, and not yet past
  // ALARM_MAX_RING_MS. The state itself stays RINGING after the tone stops.
  bool toneActive(uint32_t now_ms) const;

 private:
  uint8_t hour_;
  uint8_t minute_;
  AlarmState state_;
  uint32_t snooze_until_ms_;
  uint32_t ring_start_ms_;
};

#endif  // ALARM_H

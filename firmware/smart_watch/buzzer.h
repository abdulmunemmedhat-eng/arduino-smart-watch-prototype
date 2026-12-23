/*
 * buzzer.h - non-blocking tone patterns for a passive/active buzzer.
 *
 * The legacy sketch drove the buzzer HIGH forever for an alarm, and used
 * delay(300) for a notification chirp. Here every pattern is a small state
 * machine clocked by update(), so nothing in the firmware ever waits.
 */
#ifndef BUZZER_H
#define BUZZER_H

#include <Arduino.h>

#include "config.h"

class Buzzer {
 public:
  void begin();
  void update(uint32_t now_ms);

  // Two short chirps (new notification).
  void notify(uint32_t now_ms);
  // Pulsed alarm tone while on; silences the buzzer when switched off.
  void setAlarm(bool on, uint32_t now_ms);
  void off();

  bool alarmOn() const { return alarm_on_; }
  bool toneOn() const { return tone_on_; }

 private:
  void drive(bool on);

  bool alarm_on_;
  bool tone_on_;
  uint32_t next_change_ms_;
  uint8_t beeps_left_;
};

#endif  // BUZZER_H

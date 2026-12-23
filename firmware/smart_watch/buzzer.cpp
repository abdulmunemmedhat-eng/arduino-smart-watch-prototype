#include "buzzer.h"

void Buzzer::begin() {
  pinMode(PIN_BUZZER, OUTPUT);
  alarm_on_ = false;
  tone_on_ = false;
  next_change_ms_ = 0;
  beeps_left_ = 0;
  drive(false);
}

void Buzzer::drive(bool on) {
#if BUZZER_ACTIVE_HIGH
  digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
#else
  digitalWrite(PIN_BUZZER, on ? LOW : HIGH);
#endif
}

void Buzzer::off() {
  alarm_on_ = false;
  beeps_left_ = 0;
  tone_on_ = false;
  drive(false);
}

void Buzzer::notify(uint32_t now_ms) {
  if (alarm_on_) return;  // the alarm owns the buzzer while it rings
  beeps_left_ = NOTIFY_BEEP_COUNT;
  tone_on_ = true;
  drive(true);
  next_change_ms_ = now_ms + NOTIFY_BEEP_MS;
}

void Buzzer::setAlarm(bool on, uint32_t now_ms) {
  if (on == alarm_on_) return;
  alarm_on_ = on;
  beeps_left_ = 0;
  tone_on_ = on;
  drive(on);
  next_change_ms_ = now_ms + (on ? ALARM_TONE_ON_MS : 0);
}

void Buzzer::update(uint32_t now_ms) {
  if (alarm_on_) {
    if ((int32_t)(now_ms - next_change_ms_) >= 0) {
      tone_on_ = !tone_on_;
      drive(tone_on_);
      next_change_ms_ = now_ms + (tone_on_ ? ALARM_TONE_ON_MS : ALARM_TONE_OFF_MS);
    }
    return;
  }

  if (beeps_left_ > 0) {
    if ((int32_t)(now_ms - next_change_ms_) >= 0) {
      tone_on_ = !tone_on_;
      drive(tone_on_);
      next_change_ms_ = now_ms + (tone_on_ ? NOTIFY_BEEP_MS : NOTIFY_GAP_MS);
      if (!tone_on_) beeps_left_--;  // one chirp finished
    }
    return;
  }

  if (tone_on_) {
    tone_on_ = false;
    drive(false);
  }
}

#include "alarm.h"

void Alarm::begin(uint32_t now_ms) {
  hour_ = DEFAULT_ALARM_HOUR;
  minute_ = DEFAULT_ALARM_MINUTE;
  state_ = ALARM_IDLE;
  snooze_until_ms_ = now_ms;
  ring_start_ms_ = now_ms;
}

void Alarm::setTime(uint8_t hours, uint8_t minutes) {
  const uint8_t new_hour = hours % 24;
  const uint8_t new_minute = minutes % 60;
  if (new_hour == hour_ && new_minute == minute_) return;  // nothing changed
  hour_ = new_hour;
  minute_ = new_minute;
  cancel();  // a pending ring/snooze belongs to the old time
}

void Alarm::update(uint32_t now_ms, uint8_t now_hour, uint8_t now_minute,
                   bool minute_changed) {
  if (state_ == ALARM_SNOOZED && (int32_t)(now_ms - snooze_until_ms_) >= 0) {
    state_ = ALARM_RINGING;
    ring_start_ms_ = now_ms;
    return;
  }
  if (state_ == ALARM_IDLE && minute_changed && now_hour == hour_ &&
      now_minute == minute_) {
    state_ = ALARM_RINGING;
    ring_start_ms_ = now_ms;
  }
}

bool Alarm::dismiss() {
  if (state_ != ALARM_RINGING) return false;
  state_ = ALARM_IDLE;
  return true;
}

bool Alarm::snooze(uint32_t now_ms) {
  if (state_ != ALARM_RINGING) return false;
  state_ = ALARM_SNOOZED;
  snooze_until_ms_ = now_ms + (uint32_t)ALARM_SNOOZE_MINUTES * 60000UL;
  return true;
}

void Alarm::cancel() {
  state_ = ALARM_IDLE;
}

bool Alarm::toneActive(uint32_t now_ms) const {
  if (state_ != ALARM_RINGING) return false;
  return (uint32_t)(now_ms - ring_start_ms_) < ALARM_MAX_RING_MS;
}

uint16_t Alarm::snoozeRemainingSeconds(uint32_t now_ms) const {
  if (state_ != ALARM_SNOOZED) return 0;
  int32_t left = (int32_t)(snooze_until_ms_ - now_ms);
  if (left <= 0) return 0;
  return (uint16_t)((left + 999L) / 1000L);
}

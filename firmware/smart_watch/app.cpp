#include "app.h"

#include <stdio.h>
#include <string.h>

namespace {
// Formats tenths of a degree as "-12.3" / "26.4" without using floats.
void formatTenths(char* out, size_t size, int16_t tenths) {
  int16_t whole = (int16_t)(tenths / 10);
  int16_t frac = (int16_t)(tenths % 10);
  if (frac < 0) frac = (int16_t)-frac;
  if (tenths < 0 && whole == 0) {
    snprintf(out, size, "-0.%d", (int)frac);
  } else {
    snprintf(out, size, "%d.%d", (int)whole, (int)frac);
  }
}
}  // namespace

void App::begin(uint32_t now_ms) {
  buttons_.begin(now_ms);
  display_.begin();
  buzzer_.begin();
  clock_.begin(now_ms);
  alarm_.begin(now_ms);
  sensor_.begin(now_ms);

  mode_ = MODE_RUN;
  screen_ = SCR_CLOCK;
  edit_hour_ = 0;
  edit_minute_ = 0;
  enter_hour_ = 0;
  enter_minute_ = 0;
  steps_ = 0;
  strncpy(notification_, "No message", sizeof(notification_) - 1);
  notification_[sizeof(notification_) - 1] = '\0';
  splash_start_ms_ = now_ms;
  splash_done_ = false;
  last_steps_save_ms_ = now_ms;
  for (uint8_t i = 0; i < BTN_COUNT; i++) last_repeat_ms_[i] = 0;

  PersistedState saved;
  if (storage_.load(saved)) {
    clock_.set(saved.hours, saved.minutes, saved.seconds);
    alarm_.setTime(saved.alarm_hour, saved.alarm_minute);
    steps_ = saved.steps;
  }
  saved_steps_ = steps_;

  display_.setLines("SMART WATCH", "RIMBERIO TECH");
}

void App::update(uint32_t now_ms) {
  buttons_.update(now_ms);

  ButtonEvent event;
  while (buttons_.poll(event)) handleEvent(event, now_ms);

  clock_.update(now_ms);
  sensor_.update(now_ms);

  const bool minute_changed = clock_.takeMinuteChanged();
  alarm_.update(now_ms, clock_.hours(), clock_.minutes(), minute_changed);
  buzzer_.setAlarm(alarm_.toneActive(now_ms), now_ms);

  // Persist the running clock every CLOCK_SAVE_INTERVAL_S of clock time, and
  // the step counter at most once per STEPS_SAVE_THROTTLE_MS.
  if (minute_changed && (clock_.secondsOfDay() % CLOCK_SAVE_INTERVAL_S) == 0) {
    saveNow(now_ms);
  }
  if (steps_ != saved_steps_ &&
      (uint32_t)(now_ms - last_steps_save_ms_) >= STEPS_SAVE_THROTTLE_MS) {
    saveNow(now_ms);
  }

  if (mode_ != MODE_RUN) autoRepeat(now_ms);
  buzzer_.update(now_ms);
  render(now_ms);
}

void App::handleEvent(const ButtonEvent& event, uint32_t now_ms) {
  if (alarm_.ringing()) {
    // While the alarm rings the buttons mean exactly one thing each.
    if (event.type != PRESS_SHORT) return;
    if (event.id == BTN_RESET) {
      alarm_.dismiss();
      buzzer_.off();
    } else if (event.id == BTN_STEP) {
      alarm_.snooze(now_ms);
      buzzer_.off();
    }
    return;
  }

  if (mode_ == MODE_RUN) {
    handleRunEvent(event, now_ms);
  } else {
    handleSetEvent(event, now_ms);
  }
}

void App::handleRunEvent(const ButtonEvent& event, uint32_t now_ms) {
  switch (event.id) {
    case BTN_SCREEN:
      if (event.type == PRESS_LONG) {
        mode_ = MODE_SET_TIME;
        edit_hour_ = clock_.hours();
        edit_minute_ = clock_.minutes();
        enter_hour_ = edit_hour_;
        enter_minute_ = edit_minute_;
      } else {
        screen_ = static_cast<Screen>((screen_ + 1) % SCR_COUNT);
      }
      break;

    case BTN_NOTIFY:
      if (event.type == PRESS_LONG) {
        mode_ = MODE_SET_ALARM;
        edit_hour_ = alarm_.hour();
        edit_minute_ = alarm_.minute();
        enter_hour_ = edit_hour_;
        enter_minute_ = edit_minute_;
      } else {
        strncpy(notification_, "Button alert", sizeof(notification_) - 1);
        notification_[sizeof(notification_) - 1] = '\0';
        screen_ = SCR_NOTIFY;
        buzzer_.notify(now_ms);
      }
      break;

    case BTN_STEP:
      if (event.type == PRESS_SHORT) {
        if (steps_ < STEPS_MAX) steps_++;
      } else {
        steps_ = 0;  // long press clears the step counter
        saveNow(now_ms);
      }
      break;

    case BTN_RESET:
      // Cancels a snoozed alarm too: a snooze must always have a way out.
      alarm_.cancel();
      buzzer_.off();
      break;

    default:
      break;
  }
}

void App::handleSetEvent(const ButtonEvent& event, uint32_t now_ms) {
  switch (event.id) {
    case BTN_STEP:
      // Auto-repeat already counted this press: do not count it twice on release.
      if (event.type == PRESS_SHORT && last_repeat_ms_[BTN_STEP] == 0) {
        edit_hour_ = (uint8_t)((edit_hour_ + 1) % 24);
      }
      break;
    case BTN_NOTIFY:
      if (event.type == PRESS_SHORT && last_repeat_ms_[BTN_NOTIFY] == 0) {
        edit_minute_ = (uint8_t)((edit_minute_ + 1) % 60);
      }
      break;
    case BTN_RESET:
      if (event.type == PRESS_SHORT) commitEdit(now_ms);
      break;
    case BTN_SCREEN:
      commitEdit(now_ms);  // short or long: leave the mode and keep the value
      break;
    default:
      break;
  }
}

void App::autoRepeat(uint32_t now_ms) {
  const ButtonId ids[2] = {BTN_STEP, BTN_NOTIFY};
  for (uint8_t i = 0; i < 2; i++) {
    const ButtonId id = ids[i];
    if (!buttons_.isDown(id)) {
      last_repeat_ms_[id] = 0;
      continue;
    }
    if (buttons_.heldMs(id, now_ms) < BTN_REPEAT_DELAY_MS) continue;

    const bool first = (last_repeat_ms_[id] == 0);
    if (!first && (uint32_t)(now_ms - last_repeat_ms_[id]) < BTN_REPEAT_RATE_MS) {
      continue;
    }
    last_repeat_ms_[id] = now_ms;

    if (id == BTN_STEP) {
      edit_hour_ = (uint8_t)((edit_hour_ + 1) % 24);
    } else {
      edit_minute_ = (uint8_t)((edit_minute_ + 1) % 60);
    }
  }
}

void App::commitEdit(uint32_t now_ms) {
  // Compare against the value the mode started with, not against the current
  // time: the clock keeps running while the set screen is open, so comparing
  // with "now" would look like an edit and move the time backwards.
  const bool edited = (edit_hour_ != enter_hour_) || (edit_minute_ != enter_minute_);

  if (edited) {
    if (mode_ == MODE_SET_TIME) {
      clock_.set(edit_hour_, edit_minute_, clock_.seconds());  // keep seconds
    } else if (mode_ == MODE_SET_ALARM) {
      alarm_.setTime(edit_hour_, edit_minute_);
    }
    saveNow(now_ms);
  }
  mode_ = MODE_RUN;
}

void App::saveNow(uint32_t now_ms) {
  PersistedState state;
  memset(&state, 0, sizeof(state));
  state.magic = STORAGE_MAGIC;
  state.version = STORAGE_VERSION;
  state.hours = clock_.hours();
  state.minutes = clock_.minutes();
  state.seconds = clock_.seconds();
  state.alarm_hour = alarm_.hour();
  state.alarm_minute = alarm_.minute();
  state.steps = steps_;

  storage_.save(state);
  saved_steps_ = steps_;
  last_steps_save_ms_ = now_ms;
}

void App::render(uint32_t now_ms) {
  if (!splash_done_) {
    // Unsigned difference: stays correct across the millis() rollover at
    // 2^32 ms (about 49.7 days), unlike a signed comparison.
    if ((uint32_t)(now_ms - splash_start_ms_) < SPLASH_MS) return;
    splash_done_ = true;
  }
  if (alarm_.ringing()) {
    char line0[24];
    snprintf(line0, sizeof(line0), "ALARM %02u:%02u RING", alarm_.hour(),
             alarm_.minute());
    display_.setLines(line0, "RST:off STEP:snz");
    return;
  }
  if (mode_ != MODE_RUN) {
    char line0[24];
    snprintf(line0, sizeof(line0), "%s %02u:%02u",
             mode_ == MODE_SET_TIME ? "SET TIME " : "SET ALARM", edit_hour_,
             edit_minute_);
    display_.setLines(line0, "STP+hr NTF+min");
    return;
  }
  renderRunning(now_ms);
}

void App::renderRunning(uint32_t now_ms) {
  char line0[24];
  char line1[24];

  switch (screen_) {
    case SCR_CLOCK:
      snprintf(line0, sizeof(line0), "TIME  %02u:%02u:%02u", clock_.hours(),
               clock_.minutes(), clock_.seconds());
      if (alarm_.snoozed()) {
        const uint16_t left_s = alarm_.snoozeRemainingSeconds(now_ms);
        snprintf(line1, sizeof(line1), "ALM %02u:%02u SNZ %um", alarm_.hour(),
                 alarm_.minute(), (unsigned)((left_s + 59) / 60));
      } else {
        snprintf(line1, sizeof(line1), "ALARM %02u:%02u", alarm_.hour(),
                 alarm_.minute());
      }
      break;

    case SCR_TEMP: {
      char value[10];
      formatTenths(value, sizeof(value), sensor_.tenths());
      snprintf(line0, sizeof(line0), "TEMP   %s C", value);
      snprintf(line1, sizeof(line1), "LM35 x%d avg", (int)TEMP_SAMPLES);
      break;
    }

    case SCR_NOTIFY:
      snprintf(line0, sizeof(line0), "NOTIFICATION");
      snprintf(line1, sizeof(line1), "%s", notification_);
      break;

    case SCR_STEPS:
    default:
      snprintf(line0, sizeof(line0), "STEPS     %u", (unsigned)steps_);
      snprintf(line1, sizeof(line1), "hold STEP: clr");
      break;
  }

  display_.setLines(line0, line1);
}

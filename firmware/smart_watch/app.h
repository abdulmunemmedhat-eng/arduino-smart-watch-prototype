/*
 * app.h - the application controller.
 *
 * App owns every module and is the only place that decides what a button
 * press means. Screens and modes are a small explicit state machine:
 *
 *        short SCREEN                       long SCREEN / long NOTIFY
 *   RUN ---------------> next screen    RUN ---------------------> SET_TIME / SET_ALARM
 *    ^                                     |  STEP +1h, NOTIFY +1m
 *    |            RESET or SCREEN          v
 *    +--------------------------------- commit (saved to EEPROM)
 *
 *   RUN --(alarm minute reached)--> RINGING --RESET--> IDLE
 *                                      \----STEP---> SNOOZED --(5 min)--> RINGING
 *
 * The class exposes read-only accessors so the host test harness can drive it
 * with a fake clock and assert on the LCD content.
 */
#ifndef APP_H
#define APP_H

#include <Arduino.h>

#include "alarm.h"
#include "buttons.h"
#include "buzzer.h"
#include "clock.h"
#include "config.h"
#include "display.h"
#include "sensor.h"
#include "storage.h"

enum Screen : uint8_t { SCR_CLOCK = 0, SCR_TEMP, SCR_NOTIFY, SCR_STEPS, SCR_COUNT };
enum Mode : uint8_t { MODE_RUN = 0, MODE_SET_TIME, MODE_SET_ALARM };

class App {
 public:
  void begin(uint32_t now_ms);
  void update(uint32_t now_ms);

  const Display& display() const { return display_; }
  const Clock& clock() const { return clock_; }
  const Alarm& alarm() const { return alarm_; }
  const TempSensor& sensor() const { return sensor_; }
  uint16_t steps() const { return steps_; }
  Mode mode() const { return mode_; }
  Screen screen() const { return screen_; }

 private:
  void handleEvent(const ButtonEvent& event, uint32_t now_ms);
  void handleRunEvent(const ButtonEvent& event, uint32_t now_ms);
  void handleSetEvent(const ButtonEvent& event, uint32_t now_ms);
  void autoRepeat(uint32_t now_ms);
  void commitEdit(uint32_t now_ms);
  void saveNow(uint32_t now_ms);
  void render(uint32_t now_ms);
  void renderRunning(uint32_t now_ms);

  Buttons buttons_;
  Clock clock_;
  Alarm alarm_;
  TempSensor sensor_;
  Display display_;
  Buzzer buzzer_;
  Storage storage_;

  Mode mode_;
  Screen screen_;
  uint8_t edit_hour_;
  uint8_t edit_minute_;
  // Value the edit started from, so "did the user change anything?" is
  // answered against the entry value and not against a clock that kept
  // running while the set screen was open.
  uint8_t enter_hour_;
  uint8_t enter_minute_;
  uint16_t steps_;
  char notification_[LCD_COLS + 1];
  uint32_t splash_start_ms_;
  bool splash_done_;
  uint32_t last_steps_save_ms_;
  uint16_t saved_steps_;
  uint32_t last_repeat_ms_[BTN_COUNT];
};

#endif  // APP_H

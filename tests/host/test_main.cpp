/*
 * test_main.cpp - host test suite for the Smart Watch firmware.
 *
 * The firmware modules are compiled for the PC against a small Arduino shim
 * (tests/host/shim), so the real logic - clock, debouncing, alarm state
 * machine, EEPROM persistence, rendering - runs unmodified under a fake clock
 * and fake pins. Nothing here talks to hardware.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Arduino.h"
#include "EEPROM.h"
#include "app.h"
#include "host_io.h"

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                     \
  do {                                                                  \
    ++g_checks;                                                         \
    if (!(cond)) {                                                      \
      ++g_failures;                                                     \
      printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);          \
    }                                                                   \
  } while (0)

// The LCD always holds 16 characters; compare the visible text without the
// right-hand space padding.
static const char* trimmed(const char* text, char* out, size_t size) {
  size_t n = strlen(text);
  while (n > 0 && text[n - 1] == ' ') --n;
  if (n >= size) n = size - 1;
  memcpy(out, text, n);
  out[n] = '\0';
  return out;
}

#define CHECK_LINE(actual, expected)                                          \
  do {                                                                        \
    char trimmed_buf_[24];                                                    \
    ++g_checks;                                                               \
    if (strcmp(trimmed((actual), trimmed_buf_, sizeof(trimmed_buf_)),          \
               (expected)) != 0) {                                            \
      ++g_failures;                                                           \
      printf("  FAIL %s:%d  expected \"%s\" got \"%s\"\n", __FILE__, __LINE__, \
             (expected), trimmed_buf_);                                       \
    }                                                                         \
  } while (0)

namespace {

const uint8_t kPins[BTN_COUNT] = {PIN_BTN_SCREEN, PIN_BTN_RESET, PIN_BTN_NOTIFY,
                                  PIN_BTN_STEP};

struct Rig {
  App app;
  uint32_t now = 0;

  void boot() {
    memset(host::g_pins, 0, sizeof(host::g_pins));
    memset(host::g_analog, 0, sizeof(host::g_analog));
    host::g_millis = 0;
    now = 0;
    app.begin(now);
    step(1400);  // let the splash expire
  }

  void step(uint32_t ms) {
    for (uint32_t t = 0; t < ms; t += 10) {
      now += 10;
      host::g_millis = now;
      app.update(now);
    }
  }

  void hold(ButtonId id, uint32_t ms) {
    host::g_pins[kPins[id]] = 1;
    step(ms);
    host::g_pins[kPins[id]] = 0;
    step(80);  // release debounce
  }

  void press(ButtonId id) { hold(id, 60); }
  void longPress(ButtonId id) { hold(id, BTN_LONG_PRESS_MS + 200); }

  const char* line0() const { return app.display().line(0); }
  const char* line1() const { return app.display().line(1); }
};

void parseClock(const char* text, int* hour, int* minute) {
  *hour = -1;
  *minute = -1;
  const char* colon = strchr(text, ':');
  if (!colon) return;
  *minute = atoi(colon + 1);
  int h = 0;
  const char* p = colon;
  while (p > text && p[-1] >= '0' && p[-1] <= '9') --p;
  h = atoi(p);
  *hour = h;
}

// Drives the real UI to set the clock: no back door into the module state.
void setClock(Rig& r, int hour, int minute) {
  r.longPress(BTN_SCREEN);
  for (int guard = 0; guard < 100; guard++) {
    int h, m;
    parseClock(r.line0(), &h, &m);
    if (h == hour) break;
    r.press(BTN_STEP);
  }
  for (int guard = 0; guard < 100; guard++) {
    int h, m;
    parseClock(r.line0(), &h, &m);
    if (m == minute) break;
    r.press(BTN_NOTIFY);
  }
  r.press(BTN_RESET);
}

void setAlarm(Rig& r, int hour, int minute) {
  r.longPress(BTN_NOTIFY);
  for (int guard = 0; guard < 100; guard++) {
    int h, m;
    parseClock(r.line0(), &h, &m);
    if (h == hour) break;
    r.press(BTN_STEP);
  }
  for (int guard = 0; guard < 100; guard++) {
    int h, m;
    parseClock(r.line0(), &h, &m);
    if (m == minute) break;
    r.press(BTN_NOTIFY);
  }
  r.press(BTN_RESET);
}

// ------------------------------------------------------------------- tests

void testClockTicks() {
  Rig r;
  r.boot();
  const uint32_t base = r.app.clock().secondsOfDay();
  r.step(1000);
  CHECK(r.app.clock().secondsOfDay() == base + 1);
  r.step(59000);
  CHECK(r.app.clock().secondsOfDay() == base + 60);
  CHECK(r.app.clock().seconds() == (base % 60));

  char expected[24];
  snprintf(expected, sizeof(expected), "TIME  %02u:%02u:%02u", r.app.clock().hours(),
           r.app.clock().minutes(), r.app.clock().seconds());
  CHECK_LINE(r.line0(), expected);
}

void testClockCatchesUpAfterLateUpdate() {
  Rig r;
  r.boot();
  const uint32_t base = r.app.clock().secondsOfDay();
  // Simulate a 7 second stall between two update() calls: the clock must
  // still advance by the full elapsed time instead of losing the ticks.
  r.now += 7000;
  host::g_millis = r.now;
  r.app.update(r.now);
  CHECK(r.app.clock().secondsOfDay() == base + 7);
}

void testMidnightRollover() {
  Rig r;
  r.boot();
  setClock(r, 23, 59);
  const uint32_t until_midnight = 86400UL - r.app.clock().secondsOfDay();
  CHECK(until_midnight > 0 && until_midnight <= 60);
  r.step((until_midnight - 1) * 1000UL);
  CHECK(r.app.clock().hours() == 23);
  CHECK(r.app.clock().minutes() == 59);
  CHECK(r.app.clock().seconds() == 59);
  r.step(1000);
  CHECK(r.app.clock().hours() == 0);
  CHECK(r.app.clock().minutes() == 0);
  CHECK(r.app.clock().seconds() == 0);
  CHECK_LINE(r.line0(), "TIME  00:00:00");
}

void testButtonDebounce() {
  Rig r;
  r.boot();
  // A bouncy press: the contact rattles for 20 ms before settling.
  for (int i = 0; i < 4; i++) {
    host::g_pins[PIN_BTN_STEP] = 1;
    r.step(5);
    host::g_pins[PIN_BTN_STEP] = 0;
    r.step(5);
  }
  host::g_pins[PIN_BTN_STEP] = 1;
  r.step(100);
  host::g_pins[PIN_BTN_STEP] = 0;
  r.step(100);
  CHECK(r.app.steps() == 1);  // exactly one step, not four
}

void testLongPressVersusShort() {
  Rig r;
  r.boot();
  r.press(BTN_STEP);
  CHECK(r.app.steps() == 1);
  r.longPress(BTN_STEP);  // long press clears the counter
  CHECK(r.app.steps() == 0);
}

void testScreenCycle() {
  Rig r;
  r.boot();
  CHECK(r.app.screen() == SCR_CLOCK);
  r.press(BTN_SCREEN);
  CHECK(r.app.screen() == SCR_TEMP);
  r.press(BTN_SCREEN);
  CHECK(r.app.screen() == SCR_NOTIFY);
  CHECK_LINE(r.line0(), "NOTIFICATION");
  r.press(BTN_SCREEN);
  CHECK(r.app.screen() == SCR_STEPS);
  r.press(BTN_SCREEN);
  CHECK(r.app.screen() == SCR_CLOCK);
}

void testNotificationChirpAndScreen() {
  Rig r;
  r.boot();
  r.press(BTN_NOTIFY);
  CHECK(r.app.screen() == SCR_NOTIFY);
  CHECK_LINE(r.line1(), "Button alert");
  CHECK(host::g_pins[PIN_BUZZER] == 1);  // chirp started immediately
  r.step(1000);                          // pattern must finish by itself
  CHECK(host::g_pins[PIN_BUZZER] == 0);
}

void testSetTimePersists() {
  Rig r;
  r.boot();
  setClock(r, 9, 30);
  CHECK(r.app.clock().hours() == 9);
  CHECK(r.app.clock().minutes() == 30);
  CHECK(r.app.mode() == MODE_RUN);
  CHECK(EEPROM.writes > 0);

  // A fresh boot (power cycle) must restore the saved time.
  Rig again;
  again.boot();
  CHECK(again.app.clock().hours() == 9);
  CHECK(again.app.clock().minutes() == 30);
}

void testClockKeepsRunningWhileSetting() {
  Rig r;
  r.boot();
  r.longPress(BTN_SCREEN);
  CHECK(r.app.mode() == MODE_SET_TIME);
  const uint8_t before = r.app.clock().seconds();
  r.step(3000);
  CHECK(r.app.clock().seconds() != before);  // no blocking set mode
  r.press(BTN_RESET);
}

void testAlarmRingsDismissAndNoRepeat() {
  Rig r;
  r.boot();
  setAlarm(r, 12, 6);
  setClock(r, 12, 5);
  r.step(60000);  // 12:05:59 -> 12:06:00
  CHECK(r.app.alarm().ringing());
  CHECK_LINE(r.line0(), "ALARM 12:06 RING");
  CHECK_LINE(r.line1(), "RST:off STEP:snz");

  // Pulsed tone, not a stuck HIGH level.
  int transitions = 0;
  int previous = host::g_pins[PIN_BUZZER];
  for (int i = 0; i < 120; i++) {
    r.step(50);
    if (host::g_pins[PIN_BUZZER] != previous) {
      ++transitions;
      previous = host::g_pins[PIN_BUZZER];
    }
  }
  CHECK(transitions >= 4);

  r.press(BTN_RESET);
  CHECK(!r.app.alarm().ringing());
  CHECK(host::g_pins[PIN_BUZZER] == 0);
  r.step(30000);  // still the same minute: must not ring again
  CHECK(!r.app.alarm().ringing());
}

void testAlarmSnooze() {
  Rig r;
  r.boot();
  setAlarm(r, 12, 6);
  setClock(r, 12, 5);
  r.step(60000);
  CHECK(r.app.alarm().ringing());

  r.press(BTN_STEP);
  CHECK(r.app.alarm().snoozed());
  CHECK(!r.app.alarm().ringing());
  CHECK(host::g_pins[PIN_BUZZER] == 0);
  CHECK(strncmp(r.line0(), "TIME  12:06", 11) == 0);

  // Snooze is 5 minutes: not ringing one minute later, ringing after five.
  r.step(4UL * 60000UL);
  CHECK(!r.app.alarm().ringing());
  r.step(62000);
  CHECK(r.app.alarm().ringing());
}

void testTemperatureOversampling() {
  Rig r;
  r.boot();
  host::g_analog[PIN_LM35 - A0] = 56;  // 56 counts * 5000 mV / 1024 = 273 mV = 27.3 C
  r.step(1000);
  CHECK(r.app.sensor().ready());
  CHECK(r.app.sensor().millivolts() == 273);
  CHECK(r.app.sensor().tenths() == 273);
  r.press(BTN_SCREEN);
  CHECK_LINE(r.line0(), "TEMP   27.3 C");
}

void testTemperatureAveragesOutNoise() {
  Rig r;
  r.boot();
  // Alternate between 54 and 58 counts; the average must sit in the middle
  // instead of following every noisy sample.
  for (int i = 0; i < 40; i++) {
    host::g_analog[PIN_LM35 - A0] = (i % 2 == 0) ? 54 : 58;
    r.step(50);
  }
  const int16_t tenths = r.app.sensor().tenths();
  CHECK(tenths >= 270 && tenths <= 276);
}

void testDisplayOnlyWritesOnChange() {
  Rig r;
  r.boot();
  r.press(BTN_SCREEN);  // temperature screen: static text, no seconds
  r.step(100);
  const uint32_t before = LiquidCrystal::writeCount;
  r.step(3000);
  CHECK(LiquidCrystal::writeCount == before);
}

void testStepsCountAndClear() {
  Rig r;
  r.boot();
  for (int i = 0; i < 5; i++) r.press(BTN_STEP);
  CHECK(r.app.steps() == 5);
  r.press(BTN_SCREEN);
  r.press(BTN_SCREEN);
  r.press(BTN_SCREEN);
  CHECK_LINE(r.line0(), "STEPS     5");
  r.longPress(BTN_STEP);
  CHECK(r.app.steps() == 0);
}

void testCorruptEepromFallsBackToDefaults() {
  memset(EEPROM.cells, 0x00, sizeof(EEPROM.cells));
  Rig r;
  r.boot();
  CHECK(r.app.clock().hours() == 0);
  CHECK(r.app.clock().minutes() == 0);
  CHECK(r.app.alarm().hour() == DEFAULT_ALARM_HOUR);
  CHECK(r.app.alarm().minute() == DEFAULT_ALARM_MINUTE);
  CHECK(r.app.steps() == 0);
}

void testEepromWriteBudget() {
  Rig r;
  r.boot();
  setClock(r, 12, 0);
  const uint32_t after_set = EEPROM.writes;
  printf("  [info] cell writes for one clock save: %u\n", (unsigned)after_set);
  CHECK(after_set >= 1 && after_set <= 12);
  r.step(30UL * 60000UL);  // 30 minutes of clock time
  const uint32_t writes = EEPROM.writes - after_set;
  // Three saves (10, 20, 30 minutes), each touching only the bytes that
  // changed: minutes, seconds and the checksum.
  printf("  [info] cell writes over 30 min: %u\n", (unsigned)writes);
  CHECK(writes >= 3 && writes <= 40);
}

void testStepsSavedOnThrottle() {
  Rig r;
  r.boot();
  for (int i = 0; i < 3; i++) r.press(BTN_STEP);
  r.step(STEPS_SAVE_THROTTLE_MS + 1000);
  Rig again;
  again.boot();
  CHECK(again.app.steps() == 3);
}

void testSplashExpiresAfterMillisRollover() {
  {
    Rig r;
    host::g_millis = 0x7FFF0000UL;
    r.now = host::g_millis;
    r.app.begin(r.now);
    CHECK_LINE(r.line0(), "SMART WATCH");
    r.step(1400);
    CHECK_LINE(r.line0(), "TIME  00:00:01");
  }
  {
    Rig r;
    host::g_millis = 0xFFFFF000UL;
    r.now = host::g_millis;
    r.app.begin(r.now);
    r.step(1400);
    CHECK_LINE(r.line0(), "TIME  00:00:01");
  }
}

void testLeavingSetTimeDoesNotMoveTheClockBack() {
  Rig r;
  r.boot();
  setClock(r, 9, 41);
  r.step(3000);
  const uint8_t seconds_before = r.app.clock().seconds();
  CHECK(seconds_before != 0);

  r.longPress(BTN_SCREEN);
  CHECK(r.app.mode() == MODE_SET_TIME);
  r.step(3000);
  r.press(BTN_RESET);

  CHECK(r.app.mode() == MODE_RUN);
  CHECK(r.app.clock().hours() == 9);
  CHECK(r.app.clock().minutes() == 41);
  CHECK(r.app.clock().seconds() != 0);
  CHECK(r.app.clock().seconds() >= seconds_before);
}

void testLeavingSetModeUnchangedWritesNothing() {
  Rig r;
  r.boot();
  setClock(r, 9, 41);
  const uint32_t writes_before = EEPROM.writes;
  r.longPress(BTN_SCREEN);
  r.press(BTN_RESET);
  CHECK(EEPROM.writes == writes_before);
}

void testSnoozeCanBeCancelled() {
  Rig r;
  r.boot();
  setAlarm(r, 12, 6);
  setClock(r, 12, 5);
  r.step(60000);
  CHECK(r.app.alarm().ringing());
  r.press(BTN_STEP);
  CHECK(r.app.alarm().snoozed());

  r.press(BTN_RESET);
  CHECK(r.app.alarm().state() == ALARM_IDLE);
  CHECK(host::g_pins[PIN_BUZZER] == 0);

  r.step(6UL * 60000UL);
  CHECK(!r.app.alarm().ringing());
}

void testAlarmSetTimeCancelsPendingRing() {
  Alarm a;
  a.begin(0);
  a.setTime(12, 6);
  a.update(1000, 12, 6, true);
  CHECK(a.ringing());

  a.setTime(12, 6);
  CHECK(a.ringing());

  a.setTime(7, 30);
  CHECK(a.state() == ALARM_IDLE);
}

void testHoldBetweenRepeatAndLongCountsOnce() {
  Rig r;
  r.boot();
  setClock(r, 0, 0);
  r.longPress(BTN_SCREEN);

  host::g_pins[PIN_BTN_STEP] = 1;
  r.step(900);
  int hour_before = 0;
  int minute = 0;
  parseClock(r.line0(), &hour_before, &minute);
  CHECK(hour_before >= 1);

  host::g_pins[PIN_BTN_STEP] = 0;
  r.step(200);
  int hour_after = 0;
  parseClock(r.line0(), &hour_after, &minute);
  CHECK(hour_after == hour_before);

  r.press(BTN_STEP);
  parseClock(r.line0(), &hour_after, &minute);
  CHECK(hour_after == (hour_before + 1) % 24);
}

void testAlarmToneStopsButStateStaysRinging() {
  Rig r;
  r.boot();
  setAlarm(r, 12, 6);
  setClock(r, 12, 5);
  r.step(60000);
  CHECK(r.app.alarm().ringing());

  r.step(ALARM_MAX_RING_MS + 5000);
  CHECK(r.app.alarm().ringing());
  CHECK(host::g_pins[PIN_BUZZER] == 0);
  CHECK(strncmp(r.line0(), "ALARM 12:06", 11) == 0);

  r.press(BTN_RESET);
  CHECK(!r.app.alarm().ringing());
}

void testLeavingSetModeAfterTimePassesKeepsCurrentTime() {
  Rig r;
  r.boot();
  setClock(r, 10, 2);
  while (r.app.clock().seconds() != 30) r.step(1000);  // enter at 10:02:30

  r.longPress(BTN_SCREEN);  // set mode, nothing edited
  CHECK(r.app.mode() == MODE_SET_TIME);
  r.step(120000);           // two minutes pass while the screen is open
  CHECK(r.app.clock().minutes() == 4);

  r.press(BTN_RESET);       // leave without touching anything
  CHECK(r.app.clock().hours() == 10);
  CHECK(r.app.clock().minutes() == 4);
  CHECK(r.app.clock().seconds() >= 30 && r.app.clock().seconds() <= 34);
}

}  // namespace

int main() {
  struct {
    const char* name;
    void (*fn)();
  } tests[] = {
      {"clock ticks", testClockTicks},
      {"clock catches up after a late update", testClockCatchesUpAfterLateUpdate},
      {"midnight rollover", testMidnightRollover},
      {"button debounce", testButtonDebounce},
      {"long press vs short press", testLongPressVersusShort},
      {"screen cycle", testScreenCycle},
      {"notification chirp", testNotificationChirpAndScreen},
      {"set time persists", testSetTimePersists},
      {"clock keeps running while setting", testClockKeepsRunningWhileSetting},
      {"alarm rings, dismiss, no repeat", testAlarmRingsDismissAndNoRepeat},
      {"alarm snooze", testAlarmSnooze},
      {"temperature oversampling", testTemperatureOversampling},
      {"temperature noise averaging", testTemperatureAveragesOutNoise},
      {"display writes only on change", testDisplayOnlyWritesOnChange},
      {"steps count and clear", testStepsCountAndClear},
      {"corrupt EEPROM defaults", testCorruptEepromFallsBackToDefaults},
      {"EEPROM write budget", testEepromWriteBudget},
      {"steps saved on throttle", testStepsSavedOnThrottle},
      {"splash expires after millis rollover", testSplashExpiresAfterMillisRollover},
      {"leaving set time does not move the clock back", testLeavingSetTimeDoesNotMoveTheClockBack},
      {"leaving set mode unchanged writes nothing", testLeavingSetModeUnchangedWritesNothing},
      {"snooze can be cancelled", testSnoozeCanBeCancelled},
      {"alarm setTime cancels a pending ring", testAlarmSetTimeCancelsPendingRing},
      {"hold between repeat and long counts once", testHoldBetweenRepeatAndLongCountsOnce},
      {"leaving set mode after time passes keeps current time", testLeavingSetModeAfterTimePassesKeepsCurrentTime},
      {"alarm tone stops, state stays ringing", testAlarmToneStopsButStateStaysRinging},
  };

  const int total = (int)(sizeof(tests) / sizeof(tests[0]));
  for (int i = 0; i < total; i++) {
    const int failures_before = g_failures;
    memset(EEPROM.cells, 0xFF, sizeof(EEPROM.cells));
    EEPROM.writes = 0;
    LiquidCrystal::writeCount = 0;
    tests[i].fn();
    printf("%-42s %s\n", tests[i].name,
           g_failures == failures_before ? "ok" : "FAILED");
  }

  printf("\n%d checks, %d failures, %d test cases\n", g_checks, g_failures,
         total);
  return g_failures == 0 ? 0 : 1;
}

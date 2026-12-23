// dump_screens.cpp - prints the LCD content of every screen, produced by the
// real firmware modules, so the docs images are generated from actual output
// instead of being hand-typed.
#include <stdio.h>
#include <string.h>

#include "Arduino.h"
#include "app.h"
#include "host_io.h"

static const uint8_t kPins[BTN_COUNT] = {PIN_BTN_SCREEN, PIN_BTN_RESET,
                                         PIN_BTN_NOTIFY, PIN_BTN_STEP};
static App app;
static uint32_t now = 0;

static void step(uint32_t ms) {
  for (uint32_t t = 0; t < ms; t += 10) {
    now += 10;
    host::g_millis = now;
    app.update(now);
  }
}
static void hold(ButtonId id, uint32_t ms) {
  host::g_pins[kPins[id]] = 1;
  step(ms);
  host::g_pins[kPins[id]] = 0;
  step(80);
}
static void press(ButtonId id) { hold(id, 60); }

static void emit(const char* name) {
  printf("%s|%s|%s\n", name, app.display().line(0), app.display().line(1));
}

int main() {
  memset(host::g_pins, 0, sizeof(host::g_pins));
  memset(host::g_analog, 0, sizeof(host::g_analog));
  host::g_analog[PIN_LM35 - A0] = 56;  // 27.3 C
  app.begin(0);
  emit("splash");
  step(1400);

  // Set the clock to 09:41 and the alarm to 07:30 through the real UI.
  hold(BTN_SCREEN, BTN_LONG_PRESS_MS + 200);
  emit("set_time");
  for (int i = 0; i < 100 && strncmp(app.display().line(0) + 10, "09:", 3) != 0; i++)
    press(BTN_STEP);
  for (int i = 0; i < 100 && strncmp(app.display().line(0) + 13, "41", 2) != 0; i++)
    press(BTN_NOTIFY);
  emit("set_time_done");
  press(BTN_RESET);

  hold(BTN_NOTIFY, BTN_LONG_PRESS_MS + 200);
  emit("set_alarm");
  for (int i = 0; i < 100 && strncmp(app.display().line(0) + 10, "07:", 3) != 0; i++)
    press(BTN_STEP);
  for (int i = 0; i < 100 && strncmp(app.display().line(0) + 13, "30", 2) != 0; i++)
    press(BTN_NOTIFY);
  emit("set_alarm_done");
  press(BTN_RESET);

  step(600);
  emit("clock");
  press(BTN_SCREEN);
  step(1000);
  emit("temp");
  press(BTN_SCREEN);
  press(BTN_NOTIFY);
  emit("notify");
  press(BTN_SCREEN);
  for (int i = 0; i < 6; i++) press(BTN_STEP);
  emit("steps");
  press(BTN_SCREEN);  // back to clock

  // Ring the alarm: set the clock one minute before the alarm time.
  hold(BTN_SCREEN, BTN_LONG_PRESS_MS + 200);
  for (int i = 0; i < 100 && strncmp(app.display().line(0) + 10, "07:", 3) != 0; i++)
    press(BTN_STEP);
  for (int i = 0; i < 100 && strncmp(app.display().line(0) + 13, "29", 2) != 0; i++)
    press(BTN_NOTIFY);
  press(BTN_RESET);
  step(61000);
  emit("ringing");
  press(BTN_STEP);  // snooze
  emit("snoozed");
  return 0;
}

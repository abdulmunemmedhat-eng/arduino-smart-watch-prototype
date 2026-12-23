/*
 * config.h - single place for every pin assignment and tunable constant.
 *
 * Smart Watch prototype (RIMBERIO TECH)
 * Target board: Arduino Uno (ATmega328P, 16 MHz)
 *
 * Nothing else in the firmware hard-codes a pin number or a timing value,
 * so re-wiring the prototype means editing this file only.
 */
#ifndef CONFIG_H
#define CONFIG_H

// ---------------------------------------------------------------- LCD 16x2
// HD44780-compatible display, 4-bit parallel mode.
// LiquidCrystal(rs, enable, d4, d5, d6, d7)
#define LCD_COLS 16
#define LCD_ROWS 2
#define PIN_LCD_RS 7
#define PIN_LCD_EN 6
#define PIN_LCD_D4 5
#define PIN_LCD_D5 4
#define PIN_LCD_D6 3
#define PIN_LCD_D7 2

// ----------------------------------------------------------------- Buttons
// PICSimLab's "Push Buttons" part pulls the pin HIGH while the button is
// held (it models an external pull-down resistor), so the firmware reads a
// press as HIGH. Set BUTTONS_ACTIVE_LOW to 1 for real hardware wired
// button-to-GND with the ATmega internal pull-up enabled.
#define BUTTONS_ACTIVE_LOW 0
#define PIN_BTN_SCREEN A5
#define PIN_BTN_RESET 8
#define PIN_BTN_NOTIFY 10
#define PIN_BTN_STEP 11

// Debounce window: a level must stay stable this long before it counts.
#define BTN_DEBOUNCE_MS 25
// How long a button must be held to produce a long-press event.
#define BTN_LONG_PRESS_MS 1500
// Auto-repeat while a button stays held (used in the set-time/alarm modes).
#define BTN_REPEAT_DELAY_MS 500
#define BTN_REPEAT_RATE_MS 150

// ------------------------------------------------------------------ Buzzer
#define PIN_BUZZER 9
#define BUZZER_ACTIVE_HIGH 1
// Alarm tone: pulsed, not a continuous 5 V level on the buzzer.
#define ALARM_TONE_ON_MS 500
#define ALARM_TONE_OFF_MS 500
// Notification chirp pattern.
#define NOTIFY_BEEP_MS 80
#define NOTIFY_GAP_MS 120
#define NOTIFY_BEEP_COUNT 2

// ----------------------------------------------------- Temperature (LM35)
#define PIN_LM35 A0
// LM35: 10 mV per degree Celsius, 0 V at 0 C.
#define LM35_MV_PER_C 10
// Arduino Uno ADC: 10 bit, AVcc reference (5 V on a USB-powered board).
#define ADC_REF_MV 5000
#define ADC_MAX 1024
// Oversampling: this many readings are averaged before converting.
#define TEMP_SAMPLES 16
// One ADC reading every TEMP_SAMPLE_INTERVAL_MS, so a full window takes
// TEMP_SAMPLES * TEMP_SAMPLE_INTERVAL_MS = 800 ms.
#define TEMP_SAMPLE_INTERVAL_MS 50
// Factory/sensor calibration trim in tenths of a degree (0.1 C units).
#define TEMP_OFFSET_TENTHS 0

// ------------------------------------------------------------------- Clock
#define CLOCK_TICK_MS 1000UL
// Persist the running time to EEPROM every 10 minutes of clock time.
// See README "EEPROM budget" for the wear calculation.
#define CLOCK_SAVE_INTERVAL_S 600UL

// ------------------------------------------------------------------- Alarm
// Default alarm used on a blank EEPROM (same 12:06 as the original build).
#define DEFAULT_ALARM_HOUR 12
#define DEFAULT_ALARM_MINUTE 6
#define ALARM_SNOOZE_MINUTES 5
// How long the tone keeps sounding before the alarm goes quiet on its own.
// The state stays RINGING (and the screen keeps showing it) until RESET.
#define ALARM_MAX_RING_MS 60000UL

// ------------------------------------------------------------- Persistence
#define STORAGE_MAGIC 0x5A
#define STORAGE_VERSION 1
#define STEPS_SAVE_THROTTLE_MS 300000UL
#define STEPS_MAX 9999U

// ------------------------------------------------------------------ Splash
#define SPLASH_MS 1200UL

#endif  // CONFIG_H

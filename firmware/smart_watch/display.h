/*
 * display.h - thin HD44780 wrapper that only writes what changed.
 *
 * The legacy sketch reprinted both lines on every pass through loop(), which
 * costs ~2 ms of blocking I2C-free but still slow parallel writes per call and
 * makes numbers visibly flicker. Here each line is built in a 17 byte buffer
 * and pushed to the panel only when its content actually differs.
 */
#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <LiquidCrystal.h>

#include "config.h"

class Display {
 public:
  Display() : lcd_(PIN_LCD_RS, PIN_LCD_EN, PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7) {}

  void begin();
  void setLines(const char* line0, const char* line1);
  void clear();

  // Current content of a line (always LCD_COLS characters, space padded).
  const char* line(uint8_t row) const { return shadow_[row]; }

 private:
  void writeLine(uint8_t row, const char* text);

  LiquidCrystal lcd_;
  char shadow_[LCD_ROWS][LCD_COLS + 1];
};

#endif  // DISPLAY_H

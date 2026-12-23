#include "display.h"

#include <string.h>

void Display::begin() {
  lcd_.begin(LCD_COLS, LCD_ROWS);
  for (uint8_t row = 0; row < LCD_ROWS; row++) {
    memset(shadow_[row], ' ', LCD_COLS);
    shadow_[row][LCD_COLS] = '\0';
  }
}

void Display::clear() {
  for (uint8_t row = 0; row < LCD_ROWS; row++) {
    memset(shadow_[row], ' ', LCD_COLS);
    shadow_[row][LCD_COLS] = '\0';
  }
  lcd_.clear();
}

void Display::writeLine(uint8_t row, const char* text) {
  char padded[LCD_COLS + 1];
  uint8_t i = 0;
  for (; i < LCD_COLS && text[i] != '\0'; i++) padded[i] = text[i];
  for (; i < LCD_COLS; i++) padded[i] = ' ';
  padded[LCD_COLS] = '\0';

  if (memcmp(padded, shadow_[row], LCD_COLS) == 0) return;  // nothing to do

  memcpy(shadow_[row], padded, LCD_COLS + 1);
  lcd_.setCursor(0, row);
  lcd_.print(padded);
}

void Display::setLines(const char* line0, const char* line1) {
  writeLine(0, line0);
  writeLine(1, line1);
}

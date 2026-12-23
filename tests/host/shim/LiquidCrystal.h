#ifndef HOST_LIQUIDCRYSTAL_H
#define HOST_LIQUIDCRYSTAL_H

#include <stdint.h>
#include <string.h>

// Records what the firmware writes, so tests can assert on the visible text
// and on how many times a line was actually pushed to the panel.
class LiquidCrystal {
 public:
  LiquidCrystal(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t) {
    resetBuffer();
  }

  void begin(uint8_t cols, uint8_t rows) {
    cols_ = cols > 20 ? 20 : cols;
    rows_ = rows > 4 ? 4 : rows;
    resetBuffer();
  }

  void clear() {
    resetBuffer();
    ++writeCount;
  }

  void setCursor(uint8_t col, uint8_t row) {
    col_ = col;
    row_ = row;
  }

  void print(const char* text) {
    while (*text && row_ < rows_ && col_ < cols_) {
      buffer_[row_][col_++] = *text++;
    }
    ++writeCount;
  }

  const char* rowText(uint8_t row) const { return buffer_[row]; }

  static void resetBufferStatic() {}
  void resetBuffer() {
    memset(buffer_, ' ', sizeof(buffer_));
    for (uint8_t r = 0; r < 4; r++) buffer_[r][20] = '\0';
    col_ = 0;
    row_ = 0;
  }

  static uint32_t writeCount;

 private:
  char buffer_[4][21];
  uint8_t cols_ = 16;
  uint8_t rows_ = 2;
  uint8_t col_ = 0;
  uint8_t row_ = 0;
};

#endif  // HOST_LIQUIDCRYSTAL_H

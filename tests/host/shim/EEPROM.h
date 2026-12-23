#ifndef HOST_EEPROM_H
#define HOST_EEPROM_H

#include <stdint.h>
#include <string.h>

// 1 KiB array with the Arduino EEPROM API, plus a write counter so tests can
// prove the firmware does not hammer the cells.
class EEPROMClass {
 public:
  uint8_t cells[1024];

  EEPROMClass() { memset(cells, 0xFF, sizeof(cells)); }

  uint8_t read(int address) const { return cells[address & 1023]; }
  void write(int address, uint8_t value) {
    cells[address & 1023] = value;
    ++writes;
  }

  // Arduino semantics: write only when the stored byte differs.
  void update(int address, uint8_t value) {
    if (cells[address & 1023] == value) return;
    cells[address & 1023] = value;
    ++writes;
  }

  template <typename T>
  T& get(int address, T& value) {
    memcpy(&value, &cells[address & 1023], sizeof(T));
    return value;
  }

  template <typename T>
  const T& put(int address, const T& value) {
    memcpy(&cells[address & 1023], &value, sizeof(T));
    ++writes;
    return value;
  }

  uint16_t length() const { return 1024; }

  static uint32_t writes;
};

extern EEPROMClass EEPROM;

#endif  // HOST_EEPROM_H

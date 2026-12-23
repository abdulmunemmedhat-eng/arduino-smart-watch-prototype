/*
 * storage.h - EEPROM persistence for time, alarm and step count.
 *
 * A record is guarded by a magic byte, a format version and a checksum, so a
 * blank or half-written EEPROM falls back to defaults instead of booting with
 * garbage. Writes are skipped when the content did not change, which keeps the
 * 100k-cycle-per-cell endurance well out of reach (see README).
 */
#ifndef STORAGE_H
#define STORAGE_H

#include <Arduino.h>
#include <EEPROM.h>

#include "config.h"

struct PersistedState {
  uint8_t magic;
  uint8_t version;
  uint8_t hours;
  uint8_t minutes;
  uint8_t seconds;
  uint8_t alarm_hour;
  uint8_t alarm_minute;
  uint16_t steps;
};

// On AVR every member is byte aligned (alignof(uint16_t) == 1), so the record
// payload is exactly 9 bytes; on a PC it would be 10 because of padding. Pin
// the AVR layout here, where the real target build checks it.
#if defined(__AVR__)
static_assert(sizeof(PersistedState) == 9,
              "PersistedState layout changed: update the EEPROM record size docs");
#endif

class Storage {
 public:
  // Returns false when the EEPROM holds no valid record (first boot).
  bool load(PersistedState& out);
  void save(const PersistedState& state);

 private:
  static uint8_t checksum(const PersistedState& state);
  static bool sameState(const PersistedState& a, const PersistedState& b);

  PersistedState cache_;
  bool cache_valid_;
};

#endif  // STORAGE_H

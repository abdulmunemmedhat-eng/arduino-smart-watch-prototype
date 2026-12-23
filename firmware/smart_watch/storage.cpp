#include "storage.h"

#include <string.h>

namespace {
// Stored record: the payload plus its checksum byte.
struct Record {
  PersistedState state;
  uint8_t check;
};
const int kBaseAddress = 0;
}  // namespace

uint8_t Storage::checksum(const PersistedState& state) {
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&state);
  uint8_t crc = 0xA5;
  for (size_t i = 0; i < sizeof(PersistedState); i++) {
    crc = (uint8_t)(((crc << 1) | (crc >> 7)) ^ bytes[i]);
  }
  return crc;
}

bool Storage::sameState(const PersistedState& a, const PersistedState& b) {
  return a.magic == b.magic && a.version == b.version &&
         a.hours == b.hours && a.minutes == b.minutes &&
         a.seconds == b.seconds && a.alarm_hour == b.alarm_hour &&
         a.alarm_minute == b.alarm_minute && a.steps == b.steps;
}

bool Storage::load(PersistedState& out) {
  Record record;
  EEPROM.get(kBaseAddress, record);

  if (record.state.magic != STORAGE_MAGIC) return false;
  if (record.state.version != STORAGE_VERSION) return false;
  if (record.check != checksum(record.state)) return false;
  // Range check: a corrupted-but-lucky checksum must not reach the clock.
  if (record.state.hours > 23 || record.state.minutes > 59 ||
      record.state.seconds > 59 || record.state.alarm_hour > 23 ||
      record.state.alarm_minute > 59 || record.state.steps > STEPS_MAX) {
    return false;
  }

  out = record.state;
  cache_ = record.state;
  cache_valid_ = true;
  return true;
}

void Storage::save(const PersistedState& state) {
  if (cache_valid_ && sameState(cache_, state)) return;  // no write, no wear

  Record record;
  memset(&record, 0, sizeof(record));
  record.state = state;
  record.check = checksum(state);

  // Byte-level update: EEPROM.update() only writes a cell whose value really
  // changed, so a save that only moved the seconds does not burn the cells
  // that stayed the same.
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&record);
  for (size_t i = 0; i < sizeof(Record); i++) {
    EEPROM.update(kBaseAddress + (int)i, bytes[i]);
  }

  cache_ = state;
  cache_valid_ = true;
}

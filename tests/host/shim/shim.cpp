#include "Arduino.h"
#include "EEPROM.h"
#include "LiquidCrystal.h"

uint32_t LiquidCrystal::writeCount = 0;
uint32_t EEPROMClass::writes = 0;

HostSerial Serial;
EEPROMClass EEPROM;

namespace host {
unsigned long g_millis = 0;
uint8_t g_pins[32];
int g_analog[8];
}  // namespace host

unsigned long millis() { return host::g_millis; }
unsigned long micros() { return host::g_millis * 1000UL; }
void delay(unsigned long ms) { host::g_millis += ms; }

void pinMode(uint8_t, uint8_t) {}
int digitalRead(uint8_t pin) { return host::g_pins[pin & 31] ? HIGH : LOW; }
void digitalWrite(uint8_t pin, uint8_t value) {
  if (pin < 32) host::g_pins[pin] = (value == HIGH) ? 1 : 0;
}
int analogRead(uint8_t pin) {
  const uint8_t index = (pin >= 14) ? (uint8_t)(pin - 14) : pin;
  return host::g_analog[index & 7];
}

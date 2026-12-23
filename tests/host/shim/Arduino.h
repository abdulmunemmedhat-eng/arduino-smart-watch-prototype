/*
 * Arduino.h - minimal host-side stand-in used only by the PC test harness.
 * It implements just the surface the firmware modules touch, backed by plain
 * arrays so a test can script pin levels, ADC values and time.
 */
#ifndef HOST_ARDUINO_H
#define HOST_ARDUINO_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define HIGH 0x1
#define LOW 0x0
#define INPUT 0x0
#define OUTPUT 0x1
#define INPUT_PULLUP 0x2

#define A0 14
#define A1 15
#define A2 16
#define A3 17
#define A4 18
#define A5 19

typedef uint8_t byte;

unsigned long millis();
unsigned long micros();
void delay(unsigned long ms);

void pinMode(uint8_t pin, uint8_t mode);
int digitalRead(uint8_t pin);
void digitalWrite(uint8_t pin, uint8_t value);
int analogRead(uint8_t pin);

struct HostSerial {
  void begin(unsigned long) {}
  void print(const char*) {}
  void println(const char*) {}
  void println(int) {}
};
extern HostSerial Serial;

#endif  // HOST_ARDUINO_H

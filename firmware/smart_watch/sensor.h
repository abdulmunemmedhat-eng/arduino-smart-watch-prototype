/*
 * sensor.h - LM35 temperature reading with oversampling.
 *
 * One ADC sample is noisy by roughly +/- 1 LSB (about 0.5 C here), so the
 * class keeps a ring buffer of TEMP_SAMPLES readings taken every
 * TEMP_SAMPLE_INTERVAL_MS and reports the average of the window. Averaging
 * N samples also buys log2(N) extra bits of resolution, which is why the
 * display can honestly show one decimal.
 *
 * Conversion: Vout = 10 mV/C, so temperature in tenths of a degree equals
 * the sensor voltage in millivolts. All of it is integer maths: no float,
 * no printf("%f") on AVR.
 */
#ifndef SENSOR_H
#define SENSOR_H

#include <Arduino.h>

#include "config.h"

class TempSensor {
 public:
  void begin(uint32_t now_ms);
  void update(uint32_t now_ms);

  // Average sensor voltage in millivolts.
  uint16_t millivolts() const { return millivolts_; }
  // Temperature in tenths of a degree Celsius (264 = 26.4 C).
  int16_t tenths() const { return tenths_; }
  // True once the averaging window is completely filled.
  bool ready() const { return samples_ >= TEMP_SAMPLES; }

 private:
  uint16_t window_[TEMP_SAMPLES];
  uint8_t index_;
  uint8_t samples_;
  uint32_t next_sample_ms_;
  uint16_t millivolts_;
  int16_t tenths_;
};

#endif  // SENSOR_H

#include "sensor.h"

void TempSensor::begin(uint32_t now_ms) {
  for (uint8_t i = 0; i < TEMP_SAMPLES; i++) window_[i] = 0;
  index_ = 0;
  samples_ = 0;
  next_sample_ms_ = now_ms;
  millivolts_ = 0;
  tenths_ = 0;
}

void TempSensor::update(uint32_t now_ms) {
  if ((int32_t)(now_ms - next_sample_ms_) < 0) return;
  next_sample_ms_ = now_ms + TEMP_SAMPLE_INTERVAL_MS;

  window_[index_] = (uint16_t)analogRead(PIN_LM35);
  index_ = (uint8_t)((index_ + 1) % TEMP_SAMPLES);
  if (samples_ < TEMP_SAMPLES) samples_++;

  uint32_t sum = 0;
  for (uint8_t i = 0; i < samples_; i++) sum += window_[i];

  // millivolts = (sum / samples) * ADC_REF_MV / ADC_MAX, kept in one step so
  // the integer division loses as little as possible.
  millivolts_ = (uint16_t)((sum * ADC_REF_MV) / ((uint32_t)samples_ * ADC_MAX));

  // 10 mV per degree, so millivolts == tenths of a degree.
  int32_t value = (int32_t)millivolts_ * 10L / LM35_MV_PER_C;
  value += TEMP_OFFSET_TENTHS;
  tenths_ = (int16_t)value;
}

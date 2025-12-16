#include "PH4502C.h"
#include <cmath>

namespace GAIT {

PH4502C::PH4502C(uint16_t ph_level_pin, uint16_t temp_pin,
                 const std::vector<DataPoint>& /*unused*/,
                 int reading_interval, int reading_count)
: _ph_level_pin(ph_level_pin),
  _temp_pin(temp_pin),
  _reading_interval(reading_interval),
  _reading_count(reading_count) { }

void PH4502C::init() {
  analogReadResolution(12);
  analogSetPinAttenuation(_ph_level_pin, ADC_11db); // ~0..3.3V span
  pinMode(_ph_level_pin, INPUT);

  // If you don't use temperature, pass 255 for _temp_pin
  if (_temp_pin != 255) {
    pinMode(_temp_pin, INPUT);
  }
}

void PH4502C::setup() { init(); }

float PH4502C::readADC() {
  float sum = 0.0f;
  for (int i = 0; i < _reading_count; ++i) {
    sum += analogRead(_ph_level_pin);
    delayMicroseconds(_reading_interval);
  }
  return sum / _reading_count;
}

float PH4502C::readVoltage() {
  float raw = readADC();                        // 0..4095
  return raw * (PH_VREF / 4095.0f);             // volts
}

static inline float clampPH(float ph) {
  if (!isfinite(ph)) return NAN;
  if (ph < 0)  return 0;
  if (ph > 14) return 14;
  return ph;
}

// --- Updated calibration logic based on your working Arduino formula ---
float PH4502C::getPHLevel() {
  float v = readVoltage(); // volts
  float ph = (1.429f * (v * v)) - (11.571f * v) + 25.543f;
  return clampPH(ph);
}

float PH4502C::getPHLevelSingle() {
  float v = analogRead(_ph_level_pin) * (PH_VREF / 4095.0f);
  float ph = (1.429f * (v * v)) - (11.571f * v) + 25.543f;
  return clampPH(ph);
}

int PH4502C::readTemp() {
  if (_temp_pin == 255) return -1;
  return analogRead(_temp_pin);
}

} // namespace GAIT

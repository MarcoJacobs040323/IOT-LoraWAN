#include "GravityTDS1.h"

namespace GAIT {

GravityTDS::GravityTDS(uint8_t pin, float vcc, uint16_t adcResolution)
  : pin(pin), vcc(vcc), adcResolution(adcResolution) { }

void GravityTDS::setup() {
  gravityTds.setPin(pin);
  gravityTds.setAref(vcc);               // ADC reference voltage (e.g. 3.3V)
  gravityTds.setAdcRange(adcResolution); // 4096 for ESP32 12-bit ADC
  gravityTds.begin();                    // initialize the library
}

float GravityTDS::getValue(float temperature) {
  gravityTds.setTemperature(temperature); // temperature compensation
  gravityTds.update();                    // sample and compute
  float rawTds = gravityTds.getTdsValue(); // uncalibrated TDS reading (ppm)

  // --- Single-Point Calibration Adjustment ---
  // You measured 227.8 ppm in a 342 ppm calibration solution,
  // so we multiply by a factor of ~1.50 to correct the readings.
  const float calibrationFactor = 1.50f;  // adjust slightly if needed after testing
  float calibratedTds = rawTds * calibrationFactor;

  return calibratedTds; // return corrected TDS in ppm
}

} // namespace GAIT

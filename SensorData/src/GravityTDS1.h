#ifndef GAIT_GRAVITYTDS1_H
#define GAIT_GRAVITYTDS1_H
#include <Arduino.h>
#include <cstdint>
#include <GravityTDS.h>

namespace GAIT {

class GravityTDS {
public:
  // pin: ADC pin; vcc: ADC reference (e.g. 3.3); adcResolution: e.g. 4096 for ESP32 12-bit
  GravityTDS(uint8_t pin, float vcc, uint16_t adcResolution);
  void  setup();
  float getValue(float temperature);  // returns TDS in ppm

private:
  uint8_t     pin;
  float       vcc;
  uint16_t    adcResolution;
  ::GravityTDS gravityTds;           // from the DFRobot library
};

} // namespace GAIT

#endif // GAIT_GRAVITYTDS1_H

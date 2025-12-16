#ifndef TURBIDITY_H
#define TURBIDITY_H

#include <Arduino.h>

namespace GAIT {

class Turbidity {
public:
    Turbidity();

    // Calibrated NTU value
    float getTurbidity();

    // Voltage reading
    float getVoltage();

    // Raw ADC reading (for debugging)
    int readRaw();

private:
    float readMedianADC();

    // Configuration
    float vRef;
    int adcResolution;
    int sampleCount;
    int sampleDelayMs;
};

} // namespace GAIT

#endif // TURBIDITY_H

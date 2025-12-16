#include "Turbidity.h"

#ifndef TURBIDITY_SENSOR_PIN
#define TURBIDITY_SENSOR_PIN 32
#endif

namespace GAIT {

// --- Calibration values based on your measurements ---
#define V_CLEAR 1.722f   // clear water -> 0 NTU
#define V_DIRTY 0.218f   // dirty water -> 1000 NTU
#define AIR_THRESHOLD_DELTA 0.05f  // volts above V_CLEAR = air

Turbidity::Turbidity()
    : vRef(3.3f),
      adcResolution(4095),
      sampleCount(11),
      sampleDelayMs(20) {
#ifdef ARDUINO_ARCH_ESP32
    analogSetPinAttenuation(TURBIDITY_SENSOR_PIN, ADC_11db);
    analogReadResolution(12);
#endif
}

// --- Read multiple ADC samples and return the median ---
float Turbidity::readMedianADC() {
    float samples[25];
    if (sampleCount > 25) sampleCount = 25;

    for (int i = 0; i < sampleCount; i++) {
        samples[i] = analogRead(TURBIDITY_SENSOR_PIN);
        delay(sampleDelayMs);
    }

    // Simple insertion sort for small array
    for (int i = 1; i < sampleCount; i++) {
        float key = samples[i];
        int j = i - 1;
        while (j >= 0 && samples[j] > key) {
            samples[j + 1] = samples[j];
            j--;
        }
        samples[j + 1] = key;
    }

    return samples[sampleCount / 2]; // median
}

// --- Convert ADC to voltage ---
float Turbidity::getVoltage() {
    float medianADC = readMedianADC();
    return medianADC * (vRef / adcResolution);
}

// --- Convert voltage to NTU using calibration ---
float Turbidity::getTurbidity() {
    float voltage = getVoltage();

    // Detect if sensor is in air
    if (voltage > (V_CLEAR + AIR_THRESHOLD_DELTA)) {
        return 0.0f; // not submerged
    }

    float ntu;
    if (voltage >= V_CLEAR) {
        ntu = 0.0f; // clear water
    } else if (voltage <= V_DIRTY) {
        ntu = 1000.0f; // dirty water
    } else {
        ntu = (V_CLEAR - voltage) * (1000.0f / (V_CLEAR - V_DIRTY));
    }

    if (ntu < 0.0f) ntu = 0.0f;
    return ntu;
}

// --- Raw ADC read for debugging ---
int Turbidity::readRaw() {
    long sum = 0;
    const uint8_t samples = 5;
    for (uint8_t i = 0; i < samples; i++) {
        sum += analogRead(TURBIDITY_SENSOR_PIN);
        delayMicroseconds(1000);
    }
    return (int)(sum / samples);
}

} // namespace GAIT

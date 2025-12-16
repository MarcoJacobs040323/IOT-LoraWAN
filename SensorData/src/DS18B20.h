#pragma once
#include <OneWire.h>
#include <DallasTemperature.h>

#ifndef DALLAS_TEMPERATURE_PIN
#define DALLAS_TEMPERATURE_PIN 25   // DS18B20 data pin on GPIO35
#endif

namespace GAIT {

class DS18B20 {
public:
    DS18B20();
    float getTemperature();

private:
    OneWire oneWire;
};

} // namespace GAIT

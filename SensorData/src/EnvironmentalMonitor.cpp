#if !defined(ESP32)
#pragma error("ESP32 only")
#endif
#include <vector>
#include <Arduino.h>
#include <Preferences.h>
#include "LoRaWAN.hpp"
#include "GPS.h"
#include "PH4502C.h"
#include "GravityTDS1.h"
#include "DS18B20.h"
#include "Turbidity.h"

RTC_DATA_ATTR uint16_t bootCount = 0;

// LoRaWAN node (keys/region/pins come from platformio.ini build flags)
static GAIT::LoRaWAN<RADIOLIB_LORA_MODULE> loRaWAN(
  RADIOLIB_LORA_REGION,
  RADIOLIB_LORAWAN_JOIN_EUI,
  RADIOLIB_LORAWAN_DEV_EUI,
  (uint8_t[16]){ RADIOLIB_LORAWAN_APP_KEY },
#ifdef RADIOLIB_LORAWAN_NWK_KEY
  (uint8_t[16]){ RADIOLIB_LORAWAN_NWK_KEY },
#else
  nullptr,
#endif
  RADIOLIB_LORA_MODULE_BITMAP
);

// --- PH calibration defaults ---
#ifndef PH4_ADC_VALUE
#define PH4_ADC_VALUE 2503
#endif
#ifndef PH7_ADC_VALUE
#define PH7_ADC_VALUE 2080
#endif
#ifndef PH10_ADC_VALUE
#define PH10_ADC_VALUE 1615
#endif

static const std::vector<GAIT::DataPoint> kPHcal = {
  { (double)PH4_ADC_VALUE,  4.00 },
  { (double)PH7_ADC_VALUE,  7.00 },
  { (double)PH10_ADC_VALUE, 10.01 }
};

// --- Sensor Objects ---
static GAIT::GPS gps(GPS_SERIAL_PORT, GPS_SERIAL_BAUD_RATE, GPS_SERIAL_CONFIG, GPS_SERIAL_RX_PIN, GPS_SERIAL_TX_PIN);
static GAIT::PH4502C ph4502c(PH4502C_PH_PIN, PH4502C_TEMPERATURE_PIN, kPHcal);
static GAIT::DS18B20 ds18B20;
static GAIT::GravityTDS gravityTDS(TDS_SENSOR_PIN, TDS_SENSOR_VCC, TDS_SENSOR_ADC_RESOLUTION);
static GAIT::Turbidity turbiditySensor;

// --- Helpers ---
static void print_wakeup_reason() {
  auto reason = esp_sleep_get_wakeup_cause();
  if (reason == ESP_SLEEP_WAKEUP_TIMER) {
    Serial.println(F("Wake from sleep"));
  } else {
    Serial.print(F("Wake not caused by deep sleep: "));
    Serial.println(reason);
  }
  Serial.print(F("Boot count (before increment): "));
  Serial.println(bootCount);
}

void gotoSleep(uint32_t seconds) {
  loRaWAN.goToSleep();
  gps.goToSleep();

  Serial.println(F("[APP] Go to sleep\n"));
  esp_sleep_enable_timer_wakeup(seconds * 1000ULL * 1000ULL);  // microseconds
  esp_deep_sleep_start();

  // Should never reach here unless deep sleep fails
  Serial.println(F("\n\n### Sleep failed, delaying 5 minutes then restart ###\n"));
  delay(5UL * 60UL * 1000UL);
  ESP.restart();
}

void setup() {
  Serial.begin(115200);
  while (!Serial) {}
  delay(1200);

  print_wakeup_reason();

  // --- Determine which sensor to read this cycle ---
  const uint8_t SENSOR_COUNT = 6; // 1–5 sensors + 6th info packet
  uint8_t currentSensor = (bootCount % SENSOR_COUNT) + 1; // now 1-based
  bootCount++; // increment AFTER determining current sensor

  Serial.print(F("[APP] Current sensor index = "));
  Serial.println(currentSensor);

  loRaWAN.setup(bootCount);

  loRaWAN.setDownlinkCB([](uint8_t fPort, uint8_t* payload, std::size_t size) {
    Serial.print(F("[APP] Downlink fPort="));
    Serial.print(fPort);
    Serial.print(F(", bytes="));
    for (size_t i = 0; i < size; i++) Serial.printf(" %02X", payload[i]);
    Serial.println();
  });

  std::string uplinkPayload = RADIOLIB_LORAWAN_PAYLOAD;
  uint8_t fPort = 221;

  Serial.println(F("[APP] Acquiring data and constructing LoRaWAN uplink"));

  switch (currentSensor) {

    case 1: { // GPS
      gps.setup();
      delay(250);
      if (gps.isValid()) {
        fPort = 1;
        uplinkPayload =
          std::to_string(gps.getLatitude())  + "," +
          std::to_string(gps.getLongitude()) + "," +
          std::to_string(gps.getAltitude())  + "," +
          std::to_string(gps.getHdop());
      } else {
        fPort = 221;
        uplinkPayload = "GPS:NAN";
      }
      Serial.println(F("[APP] Prepared GPS payload"));
    } break;

    case 2: { // Temperature
      delay(100);
      float temperature = ds18B20.getTemperature();
      fPort = 2;
      uplinkPayload = std::to_string(temperature);
      Serial.print(F("[APP] Prepared Temperature payload = "));
      Serial.println(uplinkPayload.c_str());
    } break;

    case 3: { // pH
    ph4502c.setup();
    delay(100);
    float raw = ph4502c.readADC();
    float voltPH = (raw * 3.3f) / 4095.0f;
    // Convert voltage to raw pH using your existing polynomial
    float ph_raw = 1.429f * (voltPH * voltPH) - (11.571f * voltPH) + 25.543f;
    // Apply linear calibration to the RAW pH value
    float ph = (-0.222222f * ph_raw) + 10.133333f;
    fPort = 3;
    uplinkPayload = std::to_string(ph);
    Serial.print(F("[APP] Prepared pH payload = "));
    Serial.println(uplinkPayload.c_str());
    } break;

    case 4: { // TDS
      gravityTDS.setup();
      delay(100);
      float tds = gravityTDS.getValue(25);
      fPort = 4;
      uplinkPayload = std::to_string(tds);
      Serial.print(F("[APP] Prepared TDS payload = "));
      Serial.println(uplinkPayload.c_str());
    } break;

    case 5: { // Turbidity
      delay(100);
      float turbidityValue = turbiditySensor.getTurbidity();
      fPort = 5;
      uplinkPayload = std::to_string(turbidityValue);
      Serial.print(F("[APP] Prepared Turbidity payload = "));
      Serial.println(uplinkPayload.c_str());
    } break;

    case 6: { // Info packet
      fPort = 221;
      uplinkPayload = "INFO:boot=" + std::to_string(bootCount);
      Serial.print(F("[APP] Prepared Info payload = "));
      Serial.println(uplinkPayload.c_str());
    } break;

    default: {
      fPort = 221;
      uplinkPayload = "ERR:bad_index";
      Serial.println(F("[APP] Bad sensor index - sending info port"));
    } break;
  }

  Serial.print(F("[APP] Final fPort = "));
  Serial.print(fPort);
  Serial.print(F(", payload = "));
  Serial.println(uplinkPayload.c_str());

  loRaWAN.setUplinkPayload(fPort, uplinkPayload);
}

void loop() {
  loRaWAN.loop();
}

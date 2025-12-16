#ifndef PH4502C_H
#define PH4502C_H

#include <Arduino.h>
#include <vector>

namespace GAIT {

struct DataPoint { double x; double y; }; // not used anymore, kept for API compatibility

#ifndef PH_VREF
#define PH_VREF 3.3f
#endif

#ifndef PH4502C_DEFAULT_READING_INTERVAL
#define PH4502C_DEFAULT_READING_INTERVAL 100
#endif

#ifndef PH4502C_DEFAULT_READING_COUNT
#define PH4502C_DEFAULT_READING_COUNT 10
#endif

class PH4502C {
public:
  PH4502C(uint16_t ph_level_pin,
          uint16_t temp_pin,
          const std::vector<DataPoint>& /*unused*/ = {},
          int reading_interval = PH4502C_DEFAULT_READING_INTERVAL,
          int reading_count    = PH4502C_DEFAULT_READING_COUNT);

  void  init();
  void  setup();

  float readADC();                 // averaged raw (0..4095)
  float readVoltage();             // averaged volts (0..Vref)
  float getPHLevel();              // averaged pH (uses volts)
  float getPHLevelSingle();        // single-shot pH (uses volts)
  int   readTemp();                // returns -1 if temp pin unused

private:
  uint16_t _ph_level_pin;
  uint16_t _temp_pin;              // set to 255 if not used
  int      _reading_interval;
  int      _reading_count;
};

} // namespace GAIT
#endif // PH4502C_H

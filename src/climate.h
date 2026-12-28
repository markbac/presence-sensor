// Temperature, humidity, light and CO2 over I2C.
#pragma once
#include <cstdint>

#include "settings_logic.h"

namespace Climates {
struct Values {
  float tempC, humidity, lux;       // corrected; NAN until first read
  float rawC, rawRh, chipC;         // as measured; the chip averaged over 5 minutes
  float takenOffC;                  // heat removed by the correction
  bool chipHot;
  int co2;                          // ppm, -1 until first read
};

uint8_t probe();                    // the I2C modules that answer now
void begin(uint8_t modules);
void poll();                        // never waits for a sensor
Values values(const Settings &s);
uint8_t faults();                   // modules that should answer but do not
}  // namespace Climates

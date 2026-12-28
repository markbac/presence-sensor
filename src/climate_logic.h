// Heat correction, change filters and the air quality level. No Arduino calls, so it is tested on the PC.
// Why the correction works this way: ADR-012 and docs/architecture/04_firmware.md.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdint>

struct Climate {
  float tempC, humidity;
  float takenOffC;  // how much heat was removed, before the offset
};

inline float saturationPressure(float c) { return 6.112f * std::exp(17.62f * c / (243.12f + c)); }

static constexpr float kMostHeatC = 6.0f;  // the most the correction takes off

// room = sensor - heatFactor x (chip - sensor) + offset, with humidity recalculated for the new temperature.
inline Climate correctHeat(float sensorC, float sensorRh, float chipC, float heatFactor, float offsetC) {
  float extra = std::isnan(chipC) ? 0.0f : std::max(0.0f, chipC - sensorC);
  float takenOff = std::min(kMostHeatC, heatFactor * extra);
  float room = sensorC - takenOff + offsetC;
  float humidity = sensorRh * saturationPressure(sensorC) / saturationPressure(room);
  return {room, std::clamp(humidity, 0.0f, 100.0f), takenOff};
}

struct HeatLearn {
  bool ok;
  float factor;
  const char *error;
};

// Works out the heat factor from a trusted thermometer, so that the corrected value, offset included, matches it.
inline HeatLearn learnHeat(float sensorC, float chipC, float referenceC, float offsetC, uint32_t uptimeS) {
  static constexpr uint32_t kWarmS = 7200;
  static constexpr float kLeastC = 5.0f, kHighest = 0.5f;
  bool warm = uptimeS >= kWarmS && chipC - sensorC >= kLeastC;  // false when either was never read
  if (!warm) return {false, 0.0f, "warmup"};
  float heatC = sensorC + offsetC - referenceC;
  float factor = heatC / (chipC - sensorC);
  if (!(factor >= 0.0f && factor <= kHighest && heatC <= kMostHeatC)) return {false, 0.0f, "range"};
  return {true, factor, nullptr};
}

// True for the first value and for a change of at least `step`.
inline bool worthSending(float last, float now, float step) {
  if (std::isnan(now)) return false;
  return std::isnan(last) || std::fabs(now - last) >= step;
}

// The Matter library refuses light below 1 lux.
inline float luxToSend(float lux) { return std::max(1.0f, lux); }

enum class AirLevel : uint8_t { Good = 1, Fair, Moderate, Poor, VeryPoor };  // Matter's values

inline AirLevel airLevel(uint16_t co2ppm) {
  if (co2ppm < 800) return AirLevel::Good;
  if (co2ppm < 1000) return AirLevel::Fair;
  if (co2ppm < 1400) return AirLevel::Moderate;
  if (co2ppm < 2000) return AirLevel::Poor;
  return AirLevel::VeryPoor;
}

// Light is judged in proportion: 10 %, and at least 1 lux.
inline bool luxWorthSending(float last, float now) {
  return worthSending(last, now, std::isnan(last) ? 1.0f : std::max(1.0f, last * 0.1f));
}

// CO2 in ppm, where -1 means never read: 50 ppm, or a new level.
inline bool co2WorthSending(int last, int now) {
  if (now < 0) return false;
  return last < 0 || std::abs(now - last) >= 50 ||
         airLevel(static_cast<uint16_t>(last)) != airLevel(static_cast<uint16_t>(now));
}

// Turns the settings into the commands that set up an LD2412. No Arduino calls, so it is tested on the PC.
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

#include "radar_frames.h"
#include "settings_logic.h"

static constexpr int kRadarSteps = 14;

// The furthest step in use, rounded up.
inline uint8_t lastStep(const Settings &s) {
  return static_cast<uint8_t>(std::min(kRadarSteps, (s.range_cm + s.radar_step_cm - 1) / s.radar_step_cm));
}

// One threshold for each step. Steps that touch the ignored band get 100, which nothing reaches.
inline std::vector<uint8_t> stepThresholds(const Settings &s, uint8_t threshold) {
  std::vector<uint8_t> out(kRadarSteps, threshold);
  if (!ignoreBandOn(s)) return out;
  for (int step = 0; step < kRadarSteps; ++step) {
    int from = step * s.radar_step_cm, to = from + s.radar_step_cm;
    if (from < s.ignore_to_cm && to > s.ignore_from_cm) out[step] = 100;
  }
  return out;
}

// The commands in order. The step and Bluetooth need the module to restart, so they are sent only when `full`.
inline std::vector<std::vector<uint8_t>> radarSetup(const Settings &s, bool full) {
  static constexpr uint8_t kTimeoutS = 5, kOutHighWhenPresent = 0;
  std::vector<std::vector<uint8_t>> out = {ld2412Command(0xFF, {1, 0})};
  if (full) {
    uint8_t code = s.radar_step_cm == 20 ? 0x03 : s.radar_step_cm == 50 ? 0x01 : 0x00;
    out.push_back(ld2412Command(0x01, {code, 0, 0, 0, 0, 0}));
  }
  out.push_back(ld2412Command(0x02, {1, lastStep(s), kTimeoutS, 0, kOutHighWhenPresent}));
  out.push_back(ld2412Command(0x03, stepThresholds(s, static_cast<uint8_t>(s.move_threshold))));
  out.push_back(ld2412Command(0x04, stepThresholds(s, static_cast<uint8_t>(s.still_threshold))));
  if (full) {
    out.push_back(ld2412Command(0xA4, {static_cast<uint8_t>(s.radar_bluetooth), 0}));
    out.push_back(ld2412Command(0xA3));  // the restart also closes configuration
  } else {
    out.push_back(ld2412Command(0xFE));
  }
  return out;
}

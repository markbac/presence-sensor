// Turns the settings into the commands that set up an LD2412 or an LD2420. No Arduino calls, so it is tested on the PC.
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

// The same for an LD2420. Its steps are always 70 cm, it has no Bluetooth, and it does not need to restart.
// Registers: 0 first step, 1 last step, 4 timeout, 0x10 and up the trigger level of each step, 0x20 and up the hold level.
inline std::vector<std::vector<uint8_t>> ld2420Setup(const Settings &s) {
  static constexpr int kSteps = 16, kStepCm = 70;
  static constexpr uint32_t kTimeoutS = 5, kUnreachable = 1000000;  // a level is at most 65535
  // The maker's own levels. The two threshold settings scale them, and their defaults leave them as they are.
  static constexpr uint32_t kTrigger[kSteps] = {60000, 30000, 400, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250, 250};
  static constexpr uint32_t kHold[kSteps] = {40000, 20000, 200, 200, 200, 200, 200, 150, 150, 100, 100, 100, 100, 100, 100, 100};
  const Settings usual;
  auto put = [](std::vector<uint8_t> &data, int number, uint32_t v) {
    data.insert(data.end(), {static_cast<uint8_t>(number), 0, static_cast<uint8_t>(v), static_cast<uint8_t>(v >> 8),
                             static_cast<uint8_t>(v >> 16), static_cast<uint8_t>(v >> 24)});
  };

  std::vector<uint8_t> range;
  put(range, 0, 0);
  put(range, 1, static_cast<uint32_t>((s.range_cm + kStepCm - 1) / kStepCm - 1));
  put(range, 4, kTimeoutS);
  std::vector<std::vector<uint8_t>> out = {ld2412Command(0xFF, {2, 0}), ld2412Command(0x07, range)};
  for (int step = 0; step < kSteps; ++step) {
    int from = step * kStepCm, to = from + kStepCm;
    bool ignored = ignoreBandOn(s) && from < s.ignore_to_cm && to > s.ignore_from_cm;
    std::vector<uint8_t> levels;
    put(levels, 0x10 + step, ignored ? kUnreachable : std::max<uint32_t>(1, kTrigger[step] * s.move_threshold / usual.move_threshold));
    put(levels, 0x20 + step, ignored ? kUnreachable : std::max<uint32_t>(1, kHold[step] * s.still_threshold / usual.still_threshold));
    out.push_back(ld2412Command(0x07, levels));
  }
  out.push_back(ld2412Command(0x12, {0, 0, 4, 0, 0, 0}));  // send readings as energy frames, not as text
  out.push_back(ld2412Command(0xFE));
  return out;
}

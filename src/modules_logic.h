// Which modules a unit has, and the Matter endpoints that follow. No Arduino calls, so it is tested on the PC.
// Why the list is saved: ADR-007.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

enum Module : uint8_t { LD2412 = 1, LD2450 = 2, SHT41 = 4, BH1750 = 8, VL53L1X = 16, SCD41 = 32, LD2420 = 64 };

// The radar that watches the room. An LD2420 may take the place of the LD2412 (ADR-022).
inline uint8_t radarOf(uint8_t list) { return list & LD2420 ? LD2420 : LD2412; }

// As shown by the status command, for modules and faults.
inline std::vector<std::string> moduleNames(uint8_t list) {
  static constexpr const char *kNames[] = {"ld2412", "ld2450", "sht41", "bh1750", "vl53l1x", "scd41", "ld2420"};
  std::vector<std::string> out;
  for (int bit = 0; bit < 7; ++bit)
    if (list & (1 << bit)) out.push_back(kNames[bit]);
  return out;
}

enum class Ep : uint8_t { Room, Temperature, Humidity, Light, Close, Air };

struct ModulePlan {
  bool ready;      // false: do not start Matter
  bool save;       // the list is new and should be saved
  uint8_t list;    // the modules this unit has
  uint8_t faults;  // the modules it should have but does not answer
};

// saved is 0 when nothing was ever saved. A saved list never changes here, only by the rescan command.
inline ModulePlan planModules(uint8_t saved, uint8_t found) {
  if (saved) return {true, false, saved, static_cast<uint8_t>(saved & ~found)};
  uint8_t missing = (radarOf(found) | SHT41) & ~found;
  return {missing == 0, missing == 0, found, missing};
}

// The order is fixed, because Matter numbers the endpoints as they are created.
inline std::vector<Ep> endpointsFor(uint8_t list, bool closeEnabled) {
  std::vector<Ep> eps = {Ep::Room, Ep::Temperature, Ep::Humidity};
  if (list & BH1750) eps.push_back(Ep::Light);
  if (closeEnabled) eps.push_back(Ep::Close);
  if (list & SCD41) eps.push_back(Ep::Air);
  return eps;
}

#include "climate.h"

#include <Arduino.h>
#include <Wire.h>

#include <cmath>

#include "climate_logic.h"
#include "modules_logic.h"
#include "sensor_math.h"

namespace {

constexpr uint8_t kSht41 = 0x44, kBh1750 = 0x23, kVl53l1x = 0x29, kScd41 = 0x62;
constexpr uint32_t kChipEveryMs = 5000;
constexpr float kChipAverageMs = 300000.0f, kHotC = 85.0f;

uint8_t modules = 0, failed = 0;
float rawC = NAN, rawRh = NAN, lux = NAN, chipC = NAN, chipNowC = NAN;
int co2 = -1;

// One sensor's timing: start a reading in one pass, collect it in a later one.
struct Task {
  uint32_t everyMs, readyMs;
  uint32_t startedMs = 0;
  bool waiting = false, everStarted = false;

  bool due(uint32_t now) const { return !waiting && (!everStarted || now - startedMs >= everyMs); }
  bool ready(uint32_t now) const { return waiting && now - startedMs >= readyMs; }
  void start(uint32_t now) {
    startedMs = now;
    waiting = everStarted = true;
  }
};
Task sht41{30000, 10};
Task bh1750{5000, 180};
uint32_t chipReadMs = 0;

bool send(uint8_t address, const uint8_t *bytes, size_t count) {
  Wire.beginTransmission(address);
  Wire.write(bytes, count);
  return Wire.endTransmission() == 0;
}

bool sendByte(uint8_t address, uint8_t byte) { return send(address, &byte, 1); }

bool receive(uint8_t address, uint8_t *bytes, size_t count) {
  if (Wire.requestFrom(address, count) != count) return false;
  return Wire.readBytes(bytes, count) == count;
}

bool answers(uint8_t address) { return send(address, nullptr, 0); }

void note(Module module, bool ok) {
  bool was = failed & module;
  if (ok) failed &= ~module;
  else failed |= module;
  if (was == !ok) return;
  Serial.printf("# %s: %s\n", moduleNames(module)[0].c_str(), ok ? "answers" : "does not answer");
}

void pollSht41(uint32_t now) {
  if (sht41.due(now)) {
    sht41.start(now);
    if (!sendByte(kSht41, 0xFD)) {
      sht41.waiting = false;
      note(SHT41, false);
    }
  } else if (sht41.ready(now)) {
    sht41.waiting = false;
    uint8_t bytes[6];
    note(SHT41, receive(kSht41, bytes, 6) && sht41Values(bytes, rawC, rawRh));
  }
}

// One reading at a time (command 20), so the sensor works again after its cable was pulled and refitted.
void pollBh1750(uint32_t now) {
  if (bh1750.due(now)) {
    bh1750.start(now);
    if (!sendByte(kBh1750, 0x20)) {
      bh1750.waiting = false;
      note(BH1750, false);
    }
  } else if (bh1750.ready(now)) {
    bh1750.waiting = false;
    uint8_t bytes[2];
    bool ok = receive(kBh1750, bytes, 2);
    if (ok) lux = bh1750Lux(bytes);
    note(BH1750, ok);
  }
}

void pollChip(uint32_t now) {
  if (!std::isnan(chipC) && now - chipReadMs < kChipEveryMs) return;
  chipReadMs = now;
  chipNowC = temperatureRead();
  if (std::isnan(chipNowC)) return;
  if (std::isnan(chipC)) chipC = chipNowC;
  else chipC += (chipNowC - chipC) * (kChipEveryMs / kChipAverageMs);
}

void openBus() {
  static bool open = false;
  if (open) return;
  open = true;
  Wire.begin(SDA, SCL, 100000);
  Wire.setTimeOut(20);  // a stuck bus must not hold up the loop
}

}  // namespace

uint8_t Climates::probe() {
  openBus();
  uint8_t found = 0;
  if (answers(kSht41)) found |= SHT41;
  if (answers(kBh1750)) found |= BH1750;
  if (answers(kVl53l1x)) found |= VL53L1X;
  if (answers(kScd41)) found |= SCD41;
  return found;
}

void Climates::begin(uint8_t list) {
  openBus();
  modules = list;
}

void Climates::poll() {
  uint32_t now = millis();
  if (modules & SHT41) pollSht41(now);
  if (modules & BH1750) pollBh1750(now);
  pollChip(now);
}

Climates::Values Climates::values(const Settings &s) {
  Values v{NAN, NAN, lux, rawC, rawRh, chipC, 0.0f, chipNowC > kHotC, co2};
  if (std::isnan(rawC)) return v;
  Climate room = correctHeat(rawC, rawRh, chipC, s.heat_factor, s.temp_offset_c);
  v.tempC = room.tempC;
  v.humidity = room.humidity;
  v.takenOffC = room.takenOffC;
  return v;
}

uint8_t Climates::faults() { return failed; }

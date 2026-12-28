#include <cstdint>
#include <vector>

#include "check.h"
#include "radar_setup.h"

using Bytes = std::vector<uint8_t>;
using Frames = std::vector<Bytes>;

static Bytes thresholds(uint8_t value) { return Bytes(14, value); }

static void testFullSetup() {
  Settings s;
  CHECK(radarSetup(s, true) == (Frames{
                                   ld2412Command(0xFF, {1, 0}),
                                   ld2412Command(0x01, {0x01, 0, 0, 0, 0, 0}),  // 50 cm steps
                                   ld2412Command(0x02, {1, 14, 5, 0, 0}),       // 700 cm is 14 steps; OUT high when present
                                   ld2412Command(0x03, thresholds(40)),
                                   ld2412Command(0x04, thresholds(30)),
                                   ld2412Command(0xA4, {0, 0}),
                                   ld2412Command(0xA3),
                               }));
}

static void testQuickSetupDoesNotRestart() {
  Settings s;
  s.move_threshold = 55;
  CHECK(radarSetup(s, false) == (Frames{
                                    ld2412Command(0xFF, {1, 0}),
                                    ld2412Command(0x02, {1, 14, 5, 0, 0}),
                                    ld2412Command(0x03, thresholds(55)),
                                    ld2412Command(0x04, thresholds(30)),
                                    ld2412Command(0xFE),
                                }));
}

static void testStepCodes() {
  Settings s;
  s.radar_step_cm = 20;
  CHECK(radarSetup(s, true)[1] == ld2412Command(0x01, {0x03, 0, 0, 0, 0, 0}));
  s.radar_step_cm = 75;
  CHECK(radarSetup(s, true)[1] == ld2412Command(0x01, {0x00, 0, 0, 0, 0, 0}));
}

static void testRange() {
  Settings s;
  s.range_cm = 310;
  CHECK(lastStep(s) == 7);  // rounded up
  s.range_cm = 300;
  CHECK(lastStep(s) == 6);
  s.radar_step_cm = 20;
  s.range_cm = 1050;
  CHECK(lastStep(s) == 14);
}

static void testIgnoredBand() {
  Settings s;
  s.ignore_from_cm = 200;
  s.ignore_to_cm = 300;
  Bytes expected = thresholds(40);
  expected[4] = expected[5] = 100;  // 200 to 250 and 250 to 300
  CHECK(radarSetup(s, false)[2] == ld2412Command(0x03, expected));
  s.ignore_from_cm = 220;
  s.ignore_to_cm = 230;
  expected = thresholds(40);
  expected[4] = 100;  // a step that is only partly in the band is ignored too
  CHECK(radarSetup(s, false)[2] == ld2412Command(0x03, expected));
}

static void testBluetooth() {
  Settings s;
  s.radar_bluetooth = 1;
  CHECK(radarSetup(s, true)[5] == ld2412Command(0xA4, {1, 0}));
}

int main() {
  testFullSetup();
  testQuickSetupDoesNotRestart();
  testStepCodes();
  testRange();
  testIgnoredBand();
  testBluetooth();
  return checkResult();
}

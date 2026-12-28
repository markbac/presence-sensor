#include <cmath>
#include <cstring>

#include "check.h"
#include "climate_logic.h"

static bool near(float a, float b, float within = 0.01f) { return std::fabs(a - b) <= within; }

static void testNoCorrection() {
  Climate c = correctHeat(21.5f, 48.0f, 45.0f, 0.0f, 0.0f);
  CHECK(near(c.tempC, 21.5f) && near(c.humidity, 48.0f) && near(c.takenOffC, 0.0f));
}

static void testHeat() {
  Climate c = correctHeat(22.0f, 45.0f, 42.0f, 0.10f, 0.0f);
  CHECK(near(c.tempC, 20.0f) && near(c.takenOffC, 2.0f));
}

static void testHumidityRises() { CHECK(near(correctHeat(22.0f, 45.0f, 42.0f, 0.10f, 0.0f).humidity, 50.9f, 0.5f)); }

static void testHumidityCap() { CHECK(correctHeat(22.0f, 95.0f, 42.0f, 0.10f, 0.0f).humidity == 100.0f); }

static void testCap() {
  Climate c = correctHeat(22.0f, 45.0f, 80.0f, 0.5f, 0.0f);
  CHECK(near(c.takenOffC, 6.0f) && near(c.tempC, 16.0f));
}

static void testColdChip() {
  Climate c = correctHeat(22.0f, 45.0f, 15.0f, 0.5f, 0.0f);
  CHECK(near(c.takenOffC, 0.0f) && near(c.tempC, 22.0f));
}

static void testChipNeverRead() {
  Climate c = correctHeat(22.0f, 45.0f, NAN, 0.1f, 0.0f);
  CHECK(near(c.tempC, 22.0f) && near(c.humidity, 45.0f));
}

static void testOffset() {
  Climate c = correctHeat(22.0f, 45.0f, 42.0f, 0.10f, -1.0f);
  CHECK(near(c.tempC, 19.0f) && near(c.takenOffC, 2.0f));
}

static void testLearn() {
  HeatLearn r = learnHeat(22.0f, 42.0f, 20.0f, 0.0f, 7200);
  CHECK(r.ok && near(r.factor, 0.10f, 0.001f));
}

static bool refused(const HeatLearn &r, const char *error) { return !r.ok && std::strcmp(r.error, error) == 0; }

static void testLearnEarly() {
  CHECK(refused(learnHeat(22.0f, 42.0f, 20.0f, 0.0f, 7199), "warmup"));
  CHECK(refused(learnHeat(22.0f, 26.0f, 21.0f, 0.0f, 7200), "warmup"));
  CHECK(refused(learnHeat(NAN, 42.0f, 20.0f, 0.0f, 7200), "warmup"));
}

static void testLearnRange() {
  CHECK(refused(learnHeat(22.0f, 42.0f, 23.0f, 0.0f, 7200), "range"));
  CHECK(refused(learnHeat(22.0f, 42.0f, 11.0f, 0.0f, 7200), "range"));
}

static void testLearnWithOffset() {
  HeatLearn r = learnHeat(22.0f, 42.0f, 20.0f, -1.0f, 7200);
  CHECK(r.ok && near(correctHeat(22.0f, 45.0f, 42.0f, r.factor, -1.0f).tempC, 20.0f));
}

static void testLearnBeyondCap() {
  CHECK(refused(learnHeat(28.0f, 48.0f, 20.0f, 0.0f, 7200), "range"));  // needs 8 C off, and 6 is the most
  CHECK(learnHeat(26.0f, 46.0f, 20.0f, 0.0f, 7200).ok);
}

static void testWorthSending() {
  CHECK(worthSending(NAN, 20.0f, 0.1f));
  CHECK(!worthSending(20.0f, 20.05f, 0.1f));
  CHECK(worthSending(20.0f, 20.15f, 0.1f));
  CHECK(worthSending(20.0f, 19.85f, 0.1f));
  CHECK(!worthSending(20.0f, NAN, 0.1f));
}

static void testLux() {
  CHECK(luxToSend(0.0f) == 1.0f);
  CHECK(luxToSend(0.4f) == 1.0f);
  CHECK(luxToSend(12.0f) == 12.0f);
}

static void testAir() {
  CHECK(airLevel(799) == AirLevel::Good);
  CHECK(airLevel(800) == AirLevel::Fair);
  CHECK(airLevel(999) == AirLevel::Fair);
  CHECK(airLevel(1000) == AirLevel::Moderate);
  CHECK(airLevel(1400) == AirLevel::Poor);
  CHECK(airLevel(2000) == AirLevel::VeryPoor);
}

static void testSendingLight() {
  CHECK(luxWorthSending(NAN, 0.0f));
  CHECK(!luxWorthSending(200.0f, 219.0f) && luxWorthSending(200.0f, 220.0f));  // 10 %
  CHECK(!luxWorthSending(2.0f, 2.8f) && luxWorthSending(2.0f, 3.0f));          // and at least 1 lux
  CHECK(!luxWorthSending(2.0f, NAN));
}

static void testSendingCo2() {
  CHECK(!co2WorthSending(-1, -1) && co2WorthSending(-1, 600));
  CHECK(!co2WorthSending(600, 649) && co2WorthSending(600, 650) && co2WorthSending(600, 550));
  CHECK(co2WorthSending(790, 805));  // from good to fair
  CHECK(!co2WorthSending(790, -1));
}

int main() {
  testSendingLight();
  testSendingCo2();
  testNoCorrection();
  testHeat();
  testHumidityRises();
  testHumidityCap();
  testCap();
  testColdChip();
  testChipNeverRead();
  testOffset();
  testLearn();
  testLearnEarly();
  testLearnRange();
  testLearnWithOffset();
  testLearnBeyondCap();
  testWorthSending();
  testLux();
  testAir();
  return checkResult();
}

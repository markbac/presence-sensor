#include <cstdint>
#include <cstring>
#include <vector>

#include "check.h"
#include "presence_logic.h"

static const uint16_t kHold = 30;

static void testRoomOnAtOnce() {
  RoomPresence room;
  CHECK(!room.update(false, 0, kHold));
  CHECK(room.update(true, 100, kHold));
}

static void testRoomHolds() {
  RoomPresence room;
  room.update(true, 0, kHold);
  CHECK(room.update(false, 29900, kHold));
  CHECK(!room.update(false, 30100, kHold));
}

static void testRoomFlicker() {
  RoomPresence room;
  bool everOff = false;
  for (uint32_t t = 0; t < 600000; t += 100) everOff |= !room.update(t % 5100 == 0, t, kHold);
  CHECK(!everOff);
}

static void testRoomWrap() {
  RoomPresence room;
  uint32_t start = 0xFFFFF000;
  room.update(true, start, kHold);
  CHECK(room.update(false, start + 29900, kHold));
  CHECK(!room.update(false, start + 30100, kHold));
}

// Runs the same distance every 100 ms, from `from` for `ms`, and returns the last answer.
static bool stay(ClosePresence &close, uint16_t cm, uint32_t from, uint32_t ms) {
  bool on = false;
  for (uint32_t t = 0; t <= ms; t += 100) on = close.update(cm, from + t, 100, 3, 30);
  return on;
}

static void testCloseNeeds3s() {
  ClosePresence close;
  CHECK(!stay(close, 80, 0, 2900));
  CHECK(close.update(80, 3100, 100, 3, 30));
}

static void testWalkPast() {
  ClosePresence close;
  CHECK(!stay(close, 80, 0, 2000));
  CHECK(!stay(close, 250, 2100, 10000));
  CHECK(!stay(close, 80, 12200, 2000));  // the first pass does not count towards the second
}

static void testCloseEdge() {
  ClosePresence close;
  CHECK(stay(close, 95, 0, 3500));
  CHECK(stay(close, 110, 3600, 600000));  // inside the extra 25 cm
  CHECK(stay(close, 125, 603700, 60000));
  CHECK(stay(close, 130, 663800, 29900));
  CHECK(!stay(close, 130, 693800, 300));
}

static void testCloseDropoutAtTheEdge() {
  ClosePresence close;
  CHECK(stay(close, 95, 0, 3500));
  CHECK(stay(close, 110, 3600, 5000));  // still sitting there, inside the extra 25 cm
  CHECK(stay(close, 0, 8700, 0));       // one reading without a target
  CHECK(stay(close, 110, 8800, 120000));
}

static void testCloseReturns() {
  ClosePresence close;
  CHECK(stay(close, 80, 0, 3500));
  CHECK(stay(close, 200, 3600, 29000));
  CHECK(stay(close, 80, 32700, 60000));
}

static void testCloseNoTarget() {
  ClosePresence close;
  CHECK(!stay(close, 0, 0, 10000));
  CHECK(stay(close, 80, 10100, 3500));
  CHECK(!stay(close, 0, 13700, 30100));
}

static void testCloseWrap() {
  ClosePresence close;
  uint32_t start = 0xFFFFFFF0;
  CHECK(!stay(close, 80, start, 2900));
  CHECK(close.update(80, start + 3100, 100, 3, 30));
}

static void testLearn() {
  std::vector<uint16_t> readings;
  for (int i = 0; i < 25; ++i) readings.push_back(85 + (i * 7) % 11);
  readings.push_back(0);  // no target: ignored
  LearnResult r = learnClose(readings);
  CHECK(r.ok && r.closeCm == 120);  // median 90, plus 30
}

static void testLearnFew() {
  std::vector<uint16_t> readings(19, 90);
  readings.insert(readings.end(), 30, 0);
  LearnResult r = learnClose(readings);
  CHECK(!r.ok && std::strcmp(r.error, "spread") == 0);
}

static void testLearnSpread() {
  std::vector<uint16_t> readings(13, 80);
  readings.insert(readings.end(), 12, 250);
  LearnResult r = learnClose(readings);
  CHECK(!r.ok && std::strcmp(r.error, "spread") == 0);
}

static void testLearnOneStray() {
  std::vector<uint16_t> readings(24, 90);
  readings.push_back(600);
  LearnResult r = learnClose(readings);
  CHECK(r.ok && r.closeCm == 120);
}

static void testLearnLimits() {
  CHECK(learnClose(std::vector<uint16_t>(25, 295)).closeCm == 300);
}

static void testLearnTooFar() {
  for (uint16_t cm : {301, 320, 500}) {
    LearnResult r = learnClose(std::vector<uint16_t>(25, cm));
    CHECK(!r.ok && std::strcmp(r.error, "range") == 0);
  }
  CHECK(learnClose(std::vector<uint16_t>(25, 300)).ok);
}

int main() {
  testRoomOnAtOnce();
  testRoomHolds();
  testRoomFlicker();
  testRoomWrap();
  testCloseNeeds3s();
  testWalkPast();
  testCloseEdge();
  testCloseDropoutAtTheEdge();
  testCloseReturns();
  testCloseNoTarget();
  testCloseWrap();
  testLearn();
  testLearnFew();
  testLearnSpread();
  testLearnOneStray();
  testLearnLimits();
  testLearnTooFar();
  return checkResult();
}

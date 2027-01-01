// Each board the firmware can be built for must use pins that are free on it.
#include "pins.h"

#include <set>

#include "check.h"

static std::set<int> used(const BoardPins &b) {
  return {b.radarOut, b.radarTx, b.radarRx, b.positionTx, b.positionRx, b.sda, b.scl, b.button};
}

static void testNoPinIsUsedTwice() {
  CHECK(used(kXiao).size() == 8);
  CHECK(used(kWaveshare).size() == 8);
  CHECK(used(kXiaoC5).size() == 8);
}

static void testXiaoMatchesTheCircuitBoard() {
  CHECK(kXiao.radarOut == 0 && kXiao.radarTx == 16 && kXiao.radarRx == 17);
  CHECK(kXiao.positionTx == 2 && kXiao.positionRx == 21);
  CHECK(kXiao.sda == 22 && kXiao.scl == 23 && kXiao.button == 19);
}

static void testXiaoC5UsesTheSamePlacesOnTheCircuitBoard() {
  // D0, D6, D7, D2, D3, D4, D5 and D8, as named in Seeed's pin map for the C5.
  CHECK(kXiaoC5.radarOut == 1 && kXiaoC5.radarTx == 11 && kXiaoC5.radarRx == 12);
  CHECK(kXiaoC5.positionTx == 25 && kXiaoC5.positionRx == 7);
  CHECK(kXiaoC5.sda == 23 && kXiaoC5.scl == 24 && kXiaoC5.button == 8);
  // 6 and 26 measure the battery, 13 and 14 are USB, 27 is the light and 28 BOOT.
  for (int taken : {6, 13, 14, 26, 27, 28}) CHECK(!used(kXiaoC5).count(taken));
}

static void testWaveshareLeavesItsOwnPartsAlone() {
  // 8 is the colour light, 9 BOOT, 12 and 13 USB, 16 and 17 the USB serial chip. 4, 5 and 15 are read at start-up.
  for (int taken : {4, 5, 8, 9, 12, 13, 15, 16, 17}) CHECK(!used(kWaveshare).count(taken));
}

static void testLightLevels() {
  CHECK(!kXiao.lightOnHigh);      // lit when the pin is low
  CHECK(!kXiaoC5.lightOnHigh);    // the same
  CHECK(kWaveshare.lightOnHigh);  // the colour light is lit by a high write
}

int main() {
  testNoPinIsUsedTwice();
  testXiaoMatchesTheCircuitBoard();
  testXiaoC5UsesTheSamePlacesOnTheCircuitBoard();
  testWaveshareLeavesItsOwnPartsAlone();
  testLightLevels();
  return checkResult();
}

#include "button_logic.h"
#include "check.h"

using Press = HoldButton::Press;

static void testLongHoldClears() {
  HoldButton b;
  CHECK(b.update(false, 0) == Press::None);
  CHECK(b.update(true, 1000) == Press::None);
  CHECK(b.update(true, 10999) == Press::None);
  CHECK(b.update(true, 11000) == Press::Clear);
  CHECK(b.update(true, 11001) == Press::None);   // once for each hold
  CHECK(b.update(false, 11100) == Press::None);  // and letting go does not also switch
}

static void testMediumHoldSwitches() {
  HoldButton b;
  b.update(false, 0);
  b.update(true, 1000);
  CHECK(b.update(true, 5000) == Press::None);  // only on letting go
  CHECK(b.update(false, 5100) == Press::SwitchMode);
  CHECK(b.update(false, 5200) == Press::None);
}

static void testShortPressDoesNothing() {
  HoldButton b;
  b.update(false, 0);
  b.update(true, 1000);
  CHECK(b.update(false, 3999) == Press::None);
}

static void testStuckFromPowerUp() {
  HoldButton b;
  CHECK(b.update(true, 0) == Press::None);
  CHECK(b.update(true, 60000) == Press::None);  // a shorted pin must never clear the pairing
  CHECK(b.update(false, 60100) == Press::None);
}

static void testTimerWraps() {
  HoldButton b;
  b.update(false, 0xFFFFF000u);
  b.update(true, 0xFFFFFF00u);
  CHECK(b.update(true, 0x10) == Press::None);
  CHECK(b.update(true, 0xFFFFFF00u + 10000) == Press::Clear);
}

static void testLight() {
  HoldButton b;
  b.update(false, 0);
  CHECK(!b.light(0));
  b.update(true, 1000);
  CHECK(!b.light(2000));                       // too short to do anything yet
  CHECK(b.light(4000) && !b.light(4250));      // blinking: let go now to switch
  b.update(true, 11000);
  CHECK(b.light(11000) && b.light(11250));     // steady: cleared
  b.update(false, 11500);
  CHECK(!b.light(11500));
}

int main() {
  testLongHoldClears();
  testMediumHoldSwitches();
  testShortPressDoesNothing();
  testStuckFromPowerUp();
  testTimerWraps();
  testLight();
  return checkResult();
}

#include <cmath>
#include <cstdint>

#include "check.h"
#include "sensor_math.h"

static bool near(float a, float b, float within = 0.01f) { return std::fabs(a - b) <= within; }

static void testCrc() {
  const uint8_t example[] = {0xBE, 0xEF};  // from the SHT4x and SCD4x data sheets
  CHECK(sensirionCrc(example) == 0x92);
}

static void testSht41() {
  uint8_t bytes[6] = {0x66, 0x66, 0, 0x72, 0xB0, 0};
  bytes[2] = sensirionCrc(bytes);
  bytes[5] = sensirionCrc(bytes + 3);
  float c = 0, rh = 0;
  CHECK(sht41Values(bytes, c, rh));
  CHECK(near(c, 25.0f) && near(rh, 50.0f, 0.02f));  // 0.4 of the range, and 0.448 of it
}

static void testSht41Limits() {
  uint8_t bytes[6] = {0x66, 0x66, 0, 0x00, 0x00, 0};
  bytes[2] = sensirionCrc(bytes);
  bytes[5] = sensirionCrc(bytes + 3);
  float c = 0, rh = 0;
  CHECK(sht41Values(bytes, c, rh) && rh == 0.0f);  // the formula gives -6 %
}

static void testBadCrcChangesNothing() {
  uint8_t bytes[6] = {0x66, 0x66, 0, 0x72, 0xB0, 0};
  bytes[2] = sensirionCrc(bytes);
  bytes[5] = sensirionCrc(bytes + 3) ^ 1;
  float c = 1, rh = 2;
  CHECK(!sht41Values(bytes, c, rh) && c == 1 && rh == 2);
}

static void testBh1750() {
  const uint8_t dark[] = {0, 0}, room[] = {0x00, 0x90};
  CHECK(bh1750Lux(dark) == 0.0f);
  CHECK(near(bh1750Lux(room), 120.0f));
}

static void testScd41() {
  uint8_t bytes[3] = {0x01, 0xF4, 0};
  bytes[2] = sensirionCrc(bytes);
  uint16_t word = 0;
  CHECK(sensirionWord(bytes, word) && word == 500);
  bytes[2] ^= 0xFF;
  CHECK(!sensirionWord(bytes, word));
}

int main() {
  testCrc();
  testSht41();
  testSht41Limits();
  testBadCrcChangesNothing();
  testBh1750();
  testScd41();
  return checkResult();
}

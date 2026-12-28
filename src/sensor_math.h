// Sensor bytes to values. No Arduino calls, so it is tested on the PC.
#pragma once
#include <algorithm>
#include <cstdint>

// The checksum of the SHT41 and SCD41: polynomial 31, start FF, over two bytes.
inline uint8_t sensirionCrc(const uint8_t *twoBytes) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < 2; ++i) {
    crc ^= twoBytes[i];
    for (int bit = 0; bit < 8; ++bit) crc = static_cast<uint8_t>((crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1);
  }
  return crc;
}

// Two bytes and their checksum. False, with `out` unchanged, when they do not match.
inline bool sensirionWord(const uint8_t *threeBytes, uint16_t &out) {
  if (sensirionCrc(threeBytes) != threeBytes[2]) return false;
  out = static_cast<uint16_t>(threeBytes[0] << 8 | threeBytes[1]);
  return true;
}

inline bool sht41Values(const uint8_t *sixBytes, float &tempC, float &humidity) {
  uint16_t t = 0, rh = 0;
  if (!sensirionWord(sixBytes, t) || !sensirionWord(sixBytes + 3, rh)) return false;
  tempC = -45.0f + 175.0f * t / 65535.0f;
  humidity = std::clamp(-6.0f + 125.0f * rh / 65535.0f, 0.0f, 100.0f);
  return true;
}

inline float bh1750Lux(const uint8_t *twoBytes) { return (twoBytes[0] << 8 | twoBytes[1]) / 1.2f; }

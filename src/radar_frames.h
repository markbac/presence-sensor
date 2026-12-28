// Radar bytes to readings, and command bytes. No Arduino calls, so it is tested on the PC.
// Formats: docs/api/00_interfaces.md.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

struct RadarReading {
  bool moving, still;
  uint16_t movingCm, stillCm;
  uint8_t movingEnergy, stillEnergy;

  bool any() const { return moving || still; }

  // The nearer of the valid targets. 0 when there is none.
  uint16_t nearestCm() const {
    uint16_t a = moving ? movingCm : 0, b = still ? stillCm : 0;
    if (a == 0) return b;
    if (b == 0) return a;
    return a < b ? a : b;
  }
};

struct Position {
  int16_t xMm, yMm, speedCmS;
  bool present;
};

namespace radar_detail {

inline uint16_t u16(const uint8_t *p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }

// Holds the bytes of one frame. Dropping one byte at a time finds the next header after bad data.
class FrameBuffer {
 public:
  static constexpr size_t kSize = 64;

  void push(uint8_t b) {
    if (size_ == kSize) drop(1);
    data_[size_++] = b;
  }
  void drop(size_t n) {
    std::memmove(data_, data_ + n, size_ - n);
    size_ -= n;
  }
  // True when the bytes so far, up to 4, match the header.
  bool headerFits(const uint8_t (&header)[4]) const {
    return std::memcmp(data_, header, size_ < 4 ? size_ : 4) == 0;
  }
  size_t size() const { return size_; }
  const uint8_t *data() const { return data_; }

 private:
  uint8_t data_[kSize] = {};
  size_t size_ = 0;
};

}  // namespace radar_detail

class Ld2412Parser {
 public:
  // True when this byte completes a good frame, which is then in `out`.
  bool feed(uint8_t b, RadarReading &out) {
    static constexpr uint8_t kHeader[4] = {0xF4, 0xF3, 0xF2, 0xF1};
    static constexpr uint8_t kFooter[4] = {0xF8, 0xF7, 0xF6, 0xF5};
    static constexpr size_t kAround = 10;   // header, length and footer
    static constexpr size_t kShortest = 11;  // the data of a normal reading
    buffer_.push(b);
    while (buffer_.size() > 0) {
      const uint8_t *d = buffer_.data();
      if (!buffer_.headerFits(kHeader)) { buffer_.drop(1); continue; }
      if (buffer_.size() < 6) return false;
      size_t length = radar_detail::u16(d + 4);
      if (length < kShortest || length + kAround > buffer_.kSize) { buffer_.drop(1); continue; }
      if (buffer_.size() < length + kAround) return false;
      const uint8_t *data = d + 6;
      bool good = std::memcmp(data + length, kFooter, 4) == 0 && (data[0] == 0x01 || data[0] == 0x02) &&
                  data[1] == 0xAA && data[2] <= 3 && data[length - 2] == 0x55 && data[length - 1] == 0x00;
      if (good && (data[2] & 1)) good = possible(data + 3);
      if (good && (data[2] & 2)) good = possible(data + 6);
      if (!good) { buffer_.drop(1); continue; }
      out.moving = data[2] & 1;
      out.still = data[2] & 2;
      out.movingCm = radar_detail::u16(data + 3);
      out.movingEnergy = data[5];
      out.stillCm = radar_detail::u16(data + 6);
      out.stillEnergy = data[8];
      buffer_.drop(length + kAround);
      return true;
    }
    return false;
  }

 private:
  // Distance and energy of one target. The module reports at most 14 steps of 75 cm.
  static bool possible(const uint8_t *target) {
    static constexpr uint16_t kFurthestCm = 1200;
    static constexpr uint8_t kStrongest = 100;
    return radar_detail::u16(target) <= kFurthestCm && target[2] <= kStrongest;
  }

  radar_detail::FrameBuffer buffer_;
};

struct CommandReply {
  uint8_t command;
  bool ok;
};

// Reads the LD2412's answers to commands. They arrive between readings, so both parsers see every byte.
class Ld2412ReplyParser {
 public:
  bool feed(uint8_t b, CommandReply &out) {
    static constexpr uint8_t kHeader[4] = {0xFD, 0xFC, 0xFB, 0xFA};
    static constexpr uint8_t kFooter[4] = {0x04, 0x03, 0x02, 0x01};
    static constexpr size_t kAround = 10;
    static constexpr size_t kShortest = 4;  // command and status
    buffer_.push(b);
    while (buffer_.size() > 0) {
      const uint8_t *d = buffer_.data();
      if (!buffer_.headerFits(kHeader)) { buffer_.drop(1); continue; }
      if (buffer_.size() < 6) return false;
      size_t length = radar_detail::u16(d + 4);
      if (length < kShortest || length + kAround > buffer_.kSize) { buffer_.drop(1); continue; }
      if (buffer_.size() < length + kAround) return false;
      bool good = std::memcmp(d + 6 + length, kFooter, 4) == 0 && d[7] == 0x01;
      if (!good) { buffer_.drop(1); continue; }
      out.command = d[6];
      out.ok = radar_detail::u16(d + 8) == 0;
      buffer_.drop(length + kAround);
      return true;
    }
    return false;
  }

 private:
  radar_detail::FrameBuffer buffer_;
};

class Ld2450Parser {
 public:
  bool feed(uint8_t b, Position (&out)[3]) {
    static constexpr uint8_t kHeader[4] = {0xAA, 0xFF, 0x03, 0x00};
    static constexpr size_t kFrame = 30;
    buffer_.push(b);
    while (buffer_.size() > 0) {
      const uint8_t *d = buffer_.data();
      if (!buffer_.headerFits(kHeader)) { buffer_.drop(1); continue; }
      if (buffer_.size() < kFrame) return false;
      if (d[28] != 0x55 || d[29] != 0xCC) { buffer_.drop(1); continue; }
      for (int i = 0; i < 3; ++i) out[i] = target(d + 4 + 8 * i);
      buffer_.drop(kFrame);
      return true;
    }
    return false;
  }

 private:
  // The top bit set means positive, which is not two's complement.
  static int16_t signedValue(const uint8_t *p) {
    uint16_t v = radar_detail::u16(p);
    int16_t size = static_cast<int16_t>(v & 0x7FFF);
    return (v & 0x8000) ? size : static_cast<int16_t>(-size);
  }
  static Position target(const uint8_t *p) {
    static constexpr uint8_t kEmpty[8] = {};
    if (std::memcmp(p, kEmpty, 8) == 0) return Position{0, 0, 0, false};
    return Position{signedValue(p), signedValue(p + 2), signedValue(p + 4), true};
  }

  radar_detail::FrameBuffer buffer_;
};

inline std::vector<uint8_t> ld2412Command(uint8_t cmd, const std::vector<uint8_t> &data = {}) {
  size_t length = data.size() + 2;
  std::vector<uint8_t> out = {0xFD, 0xFC, 0xFB, 0xFA, static_cast<uint8_t>(length & 0xFF),
                              static_cast<uint8_t>(length >> 8), cmd, 0x00};
  out.insert(out.end(), data.begin(), data.end());
  for (uint8_t b : {0x04, 0x03, 0x02, 0x01}) out.push_back(b);
  return out;
}

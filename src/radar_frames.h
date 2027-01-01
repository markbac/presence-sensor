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

// An LD2420 reading has the same header and footer as an LD2412's, and this length. It tells them apart.
static constexpr size_t kLd2420Length = 35;
static constexpr uint16_t kFurthestCm = 1200;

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
      bool good = length != radar_detail::kLd2420Length && std::memcmp(data + length, kFooter, 4) == 0 && (data[0] == 0x01 || data[0] == 0x02) &&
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
    static constexpr uint8_t kStrongest = 100;
    return radar_detail::u16(target) <= radar_detail::kFurthestCm && target[2] <= kStrongest;
  }

  radar_detail::FrameBuffer buffer_;
};

// The LD2420 gives one distance and does not say whether the person moves, so it counts as a still target.
inline RadarReading ld2420Reading(bool present, uint16_t cm) {
  return RadarReading{false, present, 0, static_cast<uint16_t>(present ? cm : 0), 0, 0};
}

class Ld2420Parser {
 public:
  bool feed(uint8_t b, RadarReading &out) {
    static constexpr uint8_t kHeader[6] = {0xF4, 0xF3, 0xF2, 0xF1, radar_detail::kLd2420Length, 0x00};
    static constexpr uint8_t kFooter[4] = {0xF8, 0xF7, 0xF6, 0xF5};
    static constexpr size_t kFrame = radar_detail::kLd2420Length + 10;
    buffer_.push(b);
    while (buffer_.size() > 0) {
      const uint8_t *d = buffer_.data();
      if (std::memcmp(d, kHeader, buffer_.size() < 6 ? buffer_.size() : 6) != 0) { buffer_.drop(1); continue; }
      if (buffer_.size() < kFrame) return false;
      uint16_t cm = radar_detail::u16(d + 7);
      if (std::memcmp(d + kFrame - 4, kFooter, 4) != 0 || d[6] > 1 || cm > radar_detail::kFurthestCm) { buffer_.drop(1); continue; }
      out = ld2420Reading(d[6] == 1, cm);
      buffer_.drop(kFrame);
      return true;
    }
    return false;
  }

 private:
  radar_detail::FrameBuffer buffer_;
};

// An LD2420 that was not set up yet sends lines of text: ON, OFF and "Range 123".
class Ld2420TextParser {
 public:
  bool feed(uint8_t b, RadarReading &out) {
    if (b != '\n') {
      if (size_ < sizeof line_) line_[size_] = static_cast<char>(b);
      if (size_ <= sizeof line_) ++size_;  // one more than fits marks a line that is too long
      return false;
    }
    size_t length = size_;
    size_ = 0;
    if (length == 0 || length > sizeof line_ || line_[length - 1] != '\r') return false;
    bool good = understand(--length);
    if (good) out = ld2420Reading(present_, cm_);
    return good;
  }

 private:
  bool is(const char *word, size_t length) const { return std::strlen(word) == length && std::memcmp(line_, word, length) == 0; }

  bool understand(size_t length) {
    static constexpr size_t kDigitsAt = 6, kMostDigits = 4;
    if (is("ON", length)) return present_ = true;
    if (is("OFF", length)) return present_ = false, true;
    if (length <= kDigitsAt || length > kDigitsAt + kMostDigits || std::memcmp(line_, "Range ", kDigitsAt) != 0) return false;
    uint16_t cm = 0;
    for (size_t i = kDigitsAt; i < length; ++i) {
      if (line_[i] < '0' || line_[i] > '9') return false;
      cm = static_cast<uint16_t>(cm * 10 + (line_[i] - '0'));
    }
    if (cm > radar_detail::kFurthestCm) return false;
    cm_ = cm;
    return true;
  }

  char line_[16] = {};
  size_t size_ = 0;
  bool present_ = false;
  uint16_t cm_ = 0;
};

struct CommandReply {
  uint8_t command;
  bool ok;
};

// Reads the answers of an LD2412 or LD2420 to commands. They arrive between readings, so both parsers see every byte.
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

// The LD2420 takes the same form of command.
inline std::vector<uint8_t> ld2412Command(uint8_t cmd, const std::vector<uint8_t> &data = {}) {
  size_t length = data.size() + 2;
  std::vector<uint8_t> out = {0xFD, 0xFC, 0xFB, 0xFA, static_cast<uint8_t>(length & 0xFF),
                              static_cast<uint8_t>(length >> 8), cmd, 0x00};
  out.insert(out.end(), data.begin(), data.end());
  for (uint8_t b : {0x04, 0x03, 0x02, 0x01}) out.push_back(b);
  return out;
}

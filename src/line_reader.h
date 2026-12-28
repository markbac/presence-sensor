// Collects console characters into lines. No Arduino calls, so it is tested on the PC.
#pragma once
#include <cstddef>
#include <string>

class LineReader {
 public:
  enum Result { None, Line, TooLong };
  static constexpr size_t kMaxLength = 96;

  // Feed one character. Line fills `line`. TooLong is reported once, at the end of the long line.
  Result feed(char c, std::string &line) {
    if (c == '\r') return None;
    if (c != '\n') {
      if (buffer_.size() < kMaxLength) buffer_ += c;
      else overflowed_ = true;
      return None;
    }
    std::string finished;
    finished.swap(buffer_);
    bool tooLong = overflowed_;
    overflowed_ = false;
    if (tooLong) return TooLong;
    if (finished.find_first_not_of(' ') == std::string::npos) return None;
    line = finished;
    return Line;
  }

 private:
  std::string buffer_;
  bool overflowed_ = false;
};

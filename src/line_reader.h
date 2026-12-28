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

struct Command {
  std::string verb, key, value;  // value is everything after the key, without spaces around it
  std::string exact;             // the same with its spaces, for Wi-Fi names and passwords
};

// Splits "set name my room" into its three parts. Missing parts are empty.
inline Command splitCommand(const std::string &line) {
  std::string rest = line;
  auto trim = [](std::string &text) {
    text.erase(0, text.find_first_not_of(' '));
    text.erase(text.find_last_not_of(' ') + 1);
  };
  auto next = [&] {
    rest.erase(0, rest.find_first_not_of(' '));  // the end stays, for `exact`
    std::string word = rest.substr(0, rest.find(' '));
    rest.erase(0, word.size());
    return word;
  };
  Command command;
  command.verb = next();
  command.key = next();
  if (!rest.empty()) command.exact = rest.substr(1);  // after the one space that ends the key
  trim(rest);
  command.value = rest;
  return command;
}

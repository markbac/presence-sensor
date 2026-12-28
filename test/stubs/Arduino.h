// Just enough of Arduino to run src/unit.cpp and src/radar.cpp on the PC. The tests set the time, pins and serial data.
#pragma once
#include <cmath>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

using String = std::string;
enum { LOW = 0, HIGH = 1, OUTPUT = 1, INPUT_PULLUP = 2, INPUT_PULLDOWN = 3, SERIAL_8N1 = 0 };
enum { D0 = 0, D2 = 2, D3 = 21, D6 = 16, D7 = 17, D8 = 19, LED_BUILTIN = 15 };

inline uint32_t fakeMs = 0;
inline int fakePins[32] = {};
inline uint32_t millis() { return fakeMs; }
inline void delay(uint32_t ms) { fakeMs += ms; }
inline void pinMode(int, int) {}
inline int digitalRead(int pin) { return fakePins[pin]; }
inline void digitalWrite(int pin, int level) { fakePins[pin] = level; }
inline int64_t esp_timer_get_time() { return int64_t(fakeMs) * 1000; }

struct FakeSerial {
  std::deque<uint8_t> incoming;
  std::vector<uint8_t> sent;
  void begin(long, int = 0, int = 0, int = 0) {}
  void setRxBufferSize(size_t) {}
  size_t available() const { return incoming.size(); }
  int read() {
    int b = incoming.front();
    incoming.pop_front();
    return b;
  }
  size_t write(const uint8_t *bytes, size_t count) {
    sent.insert(sent.end(), bytes, bytes + count);
    return count;
  }
  void println(const char *) {}
  template <typename... Args>
  void printf(const char *, Args...) {}
};
inline FakeSerial Serial, Serial0, Serial1;

struct FakeEsp {
  int restarts = 0;
  void restart() { ++restarts; }
};
inline FakeEsp ESP;

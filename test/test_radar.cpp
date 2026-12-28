// Runs the real src/radar.cpp against a pretend LD2412.
#include <algorithm>

#include "../src/radar.cpp"
#include "check.h"

using Bytes = std::vector<uint8_t>;
static const Bytes kReading = {0xF4, 0xF3, 0xF2, 0xF1, 0x0B, 0x00, 0x02, 0xAA, 0x02, 0x00, 0x00,
                               0x00, 0xF0, 0x00, 0x3C, 0x55, 0x00, 0xF8, 0xF7, 0xF6, 0xF5};

// Like the module: sends no readings while its configuration is open, and answers each command.
struct Module {
  uint32_t deafUntil = 0;  // while it restarts
  bool configuring = false;
  std::vector<uint8_t> commands;
  void run() {
    Bytes in;
    in.swap(Serial1.sent);
    if (fakeMs < deafUntil) return;
    for (size_t i = 0; i + 8 <= in.size(); i += 10 + in[i + 4]) {
      uint8_t command = in[i + 6];
      commands.push_back(command);
      if (command == 0xFF) configuring = true;
      if (command == 0xFE || command == 0xA3) configuring = false;
      if (command == 0xA3) deafUntil = fakeMs + 1800;
      for (uint8_t b : {0xFD, 0xFC, 0xFB, 0xFA, 0x04, 0x00, int(command), 0x01, 0x00, 0x00, 0x04, 0x03, 0x02, 0x01})
        Serial1.incoming.push_back(uint8_t(b));
    }
    if (!configuring && fakeMs >= deafUntil) Serial1.incoming.insert(Serial1.incoming.end(), kReading.begin(), kReading.end());
  }
  void runFor(uint32_t ms) {
    for (uint32_t end = fakeMs + ms; fakeMs < end; fakeMs += 100) {
      run();
      Radar::poll();
    }
  }
  bool got(uint8_t command) const { return std::count(commands.begin(), commands.end(), command) > 0; }
};

int main() {
  // The ESP32 restarted while the module's configuration was open, so the module is silent.
  Module module;
  module.configuring = true;
  Radar::begin(Settings());
  Serial1.sent.clear();  // the first attempt is lost
  module.runFor(8000);
  CHECK(Radar::found2412());
  CHECK(!Radar::silent());
  CHECK(!Radar::setupFailed());
  for (uint8_t command : {0xFF, 0x01, 0x02, 0x03, 0x04, 0xA4, 0xA3}) CHECK(module.got(command));

  // Once readings arrive, it is left alone.
  module.commands.clear();
  module.runFor(20000);
  CHECK(module.commands.empty());

  // A step changed and changed back during the set-up must still end as the old step.
  Settings s;
  s.radar_step_cm = 20;
  Radar::configure(s);
  module.runFor(500);  // sends the step command
  s.radar_step_cm = 50;
  module.commands.clear();
  Radar::configure(s);
  module.runFor(6000);
  CHECK(module.got(0x01) && module.got(0xA3));

  // The USB page sends one setting at a time. They must end as one good set-up, without a fault.
  module.commands.clear();
  s.radar_step_cm = 20;
  Radar::configure(s);
  module.runFor(200);
  s.range_cm = 250;
  Radar::configure(s);
  module.runFor(200);
  CHECK(std::count(module.commands.begin(), module.commands.end(), 0xFF) <= 1);
  module.runFor(600);
  s.move_threshold = 55;  // lands while the module restarts
  Radar::configure(s);
  bool failed = false;
  for (int i = 0; i < 60; ++i) {
    module.runFor(100);
    failed |= Radar::setupFailed();
  }
  CHECK(!failed && !Radar::silent());
  CHECK(module.commands.back() == 0xFE);  // the last change needs no restart
  CHECK(std::count(module.commands.begin(), module.commands.end(), 0xA3) == 1);
  return checkResult();
}

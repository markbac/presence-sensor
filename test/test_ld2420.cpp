// LD2420 messages and set-up, then the real src/radar.cpp against a pretend LD2420.
#include <algorithm>

#include "../src/radar.cpp"
#include "check.h"
#include "modules_logic.h"

using Bytes = std::vector<uint8_t>;

static Bytes energyFrame(uint8_t present, uint16_t cm, uint8_t lastLow = 0x11, uint8_t lastHigh = 0) {
  Bytes out = {0xF4, 0xF3, 0xF2, 0xF1, 0x23, 0x00, present, uint8_t(cm & 0xFF), uint8_t(cm >> 8)};
  out.resize(9 + 30, 0x11);
  out.push_back(lastLow);
  out.push_back(lastHigh);
  for (uint8_t b : {0xF8, 0xF7, 0xF6, 0xF5}) out.push_back(b);
  return out;
}
static Bytes text(const std::string &s) { return Bytes(s.begin(), s.end()); }

template <typename Parser>
static int feed(Parser &p, const Bytes &bytes, RadarReading &r) {
  int count = 0;
  for (uint8_t b : bytes) count += p.feed(b, r);
  return count;
}

static void testEnergyFrame() {
  Ld2420Parser p;
  RadarReading r{};
  CHECK(feed(p, energyFrame(1, 240), r) == 1);
  CHECK(r.any() && r.nearestCm() == 240);
  CHECK(feed(p, energyFrame(0, 240), r) == 1);
  CHECK(!r.any() && r.nearestCm() == 0);
}

static void testBadEnergyFrames() {
  Ld2420Parser p;
  RadarReading r{};
  Bytes bad = energyFrame(1, 240);
  bad.back() = 0;
  CHECK(feed(p, bad, r) == 0);
  CHECK(feed(p, energyFrame(7, 240), r) == 0);   // not a presence value
  CHECK(feed(p, energyFrame(1, 5000), r) == 0);  // impossibly far
  Bytes cut = energyFrame(1, 90), good = energyFrame(1, 150);
  cut.resize(20);
  cut.insert(cut.end(), good.begin(), good.end());
  CHECK(feed(p, cut, r) == 1 && r.nearestCm() == 150);
}

static void testTheTwoRadarsAreToldApart() {
  // The worst case: at 170 cm the bytes after the length look like an LD2412's.
  Ld2412Parser p;
  RadarReading r{};
  CHECK(feed(p, energyFrame(1, 170, 0x55, 0x00), r) == 0);
  Ld2420Parser q;
  CHECK(feed(q, {0xF4, 0xF3, 0xF2, 0xF1, 0x0B, 0x00, 0x02, 0xAA, 0x02, 0x00, 0x00,
                 0x00, 0xF0, 0x00, 0x3C, 0x55, 0x00, 0xF8, 0xF7, 0xF6, 0xF5}, r) == 0);
}

static void testText() {
  Ld2420TextParser p;
  RadarReading r{};
  CHECK(feed(p, text("ON\r\nRange 123\r\n"), r) == 2);
  CHECK(r.any() && r.nearestCm() == 123);
  CHECK(feed(p, text("OFF\r\n"), r) == 1);
  CHECK(!r.any());
  CHECK(feed(p, text("hello\r\nRange\r\nRange 12x\r\nRange 99999\r\nOFFICE\r\n"), r) == 0);
  CHECK(feed(p, text(std::string(200, 'x') + "\r\nON\r\n"), r) == 1);
}

static uint32_t value(const Bytes &command, size_t pair) {
  const uint8_t *v = &command[8 + 6 * pair + 2];
  return v[0] | v[1] << 8 | v[2] << 16 | uint32_t(v[3]) << 24;
}

static void testSetup() {
  Settings s;
  auto c = ld2420Setup(s);
  CHECK(c.size() == 20);
  CHECK(c.front() == ld2412Command(0xFF, {2, 0}));
  // First step 0, last step 9 (700 cm in steps of 70), and a timeout of 5 s.
  CHECK(c[1] == ld2412Command(0x07, {0, 0, 0, 0, 0, 0, 1, 0, 9, 0, 0, 0, 4, 0, 5, 0, 0, 0}));
  // Step 0: 60000 to trigger and 40000 to hold, the maker's own values.
  CHECK(c[2] == ld2412Command(0x07, {0x10, 0, 0x60, 0xEA, 0, 0, 0x20, 0, 0x40, 0x9C, 0, 0}));
  CHECK(c[18] == ld2412Command(0x12, {0, 0, 4, 0, 0, 0}));  // readings as energy frames
  CHECK(c.back() == ld2412Command(0xFE));
  for (const Bytes &command : c) CHECK(command.size() <= 64);
}

static void testSetupFollowsTheSettings() {
  Settings s;
  s.move_threshold = 20;   // half the default
  s.still_threshold = 60;  // twice the default
  s.range_cm = 1050;
  s.ignore_from_cm = 200;
  s.ignore_to_cm = 300;
  auto c = ld2420Setup(s);
  CHECK(value(c[1], 1) == 14);
  CHECK(value(c[2], 0) == 30000 && value(c[2], 1) == 80000);
  for (int step = 0; step < 16; ++step) {
    bool ignored = step >= 2 && step <= 4;  // 140 to 350 cm
    CHECK((value(c[2 + step], 0) > 65535 && value(c[2 + step], 1) > 65535) == ignored);
  }
  s.move_threshold = s.still_threshold = 0;
  CHECK(value(ld2420Setup(s)[17], 0) == 1);  // 0 would count an empty room
}

static void testModules() {
  CHECK(moduleNames(LD2420) == std::vector<std::string>{"ld2420"});
  ModulePlan p = planModules(0, LD2420 | SHT41);
  CHECK(p.ready && p.save && p.faults == 0 && p.list == (LD2420 | SHT41));
  CHECK(radarOf(LD2420 | SHT41) == LD2420 && radarOf(LD2412 | SHT41) == LD2412 && radarOf(0) == LD2412);
}

// Like the module: text until it is told to send energy frames, and nothing while its configuration is open.
struct PretendRadar {
  bool configuring = false, energy = false;
  std::vector<uint8_t> commands;
  void run() {
    Bytes in;
    in.swap(Serial1.sent);
    for (size_t i = 0; i + 8 <= in.size(); i += 10 + in[i + 4]) {
      uint8_t command = in[i + 6];
      commands.push_back(command);
      if (command == 0xFF) configuring = true;
      if (command == 0xFE) configuring = false;
      if (command == 0x12) energy = in[i + 10] == 4;
      for (int b : {0xFD, 0xFC, 0xFB, 0xFA, 0x04, 0x00, int(command), 0x01, 0x00, 0x00, 0x04, 0x03, 0x02, 0x01})
        Serial1.incoming.push_back(uint8_t(b));
    }
    if (configuring) return;
    Bytes out = energy ? energyFrame(1, 240) : text("ON\r\nRange 240\r\n");
    Serial1.incoming.insert(Serial1.incoming.end(), out.begin(), out.end());
  }
  void runFor(uint32_t ms) {
    for (uint32_t end = fakeMs + ms; fakeMs < end; fakeMs += 100) {
      run();
      Radar::poll();
    }
  }
};

static void testRadar() {
  PretendRadar module;
  module.configuring = true;  // left open by a restart
  Radar::begin(Settings());
  Serial1.sent.clear();
  module.runFor(9000);
  RadarReading r{};
  Radar::latest(r);
  CHECK(Radar::found2420() && !Radar::found2412());
  CHECK(module.energy && !Radar::setupFailed() && !Radar::silent() && r.nearestCm() == 240);
  CHECK(!std::count(module.commands.begin(), module.commands.end(), 0xA3));  // an LD2412 command

  module.commands.clear();
  module.runFor(20000);
  CHECK(module.commands.empty());  // then it is left alone

  Settings s;
  s.range_cm = 300;
  Radar::configure(s);
  module.runFor(4000);
  CHECK(std::count(module.commands.begin(), module.commands.end(), 0xFF) == 1 && !module.configuring);

  module.energy = false;  // it lost power for a moment, and is back to text
  module.runFor(4000);
  CHECK(module.energy && !Radar::setupFailed());
}

int main() {
  testEnergyFrame();
  testBadEnergyFrames();
  testTheTwoRadarsAreToldApart();
  testText();
  testSetup();
  testSetupFollowsTheSettings();
  testModules();
  testRadar();
  return checkResult();
}

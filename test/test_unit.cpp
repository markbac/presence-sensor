// Runs the real src/unit.cpp. Everything it talks to is replaced here.
#include "../src/unit.cpp"
#include "check.h"

static Settings stored;
static bool passwordStored = true;
static int matterStarts = 0, wifiStarts = 0, unpairs = 0, roomReports = 0;

Settings Store::load() { return stored; }
bool Store::save(const Settings &s) { return stored = s, true; }
uint8_t Store::modules() { return LD2412 | SHT41; }
bool Store::saveModules(uint8_t) { return true; }
Access Store::access() { return {"", "", "examplepass", passwordStored}; }
bool Store::saveAccess(const Access &) { return true; }
bool Store::clearAccess() { return true; }

void Radar::begin(const Settings &) {}
void Radar::poll() {}
bool Radar::latest(RadarReading &) { return false; }
bool Radar::silent() { return false; }
bool Radar::outPin() { return false; }
bool Radar::found2412() { return true; }
bool Radar::found2420() { return false; }
bool Radar::found2450() { return false; }
bool Radar::configure(const Settings &) { return true; }
bool Radar::setupFailed() { return false; }

uint8_t Climates::probe() { return SHT41; }
void Climates::begin(uint8_t) {}
void Climates::poll() {}
Climates::Values Climates::values(const Settings &) { return {20, 50, NAN, 20, 50, 40, 0, false, -1}; }
uint8_t Climates::faults() { return 0; }

void Node::begin(const Settings &, const std::vector<Ep> &) { ++matterStarts; }
bool Node::running() { return matterStarts > 0; }
void Node::room(bool) { ++roomReports; }
void Node::close(bool) {}
void Node::climate(float, float) {}
void Node::light(float) {}
void Node::air(int) {}
void Node::unpair() { ++unpairs; }

void Net::begin(const Settings &, const Access &) { ++wifiStarts; }
void Net::poll() {}

static void boot(const char *network) {
  matterStarts = wifiStarts = unpairs = roomReports = ESP.restarts = 0;
  stored = Settings();
  stored.network = network;
  fakePins[D8] = HIGH;
  Unit::begin();
  Unit::poll();
}

static void hold(uint32_t ms) {
  fakePins[D8] = LOW;
  Unit::poll();
  fakeMs += ms;
  Unit::poll();
  fakePins[D8] = HIGH;
  Unit::poll();
}

static void testOneNetworkAtStart() {
  boot("thread");
  CHECK(matterStarts == 1 && wifiStarts == 0);
  boot("wifi");
  CHECK(matterStarts == 0 && wifiStarts == 1);
}

static void testNewModeWaitsForTheRestart() {
  boot("wifi");
  Settings changed = Unit::settings();
  changed.network = "thread";
  CHECK(Unit::apply(changed) && stored.network == "thread");
  Unit::poll();
  CHECK(matterStarts == 0);  // Matter must never start beside Wi-Fi
  CHECK(Unit::state().network == "wifi");

  boot("thread");
  changed.network = "wifi";
  Unit::apply(changed);
  int before = roomReports;
  Unit::poll();
  CHECK(roomReports == before + 1);  // still reports until the restart
  CHECK(Unit::state().network == "thread");
}

static void testButtonSwitchesFromTheRunningMode() {
  boot("wifi");
  hold(5000);
  CHECK(stored.network == "thread" && ESP.restarts == 1);
  boot("wifi");
  Settings changed = Unit::settings();
  changed.network = "thread";
  Unit::apply(changed);  // saved but not yet restarted
  hold(5000);
  CHECK(stored.network == "thread" && ESP.restarts == 1);
}

static void testButtonClears() {
  boot("thread");
  hold(10000);
  CHECK(unpairs == 1 && stored.network == "thread");
  boot("wifi");
  hold(10000);
  CHECK(unpairs == 0 && ESP.restarts == 1 && stored.network == "wifi");
}

static void testUnstoredPasswordIsAFault() {
  auto has = [] {
    std::vector<std::string> faults = Unit::state().faults;
    return std::find(faults.begin(), faults.end(), "storage") != faults.end();
  };
  boot("wifi");
  CHECK(!has());
  passwordStored = false;
  boot("wifi");
  CHECK(has());
  passwordStored = true;
}

int main() {
  testUnstoredPasswordIsAFault();
  testOneNetworkAtStart();
  testNewModeWaitsForTheRestart();
  testButtonSwitchesFromTheRunningMode();
  testButtonClears();
  return checkResult();
}

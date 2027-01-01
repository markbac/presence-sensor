#include "unit.h"

#include <Arduino.h>

#include <cmath>

#include "button_logic.h"
#include "matter_node.h"
#include "net.h"
#include "pins.h"
#include "radar.h"
#include "radar_setup.h"
#include "store.h"

namespace {

constexpr uint32_t kFirstValuesMs = 3000;
constexpr uint32_t kProbeMs = 2000, kProbeAgainMs = 5000, kLearnMs = 10000;
constexpr float kMuchHeatC = 3.0f;

Settings live;
std::string runningNetwork;  // the mode since the start. live.network may already hold the next one
Access wifi;
ModulePlan plan{};
uint32_t probeAtMs = 0, sensorsStartedMs = 0;
HoldButton button;
bool lightOn = false;

RoomPresence roomLogic;
ClosePresence closeLogic;
RadarReading radar{};
bool room = false, isClose = false;
std::function<void()> readingCallback;

std::vector<uint16_t> learned;
std::function<void(const LearnResult &)> learnDone;
uint32_t learnStartMs = 0;

uint8_t findModules() {
  uint8_t found = Climates::probe();
  if (Radar::found2412()) found |= LD2412;
  if (Radar::found2420()) found |= LD2420;
  if (Radar::found2450()) found |= LD2450;
  return found;
}

void start() {
  Climates::begin(plan.list);
  sensorsStartedMs = millis();
}

bool matterWanted() { return runningNetwork == "thread"; }

// Matter starts after the first temperature reading, so that nobody is told it is 0 degrees after a power cut.
void pollMatter() {
  if (!matterWanted() || !plan.ready) return;
  Climates::Values v = Climates::values(live);
  if (!Node::running()) {
    if (std::isnan(v.tempC) && millis() - sensorsStartedMs < kFirstValuesMs) return;
    Node::begin(live, endpointsFor(plan.list, live.close_enabled));
  }
  Node::room(room);
  Node::close(isClose);
  Node::climate(v.tempC, v.humidity);
  Node::light(v.lux);
  Node::air(v.co2);
}

void switchMode() {
  Settings changed = live;
  changed.network = matterWanted() ? "wifi" : "thread";
  if (!Store::save(changed)) return;
  Serial.printf("# button: network is now %s\n", changed.network.c_str());
  delay(100);
  ESP.restart();
}

// In thread mode this clears the Matter pairing, and in wifi mode the Wi-Fi details. The settings stay.
void clearNetwork() {
  if (Node::running()) return Node::unpair();
  if (matterWanted() || !Store::clearAccess()) {
    Serial.println("# button: there was nothing to clear, or it failed");
    return;
  }
  delay(500);  // long enough to see the steady light
  ESP.restart();
}

void setLight(bool on) {
  lightOn = on;
  digitalWrite(LED_BUILTIN, on == kPins.lightOnHigh ? HIGH : LOW);
}

void pollButton() {
  uint32_t now = millis();
  HoldButton::Press press = button.update(digitalRead(kPins.button) == LOW, now);
  if (button.light(now) != lightOn) setLight(!lightOn);  // only on a change: a colour light takes time to write
  if (press == HoldButton::Press::SwitchMode) switchMode();
  if (press == HoldButton::Press::Clear) clearNetwork();
}

// A new unit keeps looking until the required modules answer, so a cable can be fitted while it runs.
void pollModules() {
  if (plan.ready || int32_t(millis() - probeAtMs) < 0) return;
  probeAtMs = millis() + kProbeAgainMs;
  plan = planModules(0, findModules());
  if (!plan.ready) return;
  if (plan.save && !Store::saveModules(plan.list)) Serial.println("# modules: the list could not be stored");
  start();
}

void updatePresence(bool any, uint16_t nearestCm) {
  uint32_t now = millis();
  room = roomLogic.update(any, now, live.room_hold_s);
  isClose = closeLogic.update(nearestCm, now, live.close_cm, live.close_on_s, live.close_off_s);
}

void pollLearn() {
  if (!learnDone || millis() - learnStartMs < kLearnMs) return;
  LearnResult result = Radar::silent() ? LearnResult{false, 0, "radar"} : learnClose(learned);
  std::function<void(const LearnResult &)> done;
  done.swap(learnDone);
  done(result);
}

}  // namespace

void Unit::begin() {
  live = Store::load();
  runningNetwork = live.network;
  wifi = Store::access();
  pinMode(kPins.button, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  setLight(false);  // it has no effect before pinMode
  if (!matterWanted()) Net::begin(live, wifi);
  Radar::begin(live);
  uint8_t saved = Store::modules();
  probeAtMs = millis() + kProbeMs;  // time for the radar to send something
  if (!saved) return;
  plan = planModules(saved, saved);
  start();
}

void Unit::poll() {
  Radar::poll();
  if (Radar::latest(radar)) {
    updatePresence(radar.any(), radar.nearestCm());
    if (learnDone) learned.push_back(radar.nearestCm());
    if (readingCallback) readingCallback();
  } else if (Radar::silent()) {
    radar = RadarReading{};
    updatePresence(Radar::outPin(), 0);  // the pin still tells whether anyone is there
  }
  pollModules();
  Climates::poll();
  pollLearn();
  pollMatter();
  pollButton();
  Net::poll();
}

Unit::State Unit::state() {
  State s{runningNetwork, room, isClose, radar, plan.list, {}, Climates::values(live)};
  uint8_t missing = plan.ready ? Climates::faults() : plan.faults;
  if (Radar::silent()) missing |= radarOf(plan.list);
  s.faults = moduleNames(missing);
  if (Radar::setupFailed()) s.faults.push_back("radar_setup");
  if (!wifi.stored) s.faults.push_back("storage");
  if (s.climate.takenOffC > kMuchHeatC) s.faults.push_back("heat");
  if (s.climate.chipHot) s.faults.push_back("hot");
  return s;
}

const Settings &Unit::settings() { return live; }

bool Unit::apply(const Settings &changed) {
  if (!Store::save(changed)) {
    Store::save(live);
    return false;
  }
  bool radarChanged = radarSetup(live, true) != radarSetup(changed, true) || ld2420Setup(live) != ld2420Setup(changed);
  live = changed;
  if (radarChanged) Radar::configure(live);
  return true;
}

const Access &Unit::access() { return wifi; }

bool Unit::applyAccess(const Access &changed) {
  if (!Store::saveAccess(changed)) {
    Store::saveAccess(wifi);
    return false;
  }
  wifi = changed;
  wifi.stored = true;
  return true;
}

bool Unit::learnClose(std::function<void(const LearnResult &)> done) {
  if (learnDone) return false;
  learned.clear();
  learnStartMs = millis();
  learnDone = done;
  return true;
}

HeatLearn Unit::learnHeatFrom(float referenceC) {
  Climates::Values v = Climates::values(live);
  return learnHeat(v.rawC, v.chipC, referenceC, live.temp_offset_c, uptimeS());
}

bool Unit::rescan() {
  ModulePlan found = planModules(0, findModules());
  return found.ready && Store::saveModules(found.list);
}

uint32_t Unit::uptimeS() { return esp_timer_get_time() / 1000000; }  // does not wrap, unlike millis()

void Unit::onReading(std::function<void()> callback) { readingCallback = callback; }

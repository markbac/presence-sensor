// The sensor as a whole: start-up, readings, presence and learning. The commands and Matter use this.
#pragma once
#include <functional>

#include "climate.h"
#include "climate_logic.h"
#include "modules_logic.h"
#include "presence_logic.h"
#include "radar_frames.h"
#include "settings_logic.h"
#include "wifi_logic.h"

namespace Unit {
struct State {
  std::string network;              // the running mode. A changed setting waits for the restart
  bool room, close;
  RadarReading radar;
  uint8_t modules;                  // the modules this unit has
  std::vector<std::string> faults;
  Climates::Values climate;
};

void begin();
void poll();
State state();

const Settings &settings();
bool apply(const Settings &changed);  // stores, then uses them. False, with nothing changed, if storing fails
const Access &access();               // Wi-Fi details
bool applyAccess(const Access &changed);  // stores them for the next start

// Watches the seat for 10 s, then calls `done` once. False when a learn is already running.
bool learnClose(std::function<void(const LearnResult &)> done);
HeatLearn learnHeatFrom(float referenceC);

bool rescan();                        // finds modules again and saves the list. False when a required one is missing
uint32_t uptimeS();
void onReading(std::function<void()> callback);  // called after each radar reading
}  // namespace Unit

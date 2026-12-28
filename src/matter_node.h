// The Matter side: which endpoints exist, and when a value is worth sending. Used only when network is thread.
#pragma once
#include <Arduino.h>

#include <vector>

#include "climate_logic.h"
#include "modules_logic.h"
#include "settings_logic.h"

namespace Node {
void begin(const Settings &s, const std::vector<Ep> &endpoints);
bool running();
void room(bool occupied);
void close(bool occupied);
void climate(float tempC, float humidity);
void light(float lux);
void air(int co2ppm);
bool paired();
bool online();
String code();   // the pairing code
void unpair();   // restarts the unit
}  // namespace Node

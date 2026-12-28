// USB serial console: one command per line in, one line of JSON out.
#pragma once
#include <ArduinoJson.h>

#include "settings_logic.h"

namespace Console {
void begin(Settings &settings);  // the live settings, which the commands change
void poll();  // never blocks
void reply(const JsonDocument &doc);
}  // namespace Console

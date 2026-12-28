// USB serial console: one command per line in, one line of JSON out.
#pragma once
#include <ArduinoJson.h>

namespace Console {
void begin();
void poll();  // never blocks
void reply(const JsonDocument &doc);
}  // namespace Console

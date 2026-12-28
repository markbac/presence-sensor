// The commands, whichever way they arrive. Every reply is one JSON document.
// Reference: docs/api/00_interfaces.md.
#pragma once
#include <ArduinoJson.h>

#include <functional>
#include <string>

namespace Commands {
using Reply = std::function<void(const JsonDocument &)>;

void run(const std::string &line, Reply reply);  // replies once, at once or when a learn ends
void change(JsonObjectConst changes, const Reply &reply);  // several settings: all of them, or none
void refuse(const Reply &reply, const char *error, const std::string &message);
void status(JsonDocument &doc);
}  // namespace Commands

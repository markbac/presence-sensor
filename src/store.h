// Settings and the module list in flash (NVS). They survive restarts and new firmware.
#pragma once
#include "settings_logic.h"
#include "wifi_logic.h"

namespace Store {
Settings load();  // anything missing or out of limits gets its default
bool save(const Settings &s);
uint8_t modules();  // 0 when never saved
bool saveModules(uint8_t list);

// Wi-Fi details are kept apart from the settings, so that no command shows them by accident.
Access access();              // makes up a password for the page the first time
bool saveAccess(const Access &a);
bool clearAccess();           // the next start makes up a new password
}  // namespace Store

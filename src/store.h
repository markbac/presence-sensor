// Settings and the module list in flash (NVS). They survive restarts and new firmware.
#pragma once
#include "settings_logic.h"

namespace Store {
Settings load();  // anything missing or out of limits gets its default
bool save(const Settings &s);
uint8_t modules();  // 0 when never saved
bool saveModules(uint8_t list);
}  // namespace Store

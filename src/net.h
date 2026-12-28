// Wi-Fi, the web page and the API. Used only when network is wifi. API reference: docs/api/00_interfaces.md.
#pragma once
#include <string>

#include "settings_logic.h"
#include "wifi_logic.h"

namespace Net {
struct State {
  bool connected, ownWifi;
  std::string address;  // such as presence-ab0c, both the host name and the name of the unit's own Wi-Fi
  std::string ip;       // on the home network
};

void begin(const Settings &s, const Access &access);
void poll();            // runs waiting requests in the main loop, where every other command runs
State state();
}  // namespace Net

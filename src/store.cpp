#include "store.h"

#include <Preferences.h>

namespace {

constexpr const char *kNamespace = "sensor";
constexpr const char *kModules = "modules";

}  // namespace

// Each setting is stored as text under its own key, so loading goes through the same checks as the console.
Settings Store::load() {
  Settings s;
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return s;
  for (const std::string &key : settingKeys())
    if (prefs.isKey(key.c_str())) setSetting(s, key, prefs.getString(key.c_str()).c_str());
  prefs.end();
  return s;
}

bool Store::save(const Settings &s) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return false;
  bool ok = true;
  for (const std::string &key : settingKeys()) {
    std::string value;
    getSetting(s, key, value);
    bool same = prefs.isKey(key.c_str()) && prefs.getString(key.c_str()) == value.c_str();
    if (!same) ok &= prefs.putString(key.c_str(), value.c_str()) > 0;
  }
  prefs.end();
  return ok;
}

uint8_t Store::modules() {
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return 0;
  uint8_t list = prefs.isKey(kModules) ? prefs.getUChar(kModules) : 0;
  prefs.end();
  return list;
}

bool Store::saveModules(uint8_t list) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return false;
  bool ok = prefs.putUChar(kModules, list) > 0;
  prefs.end();
  return ok;
}

#include "store.h"

#include <Preferences.h>
#include <bootloader_random.h>
#include <esp_random.h>

namespace {

constexpr const char *kNamespace = "sensor";
constexpr const char *kModules = "modules";
constexpr const char *kSsid = "wifi_ssid", *kPassword = "wifi_password", *kWebPassword = "web_password";

// 12 of 32 letters and digits that are hard to mix up. Call before any radio is on.
std::string newPassword() {
  static constexpr char kLetters[] = "abcdefghjkmnpqrstuvwxyz123456789";
  static_assert(sizeof kLetters == 33, "32 letters, so that each is equally likely");
  std::string out;
  bootloader_random_enable();  // without a radio, the chip's random numbers need this source
  for (int i = 0; i < 12; ++i) out += kLetters[esp_random() % 32];
  bootloader_random_disable();
  return out;
}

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

Access Store::access() {
  Access a;
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) {
    a.webPassword = newPassword();
    a.stored = false;
    return a;
  }
  if (prefs.isKey(kSsid)) a.ssid = prefs.getString(kSsid).c_str();
  if (prefs.isKey(kPassword)) a.password = prefs.getString(kPassword).c_str();
  if (prefs.isKey(kWebPassword)) a.webPassword = prefs.getString(kWebPassword).c_str();
  if (a.webPassword.empty()) {
    a.webPassword = newPassword();
    a.stored = prefs.putString(kWebPassword, a.webPassword.c_str()) > 0;
  }
  prefs.end();
  return a;
}

bool Store::saveAccess(const Access &a) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return false;
  prefs.putString(kSsid, a.ssid.c_str());          // the length is 0 for an empty text, so read them back instead
  prefs.putString(kPassword, a.password.c_str());
  prefs.putString(kWebPassword, a.webPassword.c_str());
  bool ok = prefs.getString(kSsid) == a.ssid.c_str() && prefs.getString(kPassword) == a.password.c_str() &&
            prefs.getString(kWebPassword) == a.webPassword.c_str();
  prefs.end();
  return ok;
}

bool Store::clearAccess() {
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return false;
  bool ok = true;
  for (const char *key : {kSsid, kPassword, kWebPassword}) ok &= !prefs.isKey(key) || prefs.remove(key);
  prefs.end();
  return ok;
}

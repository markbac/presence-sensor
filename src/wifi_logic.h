// Wi-Fi details, the login check, and when to use which network. No Arduino calls, so it is tested on the PC.
#pragma once
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <string>

#include "settings_logic.h"

struct Access {
  std::string ssid;         // the home network. Empty: the unit makes its own Wi-Fi
  std::string password;     // empty for an open network
  std::string webPassword;  // for the page, the API and the unit's own Wi-Fi
  bool stored = true;       // false when a new web password could not be saved
};

inline bool isAccessKey(const std::string &key) {
  return key == "wifi_ssid" || key == "wifi_password" || key == "web_password";
}

// Checks and sets one of the three. On failure nothing changes. Messages never repeat a password.
inline SetResult setAccess(Access &a, const std::string &key, const std::string &value) {
  auto refuse = [](const char *message) { return SetResult{false, false, "value", message}; };
  bool plain = true;
  for (char c : value) plain &= c >= ' ' && c <= '~';
  if (key == "wifi_ssid") {
    if (value.size() > 32) return refuse("wifi_ssid must be at most 32 characters");
    a.ssid = value;
  } else if (key == "wifi_password") {
    if (!value.empty() && (!plain || value.size() < 8 || value.size() > 63))
      return refuse("wifi_password must be 8 to 63 plain characters, or empty for an open network");
    a.password = value;
  } else {
    if (!plain || value.size() < 10 || value.size() > 63) return refuse("web_password must be 10 to 63 plain characters");
    a.webPassword = value;
  }
  return {true, true, nullptr, ""};
}

// The name on the network, and of the unit's own Wi-Fi: "presence-ab0c". At most 31 characters.
inline std::string unitAddress(const std::string &name, const uint8_t *mac) {
  std::string out;
  for (char c : name.substr(0, 26))
    if (c != '-' || !out.empty()) out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  while (!out.empty() && out.back() == '-') out.pop_back();
  if (out.empty()) out = "sensor";
  char tail[6];
  std::snprintf(tail, sizeof tail, "-%02x%02x", mac[4], mac[5]);
  return out + tail;
}

// Checks an "Authorization: Basic ..." header. Any user name will do. The time taken does not give the password away.
inline bool loginIsGood(const std::string &header, const std::string &password) {
  static const std::string kPrefix = "Basic ";
  static const std::string kDigits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  if (password.empty() || header.compare(0, kPrefix.size(), kPrefix) != 0) return false;
  std::string text;
  uint32_t bits = 0;
  int count = 0;
  for (size_t i = kPrefix.size(); i < header.size() && header[i] != '='; ++i) {
    size_t digit = kDigits.find(header[i]);
    if (digit == std::string::npos) return false;
    bits = bits << 6 | static_cast<uint32_t>(digit);
    count += 6;
    if (count >= 8) {
      count -= 8;
      text += static_cast<char>(bits >> count & 0xFF);
    }
  }
  size_t colon = text.find(':');
  if (colon == std::string::npos) return false;
  std::string given = text.substr(colon + 1);
  size_t different = given.size() ^ password.size();
  for (size_t i = 0; i < given.size(); ++i) different |= static_cast<uint8_t>(given[i] ^ password[i % password.size()]);
  return different == 0;
}

// Decides when to try the home network and when to offer the unit's own Wi-Fi.
class WifiPolicy {
 public:
  struct Want {
    bool ownWifi;
    bool join;  // true once for each attempt
  };

  Want update(bool hasHomeNetwork, bool connected, uint32_t nowMs) {
    if (!hasHomeNetwork) return {true, false};
    if (!known_ || connected != connected_) {
      known_ = true;
      connected_ = connected;
      sinceMs_ = nowMs;
    }
    if (nowMs - sinceMs_ >= kMinuteMs) ownWifi_ = !connected;
    bool join = !connected && (!tried_ || nowMs - triedMs_ >= (ownWifi_ ? kSlowRetryMs : kRetryMs));
    if (join) {
      tried_ = true;
      triedMs_ = nowMs;
    }
    return {ownWifi_, join};
  }

 private:
  // Joining disturbs phones on the unit's own Wi-Fi, so it is tried less often then.
  static constexpr uint32_t kMinuteMs = 60000, kRetryMs = 15000, kSlowRetryMs = 120000;
  bool known_ = false, connected_ = false, ownWifi_ = false, tried_ = false;
  uint32_t sinceMs_ = 0, triedMs_ = 0;
};

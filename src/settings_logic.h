// The settings, their limits, and get and set by name. No Arduino calls, so it is tested on the PC.
// The table in docs/api/00_interfaces.md is the reference.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

struct Settings {
  std::string name = "presence";
  std::string network = "thread";
  uint16_t room_hold_s = 30;
  uint16_t close_enabled = 0;
  uint16_t close_cm = 100;
  uint16_t close_on_s = 3;
  uint16_t close_off_s = 30;
  uint16_t radar_step_cm = 50;
  uint16_t range_cm = 700;
  uint16_t ignore_from_cm = 0;
  uint16_t ignore_to_cm = 0;
  uint16_t move_threshold = 40;
  uint16_t still_threshold = 30;
  uint16_t radar_bluetooth = 0;
  float heat_factor = 0.0f;
  float temp_offset_c = 0.0f;
};

struct SetResult {
  bool ok;
  bool restart;
  const char *error;
  std::string message;
};

namespace settings_detail {

struct Spec {
  const char *key;
  bool restart;
  uint16_t Settings::*whole;     // exactly one of these three is set
  float Settings::*decimal;
  std::string Settings::*text;
  float low, high;
  std::vector<std::string> choices;  // when set, these replace the limits
};

inline const std::vector<Spec> &specs() {
  using S = Settings;
  static const std::vector<Spec> table = {
      {"name", true, nullptr, nullptr, &S::name, 0, 0, {}},
      {"network", true, nullptr, nullptr, &S::network, 0, 0, {"thread", "wifi"}},
      {"room_hold_s", false, &S::room_hold_s, nullptr, nullptr, 5, 600, {}},
      {"close_enabled", true, &S::close_enabled, nullptr, nullptr, 0, 0, {"0", "1"}},
      {"close_cm", false, &S::close_cm, nullptr, nullptr, 30, 300, {}},
      {"close_on_s", false, &S::close_on_s, nullptr, nullptr, 1, 30, {}},
      {"close_off_s", false, &S::close_off_s, nullptr, nullptr, 5, 600, {}},
      {"radar_step_cm", false, &S::radar_step_cm, nullptr, nullptr, 0, 0, {"20", "50", "75"}},
      {"range_cm", false, &S::range_cm, nullptr, nullptr, 100, 1050, {}},
      {"ignore_from_cm", false, &S::ignore_from_cm, nullptr, nullptr, 0, 1050, {}},
      {"ignore_to_cm", false, &S::ignore_to_cm, nullptr, nullptr, 0, 1050, {}},
      {"move_threshold", false, &S::move_threshold, nullptr, nullptr, 0, 100, {}},
      {"still_threshold", false, &S::still_threshold, nullptr, nullptr, 0, 100, {}},
      {"radar_bluetooth", false, &S::radar_bluetooth, nullptr, nullptr, 0, 0, {"0", "1"}},
      {"heat_factor", false, nullptr, &S::heat_factor, nullptr, 0.0f, 0.5f, {}},
      {"temp_offset_c", false, nullptr, &S::temp_offset_c, nullptr, -10.0f, 10.0f, {}},
  };
  return table;
}

inline const Spec *find(const std::string &key) {
  for (const Spec &spec : specs())
    if (key == spec.key) return &spec;
  return nullptr;
}

inline std::string shortNumber(float v) {
  char buffer[24];
  std::snprintf(buffer, sizeof buffer, "%.7f", static_cast<double>(v));  // never 1e-05, which would be refused on loading
  std::string text = buffer;
  text.erase(text.find_last_not_of('0') + 1);
  if (text.back() == '.') text.pop_back();
  return text;
}

// The whole text must be a plain number, so "12x", " 50", "nan" and "0x40" are refused.
inline bool parseNumber(const std::string &text, bool decimal, double &out) {
  if (text.empty() || text.find_first_not_of(decimal ? "0123456789.-" : "0123456789-") != std::string::npos) return false;
  char *end = nullptr;
  out = std::strtod(text.c_str(), &end);
  return *end == '\0' && end != text.c_str();
}

inline bool nameIsGood(const std::string &name) {
  if (name.empty() || name.size() > 31) return false;
  for (char c : name) {
    bool good = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-';
    if (!good) return false;
  }
  return true;
}

}  // namespace settings_detail

// Checks and sets one setting. On failure nothing changes.
inline SetResult setSetting(Settings &s, const std::string &key, const std::string &value) {
  using namespace settings_detail;
  auto refuse = [](const char *error, const std::string &message) { return SetResult{false, false, error, message}; };
  const Spec *spec = find(key);
  if (!spec) return refuse("key", "Unknown setting: " + key);
  if (!spec->choices.empty()) {
    std::string list;
    bool listed = false;
    for (const std::string &choice : spec->choices) {
      listed |= value == choice;
      list += (list.empty() ? "" : ", ") + choice;
    }
    if (!listed) return refuse("value", key + " must be one of " + list);
  }
  if (spec->text) {
    if (spec->choices.empty() && !nameIsGood(value)) return refuse("value", key + " must be 1 to 31 letters, digits or -");
    s.*(spec->text) = value;
    return {true, spec->restart, nullptr, ""};
  }
  double number = 0;
  if (!parseNumber(value, spec->decimal != nullptr, number)) return refuse("value", key + " must be a number");
  if (spec->choices.empty() && !(number >= spec->low && number <= spec->high))
    return refuse("range", key + " must be " + shortNumber(spec->low) + " to " + shortNumber(spec->high));
  if (spec->whole) s.*(spec->whole) = static_cast<uint16_t>(number);
  else s.*(spec->decimal) = static_cast<float>(number);
  return {true, spec->restart, nullptr, ""};
}

// Writes the value as text that setSetting accepts. False when there is no such setting.
inline bool getSetting(const Settings &s, const std::string &key, std::string &out) {
  const settings_detail::Spec *spec = settings_detail::find(key);
  if (!spec) return false;
  if (spec->text) out = s.*(spec->text);
  else if (spec->whole) out = std::to_string(s.*(spec->whole));
  else out = settings_detail::shortNumber(s.*(spec->decimal));
  return true;
}

inline std::vector<std::string> settingKeys() {
  std::vector<std::string> keys;
  for (const auto &spec : settings_detail::specs()) keys.push_back(spec.key);
  return keys;
}

inline bool settingIsText(const std::string &key) {
  const settings_detail::Spec *spec = settings_detail::find(key);
  return spec && spec->text;
}

// The ignored band is off when its end is 0 or before its start.
inline bool ignoreBandOn(const Settings &s) { return s.ignore_to_cm > 0 && s.ignore_from_cm <= s.ignore_to_cm; }

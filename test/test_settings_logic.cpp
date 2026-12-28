#include <cstring>
#include <string>

#include "check.h"
#include "settings_logic.h"

static std::string value(const Settings &s, const std::string &key) {
  std::string out = "?";
  return getSetting(s, key, out) ? out : "no such key";
}

static bool refused(const SetResult &r, const char *error) {
  return !r.ok && !r.restart && std::strcmp(r.error, error) == 0 && !r.message.empty();
}

static void testDefaults() {
  static const char *const expected[][2] = {
      {"name", "presence"},     {"network", "thread"},    {"room_hold_s", "30"},     {"close_enabled", "0"},
      {"close_cm", "100"},      {"close_on_s", "3"},      {"close_off_s", "30"},     {"radar_step_cm", "50"},
      {"range_cm", "700"},      {"ignore_from_cm", "0"},  {"ignore_to_cm", "0"},     {"move_threshold", "40"},
      {"still_threshold", "30"}, {"radar_bluetooth", "0"}, {"heat_factor", "0"},     {"temp_offset_c", "0"}};
  Settings s;
  size_t count = 0;
  for (auto &row : expected) {
    CHECK(value(s, row[0]) == row[1]);
    ++count;
  }
  CHECK(settingKeys().size() == count);
}

static void testKeysFitNvs() {
  for (const std::string &key : settingKeys()) CHECK(key.size() <= 15);
}

static void testSetGood() {
  Settings s;
  SetResult r = setSetting(s, "close_cm", "120");
  CHECK(r.ok && !r.restart && s.close_cm == 120);
  r = setSetting(s, "close_enabled", "1");
  CHECK(r.ok && r.restart && s.close_enabled == 1);
  r = setSetting(s, "network", "wifi");
  CHECK(r.ok && r.restart && s.network == "wifi");
  CHECK(setSetting(s, "temp_offset_c", "-1.5").ok && s.temp_offset_c == -1.5f);
  CHECK(setSetting(s, "heat_factor", "0.5").ok && s.heat_factor == 0.5f);
}

static void testSetRange() {
  Settings s;
  CHECK(refused(setSetting(s, "close_cm", "29"), "range"));
  CHECK(refused(setSetting(s, "close_cm", "301"), "range"));
  CHECK(setSetting(s, "close_cm", "301").message == "close_cm must be 30 to 300");
  CHECK(refused(setSetting(s, "close_cm", "-5"), "range"));
  CHECK(refused(setSetting(s, "close_cm", "65636"), "range"));  // 100 if it wrapped
  CHECK(refused(setSetting(s, "close_cm", "99999999999999999999"), "range"));
  CHECK(refused(setSetting(s, "heat_factor", "0.51"), "range"));
  CHECK(s.close_cm == 100 && s.heat_factor == 0.0f);
}

static void testSetEnds() {
  Settings s;
  CHECK(setSetting(s, "close_cm", "30").ok && setSetting(s, "close_cm", "300").ok);
  CHECK(setSetting(s, "temp_offset_c", "-10").ok && setSetting(s, "temp_offset_c", "10.0").ok);
}

static void testSetValue() {
  Settings s;
  for (const char *bad : {"abc", "12x", "", "nan", "1.5", " 50", "0x40"}) CHECK(refused(setSetting(s, "close_cm", bad), "value"));
  for (const char *bad : {"abc", "0.1x", "", "nan", "inf", "0x0"}) CHECK(refused(setSetting(s, "heat_factor", bad), "value"));
  CHECK(refused(setSetting(s, "network", "zigbee"), "value"));
  CHECK(refused(setSetting(s, "radar_step_cm", "30"), "value"));  // only 20, 50 or 75
  CHECK(s.close_cm == 100 && s.network == "thread" && s.radar_step_cm == 50);
}

static void testSetKey() {
  Settings s;
  CHECK(refused(setSetting(s, "nonsense", "1"), "key"));
  std::string out;
  CHECK(!getSetting(s, "nonsense", out));
}

static void testName() {
  Settings s;
  CHECK(refused(setSetting(s, "name", "bed room"), "value"));
  CHECK(refused(setSetting(s, "name", ""), "value"));
  CHECK(refused(setSetting(s, "name", std::string(32, 'a')), "value"));
  CHECK(setSetting(s, "name", std::string(31, 'a')).ok);
  CHECK(setSetting(s, "name", "room-1").ok && s.name == "room-1");
}

static void testBand() {
  Settings s;
  CHECK(!ignoreBandOn(s));
  CHECK(setSetting(s, "ignore_from_cm", "300").ok && setSetting(s, "ignore_to_cm", "200").ok);
  CHECK(!ignoreBandOn(s));
  CHECK(setSetting(s, "ignore_to_cm", "350").ok && ignoreBandOn(s));
}

static void testReadBackIsExact() {
  Settings a, b;
  CHECK(setSetting(a, "heat_factor", "0.1037").ok && setSetting(a, "temp_offset_c", "-1.25").ok);
  for (const std::string &key : settingKeys()) CHECK(setSetting(b, key, value(a, key)).ok);  // how the store works
  CHECK(b.heat_factor == a.heat_factor && b.temp_offset_c == a.temp_offset_c);
}

static void testSmallHeatFactorSurvives() {
  for (const char *value : {"0.00005", "0.00001", "0.000123"}) {
    Settings a, b;
    std::string text;
    CHECK(setSetting(a, "heat_factor", value).ok && getSetting(a, "heat_factor", text));
    CHECK(text == value && setSetting(b, "heat_factor", text).ok && b.heat_factor == a.heat_factor);
  }
}

int main() {
  testSmallHeatFactorSurvives();
  testDefaults();
  testKeysFitNvs();
  testSetGood();
  testSetRange();
  testSetEnds();
  testSetValue();
  testSetKey();
  testName();
  testBand();
  testReadBackIsExact();
  return checkResult();
}

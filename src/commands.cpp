#include "commands.h"

#include <Arduino.h>

#include <cmath>

#include "line_reader.h"
#include "matter_node.h"
#include "net.h"
#include "unit.h"

namespace {

using Commands::Reply;
using Commands::refuse;

constexpr const char *kVersion = "0.1.0";

// Rounded, and null when it was never read.
void putNumber(JsonVariant out, float value, int decimals = 1) {
  if (std::isnan(value)) out.set(nullptr);
  else out.set(serialized(String(value, decimals)));
}

// Numbers are sent as numbers, and the name and network as text.
void putSetting(JsonVariant out, const std::string &key) {
  std::string value;
  getSetting(Unit::settings(), key, value);
  if (settingIsText(key)) out.set(value);
  else out.set(serialized(value));
}

void replyOk(const Reply &reply, bool restart) {
  JsonDocument doc;
  doc["ok"] = true;
  doc["restart"] = restart;
  reply(doc);
}

void help(const Reply &reply) {
  JsonDocument doc;
  doc["ok"] = true;
  JsonArray commands = doc["commands"].to<JsonArray>();
  for (const char *command : {"help", "status", "get", "get <key>", "set <key> <value>", "defaults", "learn close",
                              "learn temp <c>", "rescan", "watch on", "watch off", "pair", "unpair confirm", "password",
                              "restart"})
    commands.add(command);
  reply(doc);
}

void get(const std::string &key, const Reply &reply) {
  JsonDocument doc;
  doc["ok"] = true;
  std::string value;
  if (key.empty()) {
    JsonObject all = doc["settings"].to<JsonObject>();
    for (const std::string &each : settingKeys()) putSetting(all[each].to<JsonVariant>(), each);
    all["wifi_ssid"] = Unit::access().ssid;
    doc["wifi_password_set"] = !Unit::access().password.empty();
  } else if (getSetting(Unit::settings(), key, value)) {
    doc["key"] = key;
    putSetting(doc["value"].to<JsonVariant>(), key);
  } else if (key == "wifi_ssid") {
    doc["key"] = key;
    doc["value"] = Unit::access().ssid;
  } else {
    return refuse(reply, "key", "Unknown setting: " + key);
  }
  reply(doc);
}

// Changes are made to copies, and used only when every one of them is good.
struct Changes {
  Settings settings = Unit::settings();
  Access access = Unit::access();
  bool settingsChanged = false, accessChanged = false, restart = false;

  bool add(const std::string &key, const std::string &value, const Reply &reply) {
    bool isAccess = isAccessKey(key);
    SetResult result = isAccess ? setAccess(access, key, value) : setSetting(settings, key, value);
    if (!result.ok) {
      refuse(reply, result.error, result.message);
      return false;
    }
    (isAccess ? accessChanged : settingsChanged) = true;
    restart |= result.restart;
    return true;
  }

  bool apply(const Reply &reply) {
    Access before = Unit::access();
    if (!accessChanged || Unit::applyAccess(access)) {
      if (!settingsChanged || Unit::apply(settings)) return true;
      if (accessChanged) Unit::applyAccess(before);
    }
    refuse(reply, "save", "The settings could not be stored");
    return false;
  }
};

void set(const std::string &key, const std::string &value, const Reply &reply) {
  Changes changes;
  if (!changes.add(key, value, reply) || !changes.apply(reply)) return;
  JsonDocument doc;
  doc["ok"] = true;
  doc["key"] = key;
  if (key == "wifi_ssid") doc["value"] = value;
  else if (!isAccessKey(key)) putSetting(doc["value"].to<JsonVariant>(), key);  // a password is never sent back
  doc["restart"] = changes.restart;
  reply(doc);
}

void defaults(const Reply &reply) {
  Settings fresh;
  fresh.network = Unit::settings().network;  // or the page that sent this would lose the unit
  if (Unit::apply(fresh)) replyOk(reply, true);
  else refuse(reply, "save", "The settings could not be stored");
}

void learnClose(const Reply &reply) {
  bool started = Unit::learnClose([reply](const LearnResult &result) {
    if (result.ok) return set("close_cm", std::to_string(result.closeCm), reply);
    std::string error = result.error;
    if (error == "radar") refuse(reply, "radar", "The LD2412 is not answering");
    else if (error == "range") refuse(reply, "range", "The seat is more than 300 cm away");
    else refuse(reply, "spread", "The distance varied too much, or nobody was seen. Sit still and try again");
  });
  if (!started) refuse(reply, "busy", "A learn is already running");
}

void learnTemp(const std::string &text, const Reply &reply) {
  double reference = 0;
  if (!settings_detail::parseNumber(text, true, reference)) return refuse(reply, "value", "Send the room temperature, such as learn temp 20.5");
  HeatLearn result = Unit::learnHeatFrom(static_cast<float>(reference));
  if (result.ok) {
    char factor[16];
    snprintf(factor, sizeof factor, "%.4f", static_cast<double>(result.factor));
    return set("heat_factor", factor, reply);
  }
  if (std::string(result.error) == "warmup") refuse(reply, "warmup", "Let the unit run for 2 hours first, so that it is fully warm");
  else refuse(reply, "range", "The sensor would need a correction outside its limits. Check the thermometer and the ventilation");
}

void rescan(const Reply &reply) {
  if (Unit::rescan()) replyOk(reply, true);
  else refuse(reply, "modules", "The LD2412 and SHT41 must both answer. The saved list was kept");
}

bool matterRuns(const Reply &reply) {
  if (Node::running()) return true;
  if (Unit::state().network != "thread") refuse(reply, "network", "Matter runs only in thread mode");
  else refuse(reply, "modules", "Matter starts when the LD2412 and SHT41 have both answered");
  return false;
}

void pair(const Reply &reply) {
  if (!matterRuns(reply)) return;
  JsonDocument doc;
  doc["ok"] = true;
  doc["paired"] = Node::paired();
  if (!Node::paired()) doc["code"] = Node::code();
  reply(doc);
}

void unpair(const std::string &confirmation, const Reply &reply) {
  if (!matterRuns(reply)) return;
  if (confirmation != "confirm") return refuse(reply, "value", "Send unpair confirm to clear the pairing");
  replyOk(reply, true);
  delay(200);
  Node::unpair();
}

void restart(const Reply &reply) {
  replyOk(reply, true);
  delay(200);  // time for the reply to leave
  ESP.restart();
}

}  // namespace

void Commands::refuse(const Reply &reply, const char *error, const std::string &message) {
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = error;
  doc["message"] = message;
  reply(doc);
}

void Commands::change(JsonObjectConst asked, const Reply &reply) {
  Changes changes;
  for (JsonPairConst each : asked) {
    if (each.value().is<JsonObjectConst>() || each.value().is<JsonArrayConst>() || each.value().isNull())
      return refuse(reply, "value", std::string(each.key().c_str()) + " must be text or a number");
    std::string value = each.value().is<bool>() ? (each.value().as<bool>() ? "1" : "0") : each.value().as<std::string>();
    if (!changes.add(each.key().c_str(), value, reply)) return;
  }
  if (changes.apply(reply)) replyOk(reply, changes.restart);
}

void Commands::status(JsonDocument &doc) {
  Unit::State s = Unit::state();
  doc["ok"] = true;
  doc["fw"] = kVersion;
  doc["name"] = Unit::settings().name;
  doc["uptime_s"] = Unit::uptimeS();
  doc["room"] = s.room;
  doc["close"] = s.close;
  doc["moving_cm"] = s.radar.moving ? s.radar.movingCm : 0;
  doc["still_cm"] = s.radar.still ? s.radar.stillCm : 0;
  putNumber(doc["temp_c"].to<JsonVariant>(), s.climate.tempC);
  putNumber(doc["humidity"].to<JsonVariant>(), s.climate.humidity);
  putNumber(doc["lux"].to<JsonVariant>(), s.climate.lux);
  if (s.climate.co2 < 0) doc["co2_ppm"] = nullptr;
  else doc["co2_ppm"] = s.climate.co2;
  putNumber(doc["temp_raw_c"].to<JsonVariant>(), s.climate.rawC);
  putNumber(doc["humidity_raw"].to<JsonVariant>(), s.climate.rawRh);
  putNumber(doc["chip_c"].to<JsonVariant>(), s.climate.chipC);
  JsonArray modules = doc["modules"].to<JsonArray>();
  for (const std::string &name : moduleNames(s.modules)) modules.add(name);
  JsonArray faults = doc["faults"].to<JsonArray>();
  for (const std::string &fault : s.faults) faults.add(fault);
  doc["network"] = s.network;
  doc["paired"] = Node::paired();
  Net::State net = Net::state();
  doc["online"] = Node::online() || net.connected;
  if (s.network == "wifi") {
    doc["address"] = net.address;
    doc["ip"] = net.ip;
    doc["own_wifi"] = net.ownWifi;
  }
}

void Commands::run(const std::string &line, Reply reply) {
  Command c = splitCommand(line);
  if (c.verb == "help") help(reply);
  else if (c.verb == "status") {
    JsonDocument doc;
    status(doc);
    reply(doc);
  } else if (c.verb == "get") get(c.key, reply);
  else if (c.verb == "set") set(c.key, isAccessKey(c.key) ? c.exact : c.value, reply);
  else if (c.verb == "defaults") defaults(reply);
  else if (c.verb == "learn" && c.key == "close") learnClose(reply);
  else if (c.verb == "learn" && c.key == "temp") learnTemp(c.value, reply);
  else if (c.verb == "rescan") rescan(reply);
  else if (c.verb == "pair") pair(reply);
  else if (c.verb == "unpair") unpair(c.key, reply);
  else if (c.verb == "restart") restart(reply);
  else refuse(reply, "command", "Unknown command. Send help for the list");
}

#include "console.h"

#include <Arduino.h>

#include <string>

#include "line_reader.h"
#include "store.h"

namespace {

LineReader reader;
Settings *settings = nullptr;

void replyError(const char *error, const std::string &message) {
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = error;
  doc["message"] = message;
  Console::reply(doc);
}

void replyOk(bool restart) {
  JsonDocument doc;
  doc["ok"] = true;
  doc["restart"] = restart;
  Console::reply(doc);
}

void help() {
  JsonDocument doc;
  doc["ok"] = true;
  JsonArray commands = doc["commands"].to<JsonArray>();
  for (const char *command : {"help", "get", "get <key>", "set <key> <value>", "defaults", "restart"}) commands.add(command);
  Console::reply(doc);
}

// Numbers are sent as numbers, and the name and network as text.
void putValue(JsonVariant out, const std::string &key) {
  std::string value;
  getSetting(*settings, key, value);
  if (settingIsText(key)) out.set(value);
  else out.set(serialized(value));
}

void get(const std::string &key) {
  JsonDocument doc;
  doc["ok"] = true;
  std::string value;
  if (key.empty()) {
    JsonObject all = doc["settings"].to<JsonObject>();
    for (const std::string &each : settingKeys()) putValue(all[each].to<JsonVariant>(), each);
  } else if (getSetting(*settings, key, value)) {
    doc["key"] = key;
    putValue(doc["value"].to<JsonVariant>(), key);
  } else {
    return replyError("key", "Unknown setting: " + key);
  }
  Console::reply(doc);
}

// Takes effect only once it is in flash, so what `get` shows is what survives a restart.
bool keep(const Settings &changed) {
  if (!Store::save(changed)) {
    Store::save(*settings);
    replyError("save", "The setting could not be stored");
    return false;
  }
  *settings = changed;
  return true;
}

void set(const std::string &key, const std::string &value) {
  Settings changed = *settings;
  SetResult result = setSetting(changed, key, value);
  if (!result.ok) return replyError(result.error, result.message);
  if (!keep(changed)) return;
  JsonDocument doc;
  doc["ok"] = true;
  doc["key"] = key;
  putValue(doc["value"].to<JsonVariant>(), key);
  doc["restart"] = result.restart;
  Console::reply(doc);
}

void restart() {
  replyOk(true);
  delay(200);  // time for the reply to leave
  ESP.restart();
}

void run(const std::string &line) {
  Command command = splitCommand(line);
  if (command.verb == "help") help();
  else if (command.verb == "get") get(command.key);
  else if (command.verb == "set") set(command.key, command.value);
  else if (command.verb == "defaults") {
    if (keep(Settings())) replyOk(true);
  } else if (command.verb == "restart") restart();
  else replyError("command", "Unknown command. Send help for the list");
}

}  // namespace

void Console::begin(Settings &live) {
  settings = &live;
  // With no wait for the PC, a reply longer than the send buffer would be cut short.
  Serial.setTxBufferSize(2048);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // or the loop stalls when no PC is listening
}

void Console::poll() {
  // At most one command per call, so a flood of input cannot hold up the loop.
  while (Serial.available()) {
    std::string line;
    switch (reader.feed(static_cast<char>(Serial.read()), line)) {
      case LineReader::Line: run(line); return;
      case LineReader::TooLong: replyError("command", "The line is longer than 96 characters"); return;
      case LineReader::None: break;
    }
  }
}

void Console::reply(const JsonDocument &doc) {
  String text;
  serializeJson(doc, text);
  Serial.println(text);
}

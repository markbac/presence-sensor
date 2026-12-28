#include "console.h"

#include <Arduino.h>

#include "commands.h"
#include "line_reader.h"
#include "radar.h"
#include "unit.h"

namespace {

constexpr uint32_t kWatchEveryMs = 200;

LineReader reader;
bool watching = false;
uint32_t watchedMs = 0;

void send(const JsonDocument &doc) {
  String text;
  serializeJson(doc, text);
  Serial.println(text);
}

void sendReading() {
  if (!watching || millis() - watchedMs < kWatchEveryMs) return;
  watchedMs = millis();
  Unit::State s = Unit::state();
  JsonDocument doc;
  JsonObject w = doc["watch"].to<JsonObject>();
  w["ms"] = millis();
  w["moving_cm"] = s.radar.moving ? s.radar.movingCm : 0;
  w["moving_energy"] = s.radar.moving ? s.radar.movingEnergy : 0;
  w["still_cm"] = s.radar.still ? s.radar.stillCm : 0;
  w["still_energy"] = s.radar.still ? s.radar.stillEnergy : 0;
  w["room"] = s.room;
  w["close"] = s.close;
  if (Radar::found2450()) {
    JsonArray targets = w["targets_mm"].to<JsonArray>();
    for (int i = 0; i < 3; ++i) {
      const Position &p = Radar::positions()[i];
      if (!p.present) continue;
      JsonArray xy = targets.add<JsonArray>();
      xy.add(p.xMm);
      xy.add(p.yMm);
    }
  }
  send(doc);
}

// Only over USB: whoever holds the unit may see the password.
void sendPassword() {
  JsonDocument doc;
  doc["ok"] = true;
  doc["web_password"] = Unit::access().webPassword;
  send(doc);
}

void run(const std::string &line) {
  Command c = splitCommand(line);
  if (c.verb == "password") return sendPassword();
  if (c.verb != "watch") return Commands::run(line, send);
  if (c.key != "on" && c.key != "off") return Commands::refuse(send, "value", "Send watch on or watch off");
  watching = c.key == "on";
  JsonDocument doc;
  doc["ok"] = true;
  doc["watch"] = watching;
  send(doc);
}

}  // namespace

void Console::begin() {
  // With no wait for the PC, a reply longer than the send buffer would be lost.
  Serial.setTxBufferSize(2048);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // or the loop stalls when no PC is listening
  Unit::onReading(sendReading);
}

void Console::poll() {
  // At most one command per call, so a flood of input cannot hold up the loop.
  while (Serial.available()) {
    std::string line;
    switch (reader.feed(static_cast<char>(Serial.read()), line)) {
      case LineReader::Line: run(line); return;
      case LineReader::TooLong: Commands::refuse(send, "command", "The line is longer than 96 characters"); return;
      case LineReader::None: break;
    }
  }
}

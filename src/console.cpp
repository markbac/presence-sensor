#include "console.h"

#include <Arduino.h>

#include <string>

#include "line_reader.h"

namespace {

LineReader reader;

void replyError(const char *error, const std::string &message) {
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = error;
  doc["message"] = message;
  Console::reply(doc);
}

void help() {
  JsonDocument doc;
  doc["ok"] = true;
  JsonArray commands = doc["commands"].to<JsonArray>();
  commands.add("help");
  Console::reply(doc);
}

void run(const std::string &line) {
  if (line == "help") help();
  else replyError("command", "Unknown command. Send help for the list");
}

}  // namespace

void Console::begin() {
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

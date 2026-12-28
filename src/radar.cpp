#include "radar.h"

#include <Arduino.h>

#include "radar_setup.h"

namespace {

constexpr uint8_t kOutPin = D0, kTx2450 = D2, kRx2450 = D3, kTx2412 = D6, kRx2412 = D7;
constexpr uint32_t kSilentMs = 10000, kReplyMs = 500, kRetryMs = 30000, kWakeMs = 3000;
constexpr int kTries = 3, kBytesPerPoll = 256;

bool started = false;

Ld2412Parser parser2412;
Ld2412ReplyParser replies;
RadarReading reading{};
bool fresh = false, seen2412 = false;
uint32_t lastReadingMs = 0, wokenMs = 0;

Ld2450Parser parser2450;
Position targets[3] = {};
bool seen2450 = false;

// Setting up runs one command at a time, each waiting for its reply.
struct Setup {
  std::vector<std::vector<uint8_t>> commands;
  size_t next = 0;
  int tries = 0;
  uint32_t sentMs = 0;
  bool active = false, failed = false;
  uint32_t failedMs = 0;
} job;
Settings wanted;
int appliedStepCm = -1, appliedBluetooth = -1;  // -1: not known, so send everything

void sendCurrent() {
  const std::vector<uint8_t> &command = job.commands[job.next];
  Serial1.write(command.data(), command.size());
  job.sentMs = millis();
  ++job.tries;
}

// A module whose configuration was left open sends no readings, for example after a restart during a set-up.
void closeConfiguration() {
  std::vector<uint8_t> close = ld2412Command(0xFE);
  Serial1.write(close.data(), close.size());
  wokenMs = millis();
}

void startSetup() {
  bool full = appliedStepCm != wanted.radar_step_cm || appliedBluetooth != wanted.radar_bluetooth;
  job.commands = radarSetup(wanted, full);
  if (full) appliedStepCm = appliedBluetooth = -1;  // until it has finished
  job.next = 0;
  job.tries = 0;
  job.active = true;
  sendCurrent();
}

void failSetup() {
  job.active = false;
  job.failed = true;
  job.failedMs = millis();
  appliedStepCm = appliedBluetooth = -1;
  closeConfiguration();
  Serial.println("# radar: the LD2412 did not accept its settings");
}

void onReply(const CommandReply &reply) {
  if (!job.active || reply.command != job.commands[job.next][6]) return;
  if (!reply.ok) return failSetup();
  job.tries = 0;
  if (++job.next < job.commands.size()) return sendCurrent();
  job.active = job.failed = false;
  appliedStepCm = wanted.radar_step_cm;
  appliedBluetooth = wanted.radar_bluetooth;
  Serial.println("# radar: LD2412 set up");
}

void pollSetup() {
  uint32_t now = millis();
  if (!job.active && now - lastReadingMs >= kWakeMs && now - wokenMs >= kWakeMs) closeConfiguration();
  if (job.active && millis() - job.sentMs >= kReplyMs) {
    if (job.tries < kTries) sendCurrent();
    else failSetup();
  }
  if (job.failed && !job.active && seen2412 && millis() - job.failedMs >= kRetryMs) startSetup();
}

}  // namespace

void Radar::begin(const Settings &s) {
  wanted = s;
  pinMode(kOutPin, INPUT_PULLDOWN);
  Serial1.setRxBufferSize(1024);
  Serial1.begin(115200, SERIAL_8N1, kRx2412, kTx2412);
  Serial0.setRxBufferSize(1024);
  Serial0.begin(256000, SERIAL_8N1, kRx2450, kTx2450);
  lastReadingMs = millis();
  closeConfiguration();
  started = true;
}

void Radar::poll() {
  for (int i = 0; i < kBytesPerPoll && Serial1.available(); ++i) {
    uint8_t b = Serial1.read();
    CommandReply reply;
    if (replies.feed(b, reply)) onReply(reply);
    if (!parser2412.feed(b, reading)) continue;
    fresh = true;
    lastReadingMs = millis();
    if (seen2412) continue;
    seen2412 = true;
    startSetup();  // the first reading shows that the module is ready
  }
  for (int i = 0; i < kBytesPerPoll && Serial0.available(); ++i)
    if (parser2450.feed(Serial0.read(), targets)) seen2450 = true;
  pollSetup();
}

bool Radar::latest(RadarReading &out) {
  out = reading;
  bool isNew = fresh;
  fresh = false;
  return isNew;
}

const Position *Radar::positions() { return targets; }
bool Radar::silent() { return millis() - lastReadingMs >= kSilentMs; }
bool Radar::outPin() { return digitalRead(kOutPin); }
bool Radar::found2412() { return seen2412; }
bool Radar::found2450() { return seen2450; }
bool Radar::setupFailed() { return job.failed; }

bool Radar::configure(const Settings &s) {
  if (!started) return false;
  wanted = s;
  if (seen2412) startSetup();  // otherwise the first reading starts it
  return true;
}

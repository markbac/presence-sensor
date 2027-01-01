#include "radar.h"

#include <Arduino.h>

#include "pins.h"
#include "radar_setup.h"

namespace {

constexpr uint32_t kSilentMs = 10000, kReplyMs = 500, kRetryMs = 30000, kWakeMs = 3000, kGroupMs = 300;
constexpr int kTries = 3, kBytesPerPoll = 256;

bool started = false;

enum class Kind : uint8_t { Unknown, Ld2412, Ld2420 };  // on the first port
Kind kind = Kind::Unknown;

Ld2412Parser parser2412;
Ld2420Parser parser2420;
Ld2420TextParser text2420;
bool energySeen = false;  // the LD2420 has obeyed its set-up
Ld2412ReplyParser replies;
RadarReading reading{};
bool fresh = false;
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
  int stepCm = 0, bluetooth = 0;
} job;
Settings wanted;
bool changed = false;     // `wanted` has not been sent yet
uint32_t changedMs = 0;
bool restarting = false;  // the module was told to restart, and has not sent a reading since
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
  job.commands = kind == Kind::Ld2420 ? ld2420Setup(wanted) : radarSetup(wanted, full);
  if (full) appliedStepCm = appliedBluetooth = -1;  // until it has finished
  job.stepCm = wanted.radar_step_cm;
  job.bluetooth = wanted.radar_bluetooth;
  changed = false;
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
  Serial.println("# radar: it did not accept its settings");
}

void onReply(const CommandReply &reply) {
  if (!job.active || reply.command != job.commands[job.next][6]) return;
  if (!reply.ok) return failSetup();
  job.tries = 0;
  if (++job.next < job.commands.size()) return sendCurrent();
  job.active = job.failed = false;
  restarting = reply.command == 0xA3;
  appliedStepCm = job.stepCm;
  appliedBluetooth = job.bluetooth;
  Serial.println(kind == Kind::Ld2420 ? "# radar: LD2420 set up" : "# radar: LD2412 set up");
}

void pollSetup() {
  uint32_t now = millis();
  if (!job.active && now - lastReadingMs >= kWakeMs && now - wokenMs >= kWakeMs) closeConfiguration();
  if (job.active && millis() - job.sentMs >= kReplyMs) {
    if (job.tries < kTries) sendCurrent();
    else failSetup();
  }
  // Settings often change several at a time, so they are sent together, and never to a module that is restarting.
  if (changed && !job.active && !restarting && now - changedMs >= kGroupMs) startSetup();
  if (job.failed && !job.active && kind != Kind::Unknown && millis() - job.failedMs >= kRetryMs) startSetup();
}

// True when this byte completes a reading. Both kinds of radar are listened for until one has answered.
bool readByte(uint8_t b) {
  if (kind != Kind::Ld2420 && parser2412.feed(b, reading)) {
    if (kind == Kind::Unknown) kind = Kind::Ld2412, changed = true;
    return true;
  }
  if (kind == Kind::Ld2412) return false;
  bool energy = parser2420.feed(b, reading), text = text2420.feed(b, reading);
  if (!energy && !text) return false;
  // Text after energy frames means that the module lost its set-up, for example in a short power cut.
  if (kind == Kind::Unknown || (text && energySeen)) kind = Kind::Ld2420, changed = true;
  energySeen = energy;
  return true;
}

}  // namespace

void Radar::begin(const Settings &s) {
  wanted = s;
  pinMode(kPins.radarOut, INPUT_PULLDOWN);
  Serial1.setRxBufferSize(1024);
  Serial1.begin(115200, SERIAL_8N1, kPins.radarRx, kPins.radarTx);
  Serial0.setRxBufferSize(1024);
  Serial0.begin(256000, SERIAL_8N1, kPins.positionRx, kPins.positionTx);
  lastReadingMs = millis();
  closeConfiguration();
  started = true;
}

void Radar::poll() {
  for (int i = 0; i < kBytesPerPoll && Serial1.available(); ++i) {
    uint8_t b = Serial1.read();
    CommandReply reply;
    if (replies.feed(b, reply)) onReply(reply);
    if (!readByte(b)) continue;
    fresh = true;
    lastReadingMs = millis();
    restarting = false;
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
bool Radar::outPin() { return digitalRead(kPins.radarOut); }
bool Radar::found2412() { return kind == Kind::Ld2412; }
bool Radar::found2420() { return kind == Kind::Ld2420; }
bool Radar::found2450() { return seen2450; }
bool Radar::setupFailed() { return job.failed; }

bool Radar::configure(const Settings &s) {
  if (!started) return false;
  wanted = s;
  changed = kind != Kind::Unknown;  // otherwise the first reading starts it
  changedMs = millis();
  return true;
}

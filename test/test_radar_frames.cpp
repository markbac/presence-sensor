#include <cstdint>
#include <vector>

#include "check.h"
#include "radar_frames.h"

using Bytes = std::vector<uint8_t>;

// Someone still at 240 cm, energy 60: the example in the interface document.
static const Bytes kStillFrame = {0xF4, 0xF3, 0xF2, 0xF1, 0x0B, 0x00, 0x02, 0xAA, 0x02, 0x00, 0x00,
                                  0x00, 0xF0, 0x00, 0x3C, 0x55, 0x00, 0xF8, 0xF7, 0xF6, 0xF5};

static uint8_t low(uint16_t v) { return v & 0xFF; }
static uint8_t high(uint16_t v) { return v >> 8; }

static Bytes frame(uint8_t state, uint16_t moving, uint16_t still, uint8_t type = 0x02, const Bytes &extra = {}) {
  Bytes data = {type, 0xAA, state, low(moving), high(moving), 50, low(still), high(still), 60};
  data.insert(data.end(), extra.begin(), extra.end());
  data.push_back(0x55);
  data.push_back(0x00);
  Bytes out = {0xF4, 0xF3, 0xF2, 0xF1, low(data.size()), high(data.size())};
  out.insert(out.end(), data.begin(), data.end());
  for (uint8_t b : {0xF8, 0xF7, 0xF6, 0xF5}) out.push_back(b);
  return out;
}

static int feed(Ld2412Parser &parser, const Bytes &bytes, RadarReading &out) {
  int frames = 0;
  for (uint8_t b : bytes) frames += parser.feed(b, out);
  return frames;
}

static void testStillFrame() {
  Ld2412Parser p;
  RadarReading r{};
  CHECK(feed(p, kStillFrame, r) == 1);
  CHECK(r.still && !r.moving && r.any());
  CHECK(r.stillCm == 240 && r.stillEnergy == 60 && r.nearestCm() == 240);
}

static void testBothTargets() {
  Ld2412Parser p;
  RadarReading r{};
  CHECK(feed(p, frame(3, 300, 90), r) == 1);
  CHECK(r.moving && r.still && r.movingCm == 300 && r.movingEnergy == 50);
  CHECK(r.nearestCm() == 90);
}

static void testStateMasks() {
  Ld2412Parser p;
  RadarReading r{};
  CHECK(feed(p, frame(1, 300, 90), r) == 1);
  CHECK(r.nearestCm() == 300);  // the still field is stale
}

static void testNoTarget() {
  Ld2412Parser p;
  RadarReading r{};
  CHECK(feed(p, frame(0, 300, 90), r) == 1);
  CHECK(!r.any() && r.nearestCm() == 0);
}

static void testZeroDistanceIsNotNearest() {
  Ld2412Parser p;
  RadarReading r{};
  CHECK(feed(p, frame(3, 0, 90), r) == 1);
  CHECK(r.nearestCm() == 90);
}

static void testSplitDelivery() {
  Ld2412Parser p;
  RadarReading r{};
  Bytes first(kStillFrame.begin(), kStillFrame.begin() + 10), second(kStillFrame.begin() + 10, kStillFrame.end());
  CHECK(feed(p, first, r) == 0);
  CHECK(feed(p, second, r) == 1);
}

static void testNoiseThenFrame() {
  Ld2412Parser p;
  RadarReading r{};
  uint32_t seed = 12345;
  Bytes bytes;
  for (int i = 0; i < 30; ++i) {
    seed = seed * 1103515245u + 12345u;
    bytes.push_back(seed >> 16);
  }
  bytes.push_back(0xF4);
  bytes.push_back(0xF3);
  bytes.insert(bytes.end(), kStillFrame.begin(), kStillFrame.end());
  CHECK(feed(p, bytes, r) == 1);
  CHECK(r.stillCm == 240);
}

static void testBadLength() {
  Ld2412Parser p;
  RadarReading r{};
  CHECK(feed(p, {0xF4, 0xF3, 0xF2, 0xF1, 0xFF, 0xFF}, r) == 0);
  CHECK(feed(p, kStillFrame, r) == 1);
  CHECK(feed(p, {0xF4, 0xF3, 0xF2, 0xF1, 0x00, 0x00}, r) == 0);  // too short to hold a reading
  CHECK(feed(p, kStillFrame, r) == 1);
}

static void testBadFooter() {
  Ld2412Parser p;
  RadarReading r{};
  Bytes bad = kStillFrame;
  bad.back() = 0x00;
  CHECK(feed(p, bad, r) == 0);
  CHECK(feed(p, kStillFrame, r) == 1);
}

static void testCutFrameThenGood() {
  Ld2412Parser p;
  RadarReading r{};
  Bytes bytes(kStillFrame.begin(), kStillFrame.begin() + 12);  // the rest was lost
  Bytes good = frame(1, 150, 0);
  bytes.insert(bytes.end(), good.begin(), good.end());
  CHECK(feed(p, bytes, r) == 1);
  CHECK(r.nearestCm() == 150);
}

static void testManyFrames() {
  Ld2412Parser p;
  RadarReading r{};
  int frames = 0;
  for (int i = 0; i < 50; ++i) frames += feed(p, kStillFrame, r);
  CHECK(frames == 50);
}

static void testEngineering() {
  Ld2412Parser p;
  RadarReading r{};
  CHECK(feed(p, frame(3, 300, 90, 0x01, Bytes(30, 0x11)), r) == 1);
  CHECK(r.movingCm == 300 && r.stillCm == 90 && r.stillEnergy == 60);
}

static void testCommandEnable() {
  CHECK(ld2412Command(0xFF, {0x01, 0x00}) ==
        (Bytes{0xFD, 0xFC, 0xFB, 0xFA, 0x04, 0x00, 0xFF, 0x00, 0x01, 0x00, 0x04, 0x03, 0x02, 0x01}));
}

static void testCommandEnd() {
  CHECK(ld2412Command(0xFE) == (Bytes{0xFD, 0xFC, 0xFB, 0xFA, 0x02, 0x00, 0xFE, 0x00, 0x04, 0x03, 0x02, 0x01}));
}

static void testLd2450Signs() {
  Bytes bytes = {0xAA, 0xFF, 0x03, 0x00, 0x0E, 0x03, 0xB1, 0x86, 0x10, 0x00, 0x40, 0x01};
  bytes.resize(28, 0x00);
  bytes.push_back(0x55);
  bytes.push_back(0xCC);
  Ld2450Parser p;
  Position out[3] = {};
  int frames = 0;
  for (int round = 0; round < 2; ++round)
    for (uint8_t b : bytes) frames += p.feed(b, out);
  CHECK(frames == 2);
  CHECK(out[0].present && out[0].xMm == -782 && out[0].yMm == 1713 && out[0].speedCmS == -16);
  CHECK(!out[1].present && !out[2].present);
}

static void testLd2450Resync() {
  Bytes bytes = {0xAA, 0xFF, 0xAA, 0xFF, 0x03, 0x00};
  bytes.resize(30, 0x00);
  bytes.push_back(0x55);
  bytes.push_back(0xCC);
  Ld2450Parser p;
  Position out[3] = {};
  int frames = 0;
  for (uint8_t b : bytes) frames += p.feed(b, out);
  CHECK(frames == 1);
}

static void testBadTail() {
  Ld2412Parser p;
  RadarReading r{};
  Bytes bad = kStillFrame;
  bad[16] = 0x77;  // should be 00
  CHECK(feed(p, bad, r) == 0);
}

static int feedReplies(Ld2412ReplyParser &parser, const Bytes &bytes, CommandReply &out) {
  int replies = 0;
  for (uint8_t b : bytes) replies += parser.feed(b, out);
  return replies;
}

static void testReply() {
  Ld2412ReplyParser p;
  CommandReply r{};
  // Between readings, as it arrives while the module is still sending them.
  Bytes bytes = kStillFrame;
  for (uint8_t b : {0xFD, 0xFC, 0xFB, 0xFA, 0x08, 0x00, 0xFF, 0x01, 0x00, 0x00, 0x01, 0x00, 0x40, 0x00, 0x04, 0x03, 0x02, 0x01})
    bytes.push_back(b);
  CHECK(feedReplies(p, bytes, r) == 1);
  CHECK(r.command == 0xFF && r.ok);
}

static void testReplyFailure() {
  Ld2412ReplyParser p;
  CommandReply r{};
  CHECK(feedReplies(p, {0xFD, 0xFC, 0xFB, 0xFA, 0x04, 0x00, 0x02, 0x01, 0x01, 0x00, 0x04, 0x03, 0x02, 0x01}, r) == 1);
  CHECK(r.command == 0x02 && !r.ok);
  // Our own command, echoed by a crossed wire, is not a reply.
  CHECK(feedReplies(p, ld2412Command(0xFF, {1, 0}), r) == 0);
}

static void testImpossibleValues() {
  Ld2412Parser p;
  RadarReading r{};
  CHECK(feed(p, frame(2, 0, 1200), r) == 1);       // a little past the 10.5 m the module can report
  CHECK(feed(p, frame(2, 0, 1201), r) == 0);
  CHECK(feed(p, frame(1, 40000, 0), r) == 0);
  CHECK(feed(p, frame(1, 100, 40000), r) == 1);    // the still distance does not count in this state
  Bytes loud = kStillFrame;
  loud[14] = 101;                                  // energy is 0 to 100
  CHECK(feed(p, loud, r) == 0);
}

int main() {
  testImpossibleValues();
  testBadTail();
  testReply();
  testReplyFailure();
  testStillFrame();
  testBothTargets();
  testStateMasks();
  testNoTarget();
  testZeroDistanceIsNotNearest();
  testSplitDelivery();
  testNoiseThenFrame();
  testBadLength();
  testBadFooter();
  testCutFrameThenGood();
  testManyFrames();
  testEngineering();
  testCommandEnable();
  testCommandEnd();
  testLd2450Signs();
  testLd2450Resync();
  return checkResult();
}

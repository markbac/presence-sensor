// Decides room and close presence from radar readings. No Arduino calls, so it is tested on the PC.
// Times are compared only as uint32_t(now - then), so they survive millis() wrapping after 49 days.
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

// On at once, off when nobody has been seen for holdS.
class RoomPresence {
 public:
  bool update(bool any, uint32_t nowMs, uint16_t holdS) {
    if (any) {
      occupied_ = true;
      lastSeenMs_ = nowMs;
    } else if (occupied_ && uint32_t(nowMs - lastSeenMs_) >= holdS * 1000u) {
      occupied_ = false;
    }
    return occupied_;
  }

 private:
  bool occupied_ = false;
  uint32_t lastSeenMs_ = 0;
};

// On after someone stays within closeCm for onS, off after they are gone for offS.
class ClosePresence {
 public:
  bool update(uint16_t nearestCm, uint32_t nowMs, uint16_t closeCm, uint16_t onS, uint16_t offS) {
    static constexpr uint16_t kEdgeCm = 25;  // stops the light flickering at the edge
    bool within = nearestCm > 0 && nearestCm <= closeCm;
    bool gone = nearestCm == 0 || nearestCm > closeCm + kEdgeCm;
    switch (state_) {
      case Away:
        if (within) enter(Arriving, nowMs);
        break;
      case Arriving:
        if (!within) state_ = Away;
        else if (elapsed(nowMs, onS)) state_ = Close;
        break;
      case Close:
        if (gone) enter(Leaving, nowMs);
        break;
      case Leaving:
        if (!gone) state_ = Close;  // the edge counts, or one missed reading would switch off someone sitting there
        else if (elapsed(nowMs, offS)) state_ = Away;
        break;
    }
    return state_ == Close || state_ == Leaving;
  }

 private:
  enum State { Away, Arriving, Close, Leaving };

  void enter(State state, uint32_t nowMs) {
    state_ = state;
    sinceMs_ = nowMs;
  }
  bool elapsed(uint32_t nowMs, uint16_t seconds) const { return uint32_t(nowMs - sinceMs_) >= seconds * 1000u; }

  State state_ = Away;
  uint32_t sinceMs_ = 0;
};

struct LearnResult {
  bool ok;
  uint16_t closeCm;
  const char *error;
};

// Works out close_cm from the distances seen while someone sits in the seat. Zeros are ignored.
inline LearnResult learnClose(std::vector<uint16_t> nearestCm) {
  static constexpr size_t kFewest = 20;
  static constexpr int kWidestCm = 100, kMarginCm = 30, kLowestCm = 30, kHighestCm = 300;
  nearestCm.erase(std::remove(nearestCm.begin(), nearestCm.end(), 0), nearestCm.end());
  if (nearestCm.size() < kFewest) return {false, 0, "spread"};
  std::sort(nearestCm.begin(), nearestCm.end());
  auto percentile = [&](size_t p) { return int(nearestCm[(nearestCm.size() - 1) * p / 100]); };
  if (percentile(90) - percentile(10) > kWidestCm) return {false, 0, "spread"};
  if (percentile(50) > kHighestCm) return {false, 0, "range"};  // too far for close to ever turn on
  int close = std::clamp(percentile(50) + kMarginCm, kLowestCm, kHighestCm);
  return {true, static_cast<uint16_t>(close), nullptr};
}

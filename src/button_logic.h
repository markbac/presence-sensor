// The button on the side of the case. No Arduino calls, so it is tested on the PC.
#pragma once
#include <cstdint>

class HoldButton {
 public:
  enum class Press { None, SwitchMode, Clear };

  // Held 3 to 10 s and let go: SwitchMode. Held 10 s: Clear, once. A shorter press does nothing.
  // The button must have been seen released first, so a stuck one never acts.
  Press update(bool pressed, uint32_t nowMs) {
    if (!pressed) {
      bool medium = state_ == State::Held && nowMs - sinceMs_ >= kSwitchMs;
      state_ = State::Released;
      return medium ? Press::SwitchMode : Press::None;
    }
    if (state_ == State::Released) {
      state_ = State::Held;
      sinceMs_ = nowMs;
    }
    if (state_ != State::Held || nowMs - sinceMs_ < kClearMs) return Press::None;
    state_ = State::Done;
    return Press::Clear;
  }

  // The light on the board: blinks when letting go would switch the mode, steady once cleared.
  bool light(uint32_t nowMs) const {
    if (state_ == State::Done) return true;
    uint32_t held = nowMs - sinceMs_;
    return state_ == State::Held && held >= kSwitchMs && (held - kSwitchMs) / kBlinkMs % 2 == 0;
  }

 private:
  static constexpr uint32_t kSwitchMs = 3000, kClearMs = 10000, kBlinkMs = 250;
  enum class State { Unknown, Released, Held, Done } state_ = State::Unknown;
  uint32_t sinceMs_ = 0;
};

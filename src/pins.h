// Which GPIO does what, for each board the firmware can be built for. No Arduino calls, so it is tested on the PC.
#pragma once
#include <cstdint>

struct BoardPins {
  uint8_t radarOut, radarTx, radarRx;  // LD2412. TX and RX are seen from the ESP32
  uint8_t positionTx, positionRx;      // LD2450
  uint8_t sda, scl;
  uint8_t button;    // to GND
  bool lightOnHigh;  // the level that lights LED_BUILTIN
};

// Seeed XIAO ESP32-C6, as on the circuit board: D0, D6, D7, D2, D3, D4, D5, D8.
constexpr BoardPins kXiao{0, 16, 17, 2, 21, 22, 23, 19, false};

// Seeed XIAO ESP32-C5: the same places on the board, with other GPIO numbers (ADR-023).
constexpr BoardPins kXiaoC5{1, 11, 12, 25, 7, 23, 24, 8, false};

// Waveshare ESP32-C6-DEV-KIT-N8, for the breadboard only. Its USB serial chip drives 17 and listens to 16.
constexpr BoardPins kWaveshare{0, 18, 20, 2, 21, 22, 23, 19, true};

#if defined(BOARD_WAVESHARE)
constexpr BoardPins kPins = kWaveshare;
#elif defined(BOARD_XIAO_C5)
constexpr BoardPins kPins = kXiaoC5;
#else
constexpr BoardPins kPins = kXiao;
#endif

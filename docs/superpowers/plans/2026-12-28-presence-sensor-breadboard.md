# Presence Sensor, Stage 1: Firmware and Breadboard Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Prove on a breadboard that one LD2412 unit holds presence for a still person, separates a dressing table seat from a bed, and reports to Home Assistant over Matter.

**Architecture:** All decisions (frames, presence, settings, heat) live in header-only C++ with no Arduino calls, tested on the PC with g++. Thin hardware files feed them and publish the results. Modules are found once and remembered.

**Tech Stack:** C++17, PlatformIO, pioarduino platform 55.03.312, Arduino-ESP32 3.3.12 with its Matter library, g++ for tests.

**Spec:** `docs/superpowers/specs/2026-12-28-presence-sensor-design.md`. Exact formats, settings and limits: `docs/api/00_interfaces.md` ("the interface spec"). Behaviour: `docs/architecture/04_firmware.md`.

## Stages

1. **This plan:** firmware and breadboard.
2. PCB plan: written after Task 10 passes, from measured modules. KiCad must be installed first.
3. Enclosure plan: small and large cases, vents, and heat calibration in the case.
4. Assembly plan: finished units, and the final Home Assistant rules.

Tasks 1 to 5 need no parts. Tasks 6 to 9 can be compiled without parts, but need them for their bench steps.

## Global Constraints

- `platform` is exactly `https://github.com/pioarduino/platform-espressif32/releases/download/55.03.312/platform-espressif32.zip`. Never `espressif32` alone: that selects another platform and removes the shared framework.
- Board `seeed_xiao_esp32c6`, partitions `huge_app.csv`, processor 80 MHz, C++17.
- Pins: D0 LD2412 OUT, D2/D3 TX/RX for LD2450, D4/D5 SDA/SCL, D6/D7 TX/RX for LD2412, D8 button.
- Everything is powered from the XIAO: radars from 5V, I2C modules from 3V3.
- Call `Serial.setTxTimeoutMs(0)`, or the loop stalls when no PC is listening.
- `loop()` never blocks for more than 50 ms.
- `firmware.bin` stays below 3145728 bytes. A bare Matter test sketch is already 2726816, so avoid large libraries.
- Copy no files from FeatureNAB/mmWave-Sensor. Commit no Wi-Fi details or pairing codes.
- Work on a branch `breadboard` from `main`.
- This repo is public. Commit no recordings, real device names, room details or times of day. Recordings go in `build/` and personal notes in `local/`; Git ignores both.

## Review Focus

- Radar bytes arrive cut in half or with noise: the parser finds the next good frame and never reports a wrong distance (Task 2).
- `millis()` wraps after 49 days: holds and delays still end on time (Task 3).
- The radar flickers between no target and a target while someone is still: the light stays on (Task 3).
- A dark room reads 0 lux: the unit sends 1 lux, and the library does not refuse it (Task 7).
- A cable comes loose after pairing: the endpoints stay the same and `status` shows a fault (Task 5).

## Files

| File | Responsibility |
|---|---|
| `platformio.ini` | Build settings |
| `src/radar_frames.h` | Bytes to readings, and command bytes |
| `src/presence_logic.h` | Room and close presence, learning the distance |
| `src/climate_logic.h` | Heat correction, humidity, change filters, CO2 level |
| `src/settings_logic.h` | Settings, limits, get and set |
| `src/modules_logic.h` | Module list and endpoint order |
| `src/radar.{h,cpp}` | Serial ports, LD2412 set-up |
| `src/climate.{h,cpp}` | SHT41, BH1750, SCD41 and I2C probing |
| `src/store.{h,cpp}` | NVS |
| `src/matter_node.{h,cpp}` | Endpoints and publishing |
| `src/console.{h,cpp}` | Commands and JSON replies |
| `src/main.cpp` | Start-up, loop, button |
| `test/test_*.cpp` | PC tests, one per `*_logic.h` or `*_frames.h` |
| `test/run.sh` | Builds and runs every PC test |
| `tools/watch_log.py` | Records `watch` output to CSV for the bench tests |

---

### Task 1: Project that builds and talks

**Files:** Create `platformio.ini`, `src/main.cpp`, `src/console.{h,cpp}`, `test/run.sh`

**Interfaces:**
- Produces: `void Console::begin(); void Console::poll();` and `void Console::reply(const JsonDocument &doc);`

- [x] **Step 1:** Create the branch `breadboard` from `main`.
- [x] **Step 2:** Write `platformio.ini` with one environment `xiao`, using the values in Global Constraints and `bblanchon/ArduinoJson@^7`.
- [x] **Step 3:** Write `test/run.sh`: compile each `test/test_*.cpp` with `g++ -std=c++17 -Wall -Wextra -Werror` into `build/`, run each, and stop at the first failure.
- [x] **Step 4:** Implement the console: read a line of up to 96 characters without blocking, answer `help`, and answer anything else with error `command`.
- [x] **Step 5:** Run `pio run`. Expected: SUCCESS, and flash use below 3145728 bytes.
- [x] **Step 6:** Commit: `project and console`

### Task 2: Radar messages

**Files:** Create `src/radar_frames.h`, `test/test_radar_frames.cpp`

**Interfaces:**
- Produces:
```cpp
struct RadarReading { bool moving, still; uint16_t movingCm, stillCm; uint8_t movingEnergy, stillEnergy;
  bool any() const; uint16_t nearestCm() const; };        // nearestCm: 0 when there is no target
class Ld2412Parser { public: bool feed(uint8_t b, RadarReading &out); };   // true when a frame completes
struct Position { int16_t xMm, yMm, speedCmS; bool present; };
class Ld2450Parser { public: bool feed(uint8_t b, Position (&out)[3]); };
std::vector<uint8_t> ld2412Command(uint8_t cmd, const std::vector<uint8_t> &data = {});
```

- [x] **Step 1: Write the failing tests**
```cpp
// F4F3F2F1 0B00 02 AA 02 0000 00 F000 3C 55 00 F8F7F6F5 : still at 240 cm, energy 60
testStillFrame:      r.still && !r.moving && r.stillCm == 240 && r.stillEnergy == 60 && r.nearestCm() == 240
testBothTargets:     state 3, moving 300, still 90 -> nearestCm() == 90
testStateMasks:      state 1, moving 300, still 90 -> nearestCm() == 300   // the still field is stale
testNoTarget:        state 0 -> !any() && nearestCm() == 0
testSplitDelivery:   the frame fed in two halves -> exactly one true
testNoiseThenFrame:  30 random bytes, F4 F3, then the frame -> exactly one true, stillCm == 240
testBadLength:       length FFFF, then a good frame -> the good frame is read
testBadFooter:       last byte 00 -> no reading
testEngineering:     type 01 with extra data -> the same fields are read
testCommandEnable:   ld2412Command(0xFF,{1,0}) == FD FC FB FA 04 00 FF 00 01 00 04 03 02 01
testCommandEnd:      ld2412Command(0xFE)       == FD FC FB FA 02 00 FE 00 04 03 02 01
testLd2450Signs:     x bytes 0E 03 -> -782; y bytes B1 86 -> +1713; an all-zero target -> !present
```
- [x] **Step 2:** Run `bash test/run.sh`. Expected: fails to compile, `radar_frames.h` missing.
- [x] **Step 3:** Implement. Use a 64-byte buffer. When a frame is invalid, drop one byte and search again for the header.
- [x] **Step 4:** Run `bash test/run.sh`. Expected: PASS.
- [x] **Step 5:** Commit: `read LD2412 and LD2450 messages`

### Task 3: Presence logic

**Files:** Create `src/presence_logic.h`, `test/test_presence_logic.cpp`

**Interfaces:**
- Consumes: `RadarReading`
- Produces:
```cpp
class RoomPresence  { public: bool update(bool any, uint32_t nowMs, uint16_t holdS); };          // returns occupied
class ClosePresence { public: bool update(uint16_t nearestCm, uint32_t nowMs, uint16_t closeCm, uint16_t onS, uint16_t offS); };
struct LearnResult { bool ok; uint16_t closeCm; const char *error; };                            // error: "spread" or "range"
LearnResult learnClose(std::vector<uint16_t> nearestCm);   // zeros are ignored
```

- [x] **Step 1: Write the failing tests**
```cpp
testRoomOnAtOnce:     first target -> true
testRoomHolds:        target at 0, none until 29.9 s -> true; at 30.1 s -> false
testRoomFlicker:      no target for 5 s, target, repeated for 10 min -> never false
testRoomWrap:         target at 0xFFFFF000, none after -> false 30.1 s later, not before 30 s
testCloseNeeds3s:     80 cm for 2.9 s -> false; at 3.1 s -> true
testWalkPast:         80 cm for 2 s, then 250 cm -> never true
testCloseEdge:        on at 95; 110 -> stays on for ever (limit 100 + 25); 130 -> off after 30 s
testCloseReturns:     away for 29 s, back at 80 -> stays on
testCloseNoTarget:    nearest 0 counts as away
testCloseWrap:        as testCloseNeeds3s, starting at 0xFFFFFFF0
testLearn:            25 readings 85..95 -> ok, closeCm == median + 30
testLearnFew:         19 readings -> error "spread"
testLearnSpread:      half at 80, half at 250 -> error "spread"   // 90th minus 10th percentile above 100
testLearnLimits:      25 readings of 295 -> closeCm == 300
```
- [x] **Step 2:** Run `bash test/run.sh`. Expected: fails, header missing.
- [x] **Step 3:** Implement. Compare times only as `uint32_t(now - then) >= limit`.
- [x] **Step 4:** Run `bash test/run.sh`. Expected: PASS.
- [x] **Step 5:** Commit: `room and close presence`

### Task 4: Climate logic

**Files:** Create `src/climate_logic.h`, `test/test_climate_logic.cpp`

**Interfaces:**
- Produces:
```cpp
struct Climate { float tempC, humidity, takenOffC; };
Climate correctHeat(float sensorC, float sensorRh, float chipC, float heatFactor, float offsetC);
struct HeatLearn { bool ok; float factor; const char *error; };                                  // error: "warmup" or "range"
HeatLearn learnHeat(float sensorC, float chipC, float referenceC, float offsetC, uint32_t uptimeS);
bool worthSending(float last, float now, float step);                                            // true when last is NAN
float luxToSend(float lux);                                                                      // never below 1.0
enum class AirLevel : uint8_t { Good = 1, Fair, Moderate, Poor, VeryPoor };                      // matches Matter's values
AirLevel airLevel(uint16_t co2ppm);
```

- [x] **Step 1: Write the failing tests**
```cpp
testNoCorrection:   factor 0, offset 0 -> unchanged
testHeat:           sensor 22.0, chip 42.0, factor 0.10 -> 20.0
testHumidityRises:  22.0 C at 45 % corrected to 20.0 C -> 50.9 % within 0.5
testHumidityCap:    never above 100
testCap:            sensor 22, chip 80, factor 0.5 -> takenOffC == 6.0
testColdChip:       chip below the sensor -> takes nothing off
testOffset:         offset -1.0 is added after the heat correction
testLearn:          sensor 22, chip 42, reference 20, 7200 s -> factor 0.10
testLearnEarly:     7199 s -> "warmup";  chip only 4 C warmer -> "warmup"
testLearnRange:     needed factor below 0 or above 0.5 -> "range"
testLux:            0 -> 1.0;  0.4 -> 1.0;  12 -> 12
testAir:            799 Good, 800 Fair, 1000 Moderate, 1400 Poor, 2000 VeryPoor
```
- [x] **Step 2:** Run `bash test/run.sh`. Expected: fails, header missing.
- [x] **Step 3:** Implement. Saturation pressure: `6.112 * exp(17.62 * t / (243.12 + t))`.
- [x] **Step 4:** Run `bash test/run.sh`. Expected: PASS.
- [x] **Step 5:** Commit: `heat correction and air quality levels`

### Task 5: Settings and the module list

**Files:** Create `src/settings_logic.h`, `src/modules_logic.h`, `src/store.{h,cpp}`, `test/test_settings_logic.cpp`, `test/test_modules_logic.cpp`. Modify `src/console.cpp`

**Interfaces:**
- Produces:
```cpp
struct Settings { /* one field per key in the interface spec, with its default */ };
struct SetResult { bool ok; bool restart; const char *error; std::string message; };
SetResult setSetting(Settings &s, const std::string &key, const std::string &value);
bool getSetting(const Settings &s, const std::string &key, std::string &out);
enum Module : uint8_t { LD2412 = 1, LD2450 = 2, SHT41 = 4, BH1750 = 8, VL53L1X = 16, SCD41 = 32 };
enum class Ep : uint8_t { Room, Temperature, Humidity, Light, Close, Air };
struct ModulePlan { bool ready; bool save; uint8_t list; uint8_t faults; };
ModulePlan planModules(uint8_t saved, uint8_t found);     // saved 0 means never saved
std::vector<Ep> endpointsFor(uint8_t list, bool closeEnabled);
namespace Store { Settings load(); bool save(const Settings &); uint8_t modules(); bool saveModules(uint8_t); }
```

- [x] **Step 1: Write the failing tests**
```cpp
testDefaults:       every default in the interface spec's settings table
testSetGood:        close_cm 120 -> ok, no restart;  close_enabled 1 -> ok, restart
testSetRange:       close_cm 29 and 301 -> "range", value unchanged
testSetValue:       "abc", "12x", "" and "nan" -> "value"
testSetKey:         unknown -> "key"
testName:           "bed room" and 32 characters -> refused;  "room-1" -> ok
testBand:           ignore_from_cm above ignore_to_cm is saved but counts as off
testFirstStart:     planModules(0, LD2412|SHT41) -> ready, save, list 5
testFirstBare:      planModules(0, 0) -> not ready, not saved, faults LD2412|SHT41
testLooseCable:     planModules(LD2412|SHT41|BH1750, LD2412|SHT41) -> list unchanged, faults BH1750
testNewModule:      planModules(LD2412|SHT41, LD2412|SHT41|SCD41) -> list unchanged until rescan
testOrder:          LD2412|SHT41|BH1750|SCD41, close on -> Room, Temperature, Humidity, Light, Close, Air
testOrderSmall:     LD2412|SHT41, close off -> Room, Temperature, Humidity
```
- [x] **Step 2:** Run `bash test/run.sh`. Expected: fails, headers missing.
- [x] **Step 3:** Implement the two headers, then `Store` with `Preferences`, namespace `sensor`.
- [x] **Step 4:** Add `get`, `set`, `defaults` and `restart` to the console, with the replies in the interface spec.
- [x] **Step 5:** Run `bash test/run.sh && pio run`. Expected: PASS and SUCCESS.
- [x] **Step 6:** Commit: `settings and module list`

### Task 6: Radar on the bench

**Files:** Create `src/radar.{h,cpp}`, `tools/watch_log.py`. Modify `src/main.cpp`, `src/console.cpp`

**Interfaces:**
- Consumes: Tasks 2, 3 and 5
- Produces: `namespace Radar { void begin(const Settings &); void poll(); bool latest(RadarReading &); bool silent(); bool outPin(); bool found2412(); bool found2450(); bool configure(const Settings &); }`

- [x] **Step 1:** Implement. LD2412 on `Serial1` (RX 17, TX 16, 115200) and LD2450 on `Serial0` (RX 21, TX 2, 256000). OUT uses `INPUT_PULLDOWN`. `silent()` is true after 10 s without a reading.
- [x] **Step 2:** `configure` sends, between `FF` and `FE`: step `01`, range `02` (first step 1, last step `range_cm / radar_step_cm` rounded up and at most 14, timeout 5 s, OUT high when present), thresholds `03` and `04` with ignored steps at 100, then Bluetooth `A4`, then restart `A3`. It checks each reply for success.
- [x] **Step 3:** Add `status`, `watch` and `learn close` to the console. When the radar is silent, the room uses `outPin()`.
- [x] **Step 4:** Write `watch_log.py <port> <minutes> <label>`: turns `watch on` and saves time, state, distances, energies, room and close to `build/<label>.csv`.
- [x] **Step 5:** Run `pio run`. Expected: SUCCESS.
- [ ] **Step 6 (parts needed):** Photograph the module and note its pin order, pin spacing and size in `docs/architecture/02_hardware.md`. **Check the 5V and GND pins on the module's own markings before connecting.**
- [ ] **Step 7:** Wire the LD2412 with 100 uF and 100 nF across its 5V and GND. Measure the USB current. Expected: below 700 mA.
- [ ] **Step 8:** Flash with `pio run -t upload`. Run `watch on` and walk to 1, 2 and 4 m. Expected: each distance within 0.5 m.
- [ ] **Step 9:** Unplug the module's TX. Expected: within 10 s `status` shows the fault `ld2412`, and the room still follows OUT.
- [ ] **Step 10:** Commit: `LD2412 on the bench`

### Task 7: Temperature, humidity and light

**Files:** Create `src/climate.{h,cpp}`. Modify `src/main.cpp`, `src/console.cpp`

**Interfaces:**
- Consumes: Tasks 4 and 5
- Produces: `namespace Climates { uint8_t probe(); void begin(uint8_t modules); void poll(const Settings &); struct Values { float tempC, humidity, lux, rawC, rawRh, chipC; int co2; }; Values values(); uint8_t faults(); }` where NAN or -1 means never read

- [x] **Step 1:** Implement at 100 kHz without a library. SHT41: command `FD`, read 6 bytes after 10 ms, check both CRCs (polynomial 31, start FF). BH1750: command `20`, one reading at a time so that it recovers after its cable was pulled, lux is the count divided by 1.2. Start a reading in one pass and collect it in a later one.
- [x] **Step 2:** Average the chip temperature over 5 minutes. Add `learn temp`, `rescan`, and the faults `heat` and `hot`.
- [x] **Step 3:** Run `bash test/run.sh && pio run`. Expected: PASS and SUCCESS.
- [ ] **Step 4 (parts needed):** Fit both modules. Cover the BH1750 completely. Expected: `lux` is 0 in `status`, with no error in the log.
- [ ] **Step 5:** Pull out the BH1750 cable. Expected: fault `bh1750` within 30 s, the last value kept, and recovery within 30 s of refitting.
- [ ] **Step 6:** Commit: `temperature, humidity and light`

### Task 8: Matter

**Files:** Create `src/matter_node.{h,cpp}`. Modify `src/main.cpp`, `src/console.cpp`

**Interfaces:**
- Consumes: `endpointsFor`, `luxToSend`, `worthSending`
- Produces: `namespace Node { void begin(const Settings &, const std::vector<Ep> &); void room(bool); void close(bool); void climate(float tempC, float rh); void light(float lux); bool paired(); bool online(); String code(); void unpair(); }`

- [x] **Step 1:** Implement. Call `Matter.selectNetwork()` and `setDeviceName()` first, then each endpoint's `begin()` in list order, then `Matter.begin()`. If the plan is not `ready`, do not start Matter.
- [x] **Step 2:** Add `pair` and `unpair confirm`. Holding D8 for 10 s calls `unpair()`. Task 9a changes what a shorter hold does.
- [x] **Step 3:** Run `pio run`. Expected: SUCCESS, below 3145728 bytes.
- [ ] **Step 4 (parts needed):** Pair with Home Assistant from the phone. Expected: occupancy, temperature, humidity and light appear, and `status` shows `"network":"thread","online":true`.
- [ ] **Step 5:** Set `close_enabled` to 1, restart, and pair again. Expected: a second occupancy sensor. Name it "Mirror".
- [ ] **Step 6:** Restart the unit, then the border router. Expected: it reconnects within 5 minutes each time, without pairing.
- [ ] **Step 7:** Send `unpair confirm`, then `get`. Expected: the pairing is gone and the settings are still there.
- [ ] **Step 8:** Commit: `report over Matter`

### Task 9: CO2 (optional module)

**Files:** Modify `src/climate.cpp`, `src/matter_node.{h,cpp}`

**Interfaces:**
- Produces: `Node::air(int co2ppm, AirLevel level)`

- [x] **Step 1:** Build an empty endpoint with `endpoint::air_quality_sensor::create` and `cluster::carbon_dioxide_concentration_measurement::create`, with the numeric measurement feature in ppm. Both are in the 3.3.12 headers. If it does not link or pair, stop, record it in ADR-013, and leave the module detected but not reported.
- [x] **Step 2:** Read the SCD41 in its low-power mode, one reading every 30 s, checking each CRC (polynomial 31, start FF).
- [x] **Step 3:** Create the endpoint as a class based on `MatterEndPoint`, and add `Ep::Air`.
- [ ] **Step 4 (parts needed):** Run `rescan`, restart and pair. Expected: outdoors or at an open window 400 to 500 ppm, and Home Assistant shows the same value and an air quality level. No errors repeat in the log.
- [ ] **Step 5:** Measure the 3V3 pin while the SCD41 measures and Matter is busy. Expected: never below 3.1 V.
- [ ] **Step 6:** Commit: `CO2 over Matter`

### Task 9a: Web page and API (added 2026-12-28, ADR-015)

**Files:** Create `src/net.{h,cpp}`, `src/wifi_logic.h`, `src/button_logic.h`, `web/index.html`, `tools/embed_page.py`, `test/fake_unit.py`, and their tests

- [x] **Step 1:** Test first: the button's two holds, the limits of the Wi-Fi details, the login check, and when the unit makes its own Wi-Fi.
- [x] **Step 2:** Implement the Wi-Fi mode, the API and the page, sharing the command code with USB.
- [x] **Step 3:** Try the page against `test/fake_unit.py` and a simulated serial port, on a computer and at phone size.
- [x] **Step 4:** Run `pio run`. Expected: SUCCESS, below 3145728 bytes.
- [ ] **Step 5 (parts needed):** Connect with the page over USB. Expected: live values, and a changed setting survives a restart.
- [ ] **Step 6:** Hold the button for 5 s. Expected: the light blinks, and the unit's own Wi-Fi appears. Join it, open the page and enter the home Wi-Fi.
- [ ] **Step 7:** Restart. Expected: the page opens at its `.local` name, and a wrong password gives 401.
- [ ] **Step 8:** Switch the home Wi-Fi off for 2 minutes and on again. Expected: the unit's own Wi-Fi appears, then goes away.
- [ ] **Step 9:** Load the page on a phone while `watch on` runs over USB. Expected: no gap over 0.5 s between readings.
- [ ] **Step 10:** Hold the button for 10 s in each mode. Expected: only the network details are cleared.

### Task 10: Breadboard acceptance

**Files:** Create `docs/breadboard-results.md`

Put the unit on a dressing table, facing the seat with a bed beyond. Record each run with `watch_log.py`. Every check must pass before the PCB plan is written.

- [ ] **Step 1:** Run `learn close` in the seat, then tune the two thresholds. Note the final settings.

| Check | Pass |
|---|---|
| Sit still at the mirror for 30 minutes | Room and close never turn off |
| Lie still in bed for 60 minutes | Room never turns off |
| Sit at the mirror 20 times | Close turns on 20 times, within 5 s |
| Walk past the table 20 times | Close never turns on |
| One person in bed, another at the mirror | Close turns on and stays on |
| Empty room for 60 minutes, fan on | Room never turns on |
| Leave it paired for 48 hours | No loss of Thread longer than 5 minutes |
| Wi-Fi busy with a large download nearby | Reports still arrive within 2 s |

- [ ] **Step 2:** If close fails, try `radar_step_cm` 20 with `range_cm` 280 to see whether finer steps help. If the bed then falls out of range, plan the VL53L1X for that build instead.
- [ ] **Step 3:** If the bed check fails after tuning, stop. Take the results back to ADR-004 before spending anything on a board.
- [ ] **Step 4:** Add a trial mirror rule in Home Assistant (close on, `light.mirror` on; close off, light off). Use it for two days and note any annoyance.
- [ ] **Step 5:** Write the results as pass or fail with the settings used, without dates or times of day. Set the status of ADR-013, and commit: `breadboard results`

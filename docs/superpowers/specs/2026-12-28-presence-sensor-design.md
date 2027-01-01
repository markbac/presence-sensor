# Modular presence sensor: design

Date: 2026-12-28. Status: approved. The numbered requirements made from it are in
`requirements`, in Groma format, and are the ones to keep up to date.

## Intent

One sensor unit, built several times. Every unit uses the same circuit board,
housing and firmware; optional modules are fitted only where they are useful.
The design covers two example builds. One turns room lights on and off, for
example in an office. The other stands on a dressing table and also turns the
mirror light on when someone sits down there.

**Requirements:** one design to build multiple of; optional parts; the same PCB,
with modules added to it; seat detection by distance, where someone close for a
few seconds counts as being at the mirror; all components bought new. Every
module is powered from the ESP32 board, with no separate supply or regulator;
Matter; an LD2450 connector on the PCB; two enclosures, a small one and a larger
one used when the light sensor is fitted. Everything else here is a proposal.

## Goals

- Reports room presence, temperature, humidity and light level over Matter.
- Holds presence while someone is sitting or lying still.
- An optional module can be added later without a new board, case or firmware.
- Can be soldered by hand.

**Non-goals:** battery power, Matter certification, cameras or sound, telling
people apart.

**Failure even if it works:** lights going off on someone sitting still, or
coming on when someone turns over in bed.

## Builds

One PCB and one firmware. Two enclosures.

| Module | Small case | Large case | Connects by |
|---|---|---|---|
| Seeed XIAO ESP32-C6 | yes | yes | sockets on the PCB |
| HLK-LD2412 (room presence) | yes | yes | 3-pin and 4-pin sockets, 2.54 mm, on the PCB |
| SHT41 (temperature, humidity) | yes | yes | plug-in I2C cable |
| BH1750 (light level) | - | yes | plug-in I2C cable |
| HLK-LD2450 (position) | - | optional | 2 x 4 pin, 2 mm socket on the PCB |
| VL53L1X (laser distance) | - | optional | plug-in I2C cable |
| SCD41 (CO2) | - | optional | plug-in I2C cable |

The dressing table build uses the large case. The office build can use either. Without a
light sensor, Home Assistant decides "dark" from the outdoor light sensor or sunset.

Use I2C breakouts with 4-pin JST-SH (Qwiic / STEMMA QT) sockets. The plug and
pin order are standard, so the PCB does not depend on one maker's board.

The "close" sensor for the mirror is a saved setting, turned on for the dressing table build.

## Approaches

1. **Carrier PCB with plug-in modules (chosen).** Matches the request, is
   hand-solderable, and a faulty module can be swapped. Larger than option 2.
2. **Bare chips on a custom PCB.** Smallest, but needs factory assembly and
   radio layout work, and a mistake costs a whole board.
3. **Hand-wired, no PCB.** Fastest for one, slow and inconsistent for several.
   Used only for the breadboard test.

For the mirror, three ways were considered: distance from the room radar
(chosen: no extra parts), a second LD2450 radar that tracks position (only
needed if the unit were across the room), and a separate laser distance sensor
(kept as the fallback; it would plug into a spare I2C socket).

Other radars considered: DFRobot C4001 (no documented distance reading for a
still person; shortest maximum range 2.4 m) and HLK-LD6004 (3D zones, but needs
its own 3.3 V 1 A supply, so ruled out).

## Circuit board

- Two layers, 1.6 mm, through-hole parts plus the JST-SH sockets. Target about
  55 x 42 mm, four M2.5 mounting holes.
- Powered by USB-C on the XIAO from a 5 V 1 A supply. Its 5V pin feeds
  the radars: LD2412 about 90 mA average, LD2450 about 120 mA.
- 100 uF and 100 nF beside each radar connector; 22 uF on the I2C 3.3 V supply.
- Three JST-SH I2C sockets, plus one unpopulated 2.54 mm I2C header.
- No copper, parts or metal around the XIAO's antenna end.
- Test pads for 5V, 3V3, GND and all four radar serial lines.

| XIAO pin | GPIO | Use |
|---|---|---|
| D0 | 0 | LD2412 OUT |
| D1 | 1 | spare, on test pad |
| D2 | 2 | serial TX to LD2450 RX |
| D3 | 21 | serial RX from LD2450 TX |
| D4 | 22 | I2C SDA |
| D5 | 23 | I2C SCL |
| D6 | 16 | serial TX to LD2412 RX |
| D7 | 17 | serial RX from LD2412 TX |
| D8 | 19 | pairing/reset button to GND |
| D9, D10 | 20, 18 | spare, on test pads |

I2C addresses do not clash: BH1750 0x23, SHT41 0x44, SCD41 0x62.
Serial speeds: LD2412 115200, LD2450 256000. Logging uses the C6's own USB.

**Check on real parts before ordering the PCB:** both radars against Hi-Link's
manuals, which give 28 x 11 mm (LD2412) and 44 x 15 mm (LD2450) and the pin order.

## Housing

- Two 3D printed enclosures sharing the PCB mounts, mount joint and lower bay
  design. Both stand on a weighted foot that also clamps the USB cable (ADR-019).
- **Small:** PCB, LD2412 and SHT41. 71 x 74 x 43 mm
  (deeper since ADR-020).
- **Large:** adds the light window and space for every optional module.
  71 x 89 x 43 mm.
- **Upper bay:** PCB and radar, antenna facing the room through a plain,
  flat plastic window 0.8 mm thick, 6.2 mm from the antenna (ADR-016). No metal, metallic
  paint or carbon-filled filament.
- **Lower bay:** SHT41 and optional SCD41, behind vents and separated from the
  upper bay by a wall with a small cable slot. Heat rises away from them. The
  SCD41 sits apart from the SHT41 because it also warms slightly.
- Large only: BH1750 behind a small clear window on the front, and an open 8 mm
  hole for the laser sensor, closed with a plug when unused.
- USB-C leaves at the side of the upper bay. Mode button with a flush cap in the side of the case.
- Dressing table: facing the seat with the room beyond, with the front kept
  clear of bottles and metal objects. Office: table or wall.
- Face away from the fan where possible.

## Firmware

PlatformIO, Arduino framework, in this repo. The installed
Arduino ESP32 3.3.12 libraries have both Matter over Thread and Wi-Fi enabled
for the C6, chosen at start-up. Thread is the default; Wi-Fi is a saved setting.

**One image for all units.** On first start it looks for each module and saves
what it finds. Matter sensors are created in a fixed order: room occupancy,
temperature, humidity, light if fitted, then close occupancy if turned on. A saved module that later stops
responding keeps its Matter sensor and logs a fault. Newly fitted modules are
added only on a `rescan` command, after which the unit may need re-pairing.

**Room occupancy (LD2412):** on immediately, off after 30 s with nobody seen.

**Close occupancy (LD2412 distance), used for the mirror:**
- On after someone is nearer than the set distance for 3 s. Off 30 s after they
  move away.
- Default distance 1.0 m. Set by sitting there and sending `learn` over USB.
- The radar can measure in 0.2, 0.5 or 0.75 m steps. Use 0.5 m, which reaches 7 m. The
  seat must be clearly nearer than the bed and the walkway.
- Someone at the mirror may hide the bed from the radar. Room occupancy stays on
  because the person at the mirror counts.

**Settings** (sensitivity, ignored distances for fans, times, close distance, temperature
offset, Thread/Wi-Fi) are changed over USB, or on the web page in Wi-Fi mode, and
survive restarts. The radar's
own Bluetooth is turned off after set-up.

**Antenna:** at start-up, drive GPIO3 low and GPIO14 low to select the XIAO's
built-in antenna. Left undriven, users report weak, dropping connections.

**Processor speed:** run the processor at 80 MHz if Matter stays reliable at that speed.

**Button:** hold 3 to 10 s to change between Thread and Wi-Fi mode, 10 s to clear the network details (ADR-015).

**CO2 is optional.** An SCD41 can be fitted in the large case. The Arduino Matter
library has no CO2 sensor, so it needs a custom endpoint, built last. No VOC sensor.

**Heat:** both bays are ventilated separately. The firmware corrects the remaining
heat using the chip temperature, recalculates humidity to match, and is calibrated
once per unit against a thermometer.

**Updates** are by USB in version 1.

## Home Assistant

- The unit reports; Home Assistant decides. Lights are not controlled directly.
- Mirror: close occupied -> `light.mirror` on; clear -> off.
- LD2450: detected and logged in version 1; its positions are not used unless the
  breadboard test shows that the LD2412 cannot separate the mirror seat.
- Room lights: occupied and dark -> on; clear -> off.
- In a bedroom, lights never turn on automatically during set quiet hours.
- If a light was turned off by hand, leave it off until the room next clears.
- Units pair onto an existing Thread network. Thread shares the 2.4 GHz band with
  Wi-Fi, so the channels can overlap; use the Wi-Fi setting if Thread proves
  unreliable.

## Ideas taken from FeatureNAB/mmWave-Sensor

https://github.com/FeatureNAB/mmWave-Sensor uses the same ESP32 board. Taken as
ideas: the antenna setting, and the slower processor speed.
Its example temperature offset is -6 C, which supports keeping the SHT41 in a
separate vented bay. Its licence is CC BY-NC-SA 4.0, so none of its files are
copied into this repo.

## Order of work and checks

1. **Breadboard, dressing table build.** Must pass before the PCB is ordered:
   - the seat reads clearly nearer than the bed, including with someone in bed
     while another person sits at the mirror;
   - if the seat and the walkway cannot be told apart, add the laser distance
     sensor (VL53L1X) to that build and repeat;
   - 30 minutes sitting still, and an hour lying still, without a false clear;
   - 20 sits at the mirror detected, 20 walks past ignored;
   - an hour in an empty room with the fan on, without a false trigger;
   - stays connected over Thread for 48 hours.
2. **PCB** drawn from measured parts, rule-checked, and checked against a 1:1
   paper print before ordering.
3. **Housing** test print. Repeat the radar checks inside it, and compare
   temperature with a separate thermometer after 2 hours (target within 0.5 C
   after the saved offset).
4. **Finished units**, then the automations.

Distance, timing, module detection and saved-settings logic is kept separate from
the hardware code and tested on the PC.

## Left to the builder

Exact PCB outline and routing, vent pattern, case fixings, command wording, and
file layout.

## Needed later, not blocking

- Which lights to control and the quiet hours. These belong in Home Assistant, not in this repo.
- KiCad is not installed; it is needed at step 2.

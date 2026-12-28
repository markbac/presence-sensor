---
title: Presence sensor interfaces
subtitle: Matter, serial console and radar messages
author: Mark Bacon
version: "0.1"
status: Draft
document_number: PS-IS-001
description: Every interface of the presence sensor, with formats, limits and examples.
keywords: [Matter, serial, LD2412, LD2450, interface]
---

# Interfaces

The sensor has no web page or network interface of its own. It has four interfaces:

```mermaid title="Interfaces"
flowchart LR
  ha["Home Assistant"] <-->|1. Matter over Thread| fw["Sensor firmware"]
  pc["Laptop"] <-->|2. Serial console, USB| fw
  fw <-->|3. LD2412 messages| r1["LD2412"]
  r2["LD2450"] -->|4. LD2450 messages| fw
```

# Matter

## Endpoints

Endpoints are created in this order and numbered from 1. An endpoint that a unit does not have is skipped, and the later ones move up.

| Order | Endpoint | Created when | Attribute | Unit in Matter |
|---|---|---|---|---|
| 1 | Room occupancy | Always | Occupancy Sensing, Occupancy | On or off |
| 2 | Temperature | Always | Temperature Measurement, MeasuredValue | 0.01 °C |
| 3 | Humidity | Always | Relative Humidity Measurement, MeasuredValue | 0.01 % |
| 4 | Light | BH1750 in the saved list | Illuminance Measurement, MeasuredValue | 10000 x log10(lux) + 1 |
| 5 | Close occupancy | `close_enabled` is 1 | Occupancy Sensing, Occupancy | On or off |
| 6 | Air quality | SCD41 in the saved list | Carbon Dioxide Concentration Measurement, MeasuredValue; Air Quality | ppm; level |

- The occupancy type is reported as PIR, because the library has no radar type.
- The lowest light the library accepts is 1 lux, so darker readings are sent as 1 lux.
- Changing the saved modules or `close_enabled` changes the endpoints. Remove the unit from Home Assistant and pair it again.

## When values are sent

| Value | Read every | Sent when it changes by |
|---|---|---|
| Occupancy | Each radar message | Any change |
| Temperature | 30 s | 0.1 °C |
| Humidity | 30 s | 1 % |
| Light | 5 s | 10 %, and at least 1 lux |
| CO2 | 30 s | 50 ppm, or a new level |

The air quality level comes from CO2 alone: good below 800 ppm, fair below 1000, moderate below 1400, poor below 2000, and very poor above that.

## Pairing

A new unit advertises over Bluetooth until it is paired. The `pair` command shows the code. Every unit uses the test code of the library, so power up and pair one new unit at a time. Holding the reset button for 10 seconds clears the pairing and restarts.

# Serial console

USB serial, 115200 baud. A command is one line of text ending in a newline, up to 96 characters. The reply is one line of JSON. Other lines start with `#` and are log messages.

| Command | Does | Needs a restart |
|---|---|---|
| `help` | Lists the commands | No |
| `status` | Shows readings, modules, faults and network state | No |
| `get` | Shows every setting | No |
| `get <key>` | Shows one setting | No |
| `set <key> <value>` | Checks and saves one setting | See the settings table |
| `defaults` | Restores every setting. Keeps the pairing | Yes |
| `learn close` | Measures the seat for 10 s and sets `close_cm` | No |
| `learn temp <c>` | Sets `heat_factor` from a trusted thermometer reading | No |
| `rescan` | Finds modules again and saves the list | Yes |
| `watch on`, `watch off` | Sends each radar reading, at most 5 a second | No |
| `pair` | Shows the pairing code, or that the unit is paired | No |
| `unpair confirm` | Clears the pairing | Restarts itself |
| `restart` | Restarts the unit | Restarts itself |

## Replies

Success has `"ok":true`. Failure has `"ok":false`, a code and a message, and changes nothing.

```json
{"ok":true,"key":"close_cm","value":120,"restart":false}
{"ok":true,"key":"close_cm","value":120}
{"ok":true,"settings":{"name":"presence","network":"thread","room_hold_s":30}}
{"ok":false,"error":"range","message":"close_cm must be 30 to 300"}
```

The first line answers `set`, the second `get close_cm`, and the third `get`, which lists every setting. `restart` is true when the change needs a restart.

| Error | Meaning |
|---|---|
| `command` | Unknown command, or the line is too long |
| `key` | Unknown setting |
| `value` | Not a number, or not one of the choices |
| `range` | Outside the limits, or a learn gave a result outside them |
| `save` | The setting could not be stored. The old value stays |
| `busy` | A learn is already running |
| `spread` | The learn readings varied too much, or there were fewer than 20 |
| `radar` | The LD2412 is not answering |
| `modules` | `rescan` did not find both the LD2412 and the SHT41. The saved list is kept |
| `warmup` | `learn temp` was sent before the unit had run for 2 hours, or the chip is not warm enough |

## Status

```json
{"ok":true,"fw":"0.1.0","name":"presence","uptime_s":4210,
 "room":true,"close":false,"moving_cm":0,"still_cm":240,
 "temp_c":20.4,"humidity":48.1,"lux":12.0,"co2_ppm":null,
 "temp_raw_c":22.1,"humidity_raw":43.3,"chip_c":44.0,
 "modules":["ld2412","sht41","bh1750"],"faults":[],
 "network":"thread","paired":true,"online":true}
```

It is sent as one line. A value that has never been read is `null`.

A fault is the name of a module that should answer but does not, or one of these:

| Fault | Meaning |
|---|---|
| `radar_setup` | The LD2412 did not accept its settings. The unit tries again every 30 s |
| `heat` | The heat correction takes off more than 3 °C |
| `hot` | The chip is above 85 °C |

## Settings

| Key | Default | Limits | Restart | Meaning |
|---|---|---|---|---|
| `name` | `presence` | 1 to 31 letters, digits, `-` | Yes | Name shown in Home Assistant |
| `network` | `thread` | `thread`, `wifi` | Yes | Matter network. Pair again after a change |
| `room_hold_s` | 30 | 5 to 600 | No | Time until the room is empty |
| `close_enabled` | 0 | 0, 1 | Yes | Adds the close endpoint |
| `close_cm` | 100 | 30 to 300 | No | Distance that counts as close |
| `close_on_s` | 3 | 1 to 30 | No | Time until close turns on |
| `close_off_s` | 30 | 5 to 600 | No | Time until close turns off |
| `radar_step_cm` | 50 | 20, 50, 75 | No | Size of one distance step |
| `range_cm` | 700 | 100 to 1050 | No | Furthest distance used, up to 14 steps |
| `ignore_from_cm` | 0 | 0 to 1050 | No | Start of an ignored band, for a fan |
| `ignore_to_cm` | 0 | 0 to 1050 | No | End of the ignored band. 0 is off |
| `move_threshold` | 40 | 0 to 100 | No | Energy needed for a moving target. Lower is more sensitive |
| `still_threshold` | 30 | 0 to 100 | No | Energy needed for a still target. Lower is more sensitive |
| `radar_bluetooth` | 0 | 0, 1 | No | The LD2412's own Bluetooth |
| `heat_factor` | 0.00 | 0.00 to 0.50 | No | Heat correction. Set by `learn temp` |
| `temp_offset_c` | 0.0 | -10.0 to 10.0 | No | Added after the heat correction |

The two thresholds are starting points, to be tuned on the breadboard.

# LD2412 messages

115200 baud, 8 data bits, no parity, 1 stop bit. Numbers are little-endian. The layouts come from ESPHome's `ld2412` component and are *to check* against the maker's protocol V1.05 and a real module.

## Reading

The module sends about 10 readings a second.

| Byte | Content |
|---|---|
| 0 to 3 | `F4 F3 F2 F1` |
| 4 to 5 | Length of the data that follows |
| 6 | `02` normal, `01` engineering |
| 7 | `AA` |
| 8 | State: 0 none, 1 moving, 2 still, 3 both |
| 9 to 10 | Moving distance, cm |
| 11 | Moving energy, 0 to 100 |
| 12 to 13 | Still distance, cm |
| 14 | Still energy, 0 to 100 |
| then | `55 00` after any extra data |
| last 4 | `F8 F7 F6 F5` |

Example: someone still at 240 cm, energy 60.

```text
F4 F3 F2 F1 0B 00 02 AA 02 00 00 00 F0 00 3C 55 00 F8 F7 F6 F5
```

## Commands

A command is `FD FC FB FA`, a 2-byte length, a 2-byte command, its data, and `04 03 02 01`. The length covers the command and its data. The reply repeats the command with `01` in the second byte, then a 2-byte status where 0 is success.

| Command | Data | Does |
|---|---|---|
| `FF` | `01 00` | Opens configuration |
| `FE` | none | Closes configuration |
| `02` | first step, last step, timeout (2 bytes), OUT level | Range, timeout in seconds |
| `01` | step code and five zeros | Step: `03` 20 cm, `01` 50 cm, `00` 75 cm |
| `03` | 14 thresholds | Moving threshold for each step |
| `04` | 14 thresholds | Still threshold for each step |
| `A4` | `01 00` or `00 00` | Bluetooth on or off |
| `A3` | none | Restarts the module |

- Every change is sent between `FF` and `FE`. The step and Bluetooth changes need `A3` afterwards.
- An ignored band sets both thresholds to 100 for its steps.
- The module's own timeout is set to 5 seconds, and OUT is high when someone is present.

# LD2450 messages

256000 baud, 8 data bits, no parity, 1 stop bit. Version 1 reads these and logs them only.

| Byte | Content |
|---|---|
| 0 to 3 | `AA FF 03 00` |
| 4 to 11 | Target 1 |
| 12 to 19 | Target 2 |
| 20 to 27 | Target 3 |
| 28 to 29 | `55 CC` |

Each target is four 2-byte numbers: x in mm, y in mm, speed in cm/s, and resolution in mm. For x, y and speed, the top bit set means positive, and clear means negative. A target of eight zeros is empty.

# Home Assistant rules

| Rule | When | If | Do |
|---|---|---|---|
| Mirror on | Close turns on | - | `light.mirror` on |
| Mirror off | Close turns off | - | `light.mirror` off |
| Room on | Room turns on | It is dark, and not quiet hours (bedrooms) | Room lights on |
| Room off | Room turns off | - | Room lights off |
| Hand off | A light is turned off by hand while the room is occupied | - | Leave it off until the room next empties |

Dark means below 30 lux from the unit's own sensor. Without one, it means an outdoor light sensor below 1000 lux, or after sunset if that is unavailable. All three are starting points.

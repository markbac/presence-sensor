# Test cases

Each case has a number, what to do and what must happen. The PC cases run by themselves. The others need real parts. Each case belongs to one or more [requirements](../../requirements).

| Group | Cases | State |
|---|---|---|
| PC: logic, on a computer | PC-01 to PC-14 | Pass |
| BN: on the bench | BN-01 to BN-20 | Not run, needs parts |
| AC: in the room | AC-01 to AC-09 | Not run, needs parts |
| BD: circuit board | BD-01 to BD-08 | Not run, needs the board |
| CS: case | CS-01 to CS-10 | Not run, needs a print |

```mermaid title="The order to test in"
flowchart LR
  pc["PC<br/>logic"] --> bn["BN<br/>bench"] --> ac["AC<br/>in the room"]
  ac -->|"All pass"| bd["BD<br/>circuit board"] --> cs["CS<br/>case"]
  ac -->|"Lying still fails"| stop["Stop<br/>choose another radar"]
```

Write down pass or fail, and the settings used. This project is public, so leave out names, dates and times of day.

## PC: logic

Run `bash test/run.sh`. It needs only a C++ compiler, and takes a few seconds. It stops at the first failure.

| Case | What must hold | Test file |
|---|---|---|
| PC-01 | The room turns on at once, holds through short gaps, and turns off after its delay. Close needs 3 seconds, so walking past does not count. The seat distance is learnt only from steady readings | `test_presence_logic.cpp` |
| PC-02 | LD2412 and LD2450 messages are read correctly, also when they are split, noisy or damaged | `test_radar_frames.cpp` |
| PC-03 | The radar set-up sends the right commands, and restarts the radar only when needed | `test_radar_setup.cpp` |
| PC-04 | A radar left silent by a restart is brought back, and is then left alone | `test_radar.cpp` |
| PC-05 | SHT41, BH1750 and SCD41 bytes become the right values, and a bad checksum changes nothing | `test_sensor_math.cpp` |
| PC-06 | The heat correction is right, has a limit, and refuses to learn too early | `test_climate_logic.cpp` |
| PC-07 | The saved module list survives a loose cable, and changes only on request | `test_modules_logic.cpp` |
| PC-08 | Settings have safe defaults, and values out of range are refused | `test_settings_logic.cpp` |
| PC-09 | Typed commands are read correctly, and one that is too long is refused once | `test_line_reader.cpp` |
| PC-10 | A short press does nothing, 3 to 10 seconds changes the mode, and over 10 seconds clears the network | `test_button_logic.cpp` |
| PC-11 | Wi-Fi falls back to the unit's own network, and a password is never repeated | `test_wifi_logic.cpp` |
| PC-12 | Only one radio mode starts, and a mode change waits for the restart | `test_unit.cpp` |
| PC-13 | The pins for the XIAO ESP32-C6 and C5 match the circuit board, and those for the Waveshare board are free on it | `test_pins.cpp` |
| PC-14 | An LD2420 is told from an LD2412, set up, read, and set up again after it loses power | `test_ld2420.cpp` |

## BN: on the bench

Wire the parts as shown for the breadboard. Commands are typed in the settings page or a serial window.

| Case | Do this | It passes when |
|---|---|---|
| BN-01 | Compare the 5V and GND names on the radar with the wiring table, before power | They match |
| BN-02 | Measure the USB current with the radar running | Below 700 mA |
| BN-03 | Send `watch on`, and walk to 1, 2 and 4 m | Each distance is within 0.5 m |
| BN-04 | Unplug the radar's TX wire | `status` shows the fault `ld2412` (or `ld2420`) within 10 s, and the room still follows OUT |
| BN-05 | Hold a flat 0.8 mm print in front of the radar, at 6 mm | The readings do not change |
| BN-06 | Compare temperature and humidity with a thermometer and hygrometer you trust, after `learn` | Within 0.5 °C and 5 % |
| BN-07 | Cover the light sensor completely | `lux` is 0, with no error |
| BN-08 | Pull out the light sensor's cable, then refit it | Fault `bh1750` within 30 s, and gone within 30 s of refitting |
| BN-09 | Pair with Home Assistant over Thread | Occupancy, temperature, humidity and light appear |
| BN-10 | Set `close_enabled` to 1, restart, and pair again | A second occupancy sensor appears |
| BN-11 | Restart the unit, then the border router | It reconnects within 5 minutes each time, without pairing |
| BN-12 | Send `unpair confirm`, then `get` | The pairing is gone, and the settings remain |
| BN-13 | Change a setting on the page over USB, and restart | The new value is still there |
| BN-14 | Hold the button for 5 s | The light blinks, and the unit's own Wi-Fi appears |
| BN-15 | Join your home Wi-Fi from the page, and restart | The page opens at its `.local` name. A wrong password gives 401 |
| BN-16 | Switch the home Wi-Fi off for 2 minutes, then on | The unit's own Wi-Fi appears, then goes away |
| BN-17 | Load the page on a phone while `watch on` runs | No gap between readings is over 0.5 s |
| BN-18 | Hold the button for 10 s in each mode | Only the network details are cleared |
| BN-19 | Fit an LD2420 in place of the LD2412, choose **Find modules**, and repeat BN-03, AC-01 and AC-02 | `status` lists `ld2420`, and the results are at least as good as the LD2412's |
| BN-20 | With a XIAO ESP32-C5, repeat BN-02, BN-03, BN-09 and BN-11, and feel how warm it gets | The same results as with the C6 |

With the optional CO2 sensor, also check that it reads 400 to 500 ppm by an open window, and that the 3V3 pin never falls below 3.1 V.

## AC: in the room

These decide whether the design works. Do not order a circuit board until all of them pass.

| Case | Do this | It passes when |
|---|---|---|
| AC-01 | Sit still at the mirror or desk for 30 minutes | Room never turns off, nor close if it is on |
| AC-02 | Lie still in bed for 60 minutes | Room never turns off |
| AC-03 | Sit down in the close seat 20 times | Close turns on 20 times, within 5 s |
| AC-04 | Walk past the seat 20 times | Close never turns on |
| AC-05 | One person in bed, another in the seat | Close turns on and stays on |
| AC-06 | Leave the room empty for 60 minutes, with a fan on | Room never turns on |
| AC-07 | Leave it paired for 48 hours | Thread is never lost for more than 5 minutes |
| AC-08 | Run a large download over Wi-Fi nearby | Reports still arrive within 2 s |
| AC-09 | Use a trial mirror light rule for two days | The light does what you expect |

If AC-02 fails after tuning, stop and go back to ADR-004.

## BD: circuit board

| Case | Do this | It passes when |
|---|---|---|
| BD-01 | Lay the real modules and button on a print of the board at 100 % size, before ordering | Every pin meets its hole |
| BD-02 | Look at the finished board | No bridges, and the long leg of each 100 uF capacitor is at `+` |
| BD-03 | Measure between +5V, +3V3 and GND with no modules fitted | None are joined |
| BD-04 | Fit only the XIAO, and connect USB | 5 V and 3.3 V on the test pads |
| BD-05 | Fit the radar and sensors, and send `rescan` | `status` lists every module, with no faults |
| BD-06 | Press the button | The light shows through for as long as you hold it |
| BD-07 | Run for 24 hours | No restarts and no faults |
| BD-08 | Repeat BN-02, BN-03 and BN-09 | Same results as on the breadboard |

## CS: case

| Case | Do this | It passes when |
|---|---|---|
| CS-01 | Measure the sockets, the USB plug and the cable before you print | Sockets 8.5 mm high; the plug fits a 9 x 23 mm opening; the cable is 3 to 5 mm thick |
| CS-02 | Print the small cover, and repeat BN-03 through it | The distances stay the same |
| CS-03 | Fit the board and close the cover | No part is pressed or bent |
| CS-04 | Press the button cap 20 times | It clicks and returns each time |
| CS-05 | Press the button without holding the case | The unit does not tip |
| CS-06 | Pull the cable slowly, level and then up and back | The unit slides, and does not tip |
| CS-07 | Shake the unit gently | Nothing rattles, and the washers stay put |
| CS-08 | Run for 3 hours with the cover on | The corrected temperature is within 0.5 °C of a trusted thermometer |
| CS-09 | Large case: shine a light at the window, then cover it | `lux` rises, then falls |
| CS-10 | With an LD2450: compare its distances with the cover on and off | They stay the same |

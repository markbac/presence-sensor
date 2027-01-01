# Circuit board

Revision A, 55 x 42 mm, two layers. **It has not been built. Do not order it before the bench steps of the [breadboard plan](../../docs/superpowers/plans/2026-12-28-presence-sensor-breadboard.md) are done.**

| File | What it is |
|---|---|
| `design.py` | The parts, nets and positions. Change the board here |
| `build.sh` | Makes everything below, and stops if a check finds anything |
| `presence-sensor.kicad_pro` | The project, to open in KiCad 10 |
| `fab/presence-sensor-gerbers.zip` | The file to send to a board factory |
| `fab/jlcpcb-bom.csv`, `fab/jlcpcb-positions.csv` | Small parts for the factory to fit |
| `fab/presence-sensor-bom.csv`, `fab/presence-sensor-positions.csv` | Parts list, and part positions |

Run `KICAD=/path/to/KiCad ./build.sh` in Git Bash. It takes about a minute. Changes made by hand in KiCad are lost at the next build.

## What is printed on it

![Front of the board](images/board-top.png)

![Back of the board](images/board-bottom.png)

- **Front:** pin names for both radars and the XIAO, which way the LD2450 lies, the Neutralino logo, and a box to write the room in.
- **Back:** part numbers and values, pin names, test pads, the sensor pin order, and what holding the button does.

Pin names are taken from the same list as the wiring. The logo sits on the bare patch at the XIAO's antenna.

Every part, with its data sheet and a UK stockist, is in the [parts list](../parts.md).

## Before you order

1. Lay the real LD2412 and LD2450 on a print of the board at 100 % size, and check that every pin meets its hole.
2. Check the 5V and GND markings on both radars against the board.
3. Check that the sockets are 8.5 mm high, the ordinary kind. The case depends on it. A row of seven can be a 3-way and a 4-way side by side.
4. Choose who fits the small parts, as below. Use 1.6 mm thickness and 1 oz copper either way.

## Two ways to build it

The same board serves both.

| | Factory fits the small parts | DIY |
|---|---|---|
| Send to the factory | Gerbers, `jlcpcb-bom.csv`, `jlcpcb-positions.csv` | Gerbers only |
| J3, J4, J5: 1 mm sensor sockets | Factory | Leave empty |
| J6: 2.54 mm sensor connector | Leave empty | You: 4-pin right-angle header |
| C1, C3: 100 uF, one for each radar | Factory | You: two legs each, 2.5 mm apart |
| C2, C4, C5 | Factory | Optional |
| XIAO and radar sockets, button | You | You |
| Sensor cables | JST-SH at both ends, one for each sensor | One JST-SH to female sockets, then JST-SH at both ends |

Leave out C3 and C4 as well if you will not fit an LD2450. The breadboard tests decide whether C2, C4 and C5 are needed: run without them, and look for restarts or odd readings.

### Factory

1. Upload the Gerbers to JLCPCB and turn on assembly for the **bottom side**.
2. Upload the two `jlcpcb` files.
3. In the preview, check that J3 to J5 face the bottom edge, and that the plus leg of C1, C3 and C5 is at the hole marked `+`. Turn a part there if it is wrong. Factories do not all count turns the same way.
4. Check the price before you pay. Parts with legs, and less common parts, can add a fee.

### DIY

1. Solder the header to J6 on the back, with its pins pointing towards the bottom edge.
2. Plug in the cable by the names on the board: `G` black, `3V` red, `D` blue, `C` yellow.
3. Plug its other end into the first sensor, and link each further sensor to the one before. This needs sensor boards with two sockets.

## Fit the rest

1. Fit the capacitors first, if the factory has not. The long leg of C1, C3 and C5 goes to the hole marked `+`.
2. Solder the button on the back.
3. Solder the sockets for the XIAO on the back, and those for the radars on the front. Trim every leg close to the board.
4. Before you fit any module, use a multimeter to check that +5V, +3V3 and GND are not joined.
5. Fit the XIAO alone, connect USB, and measure 5 V and 3.3 V on the test pads. Then fit the radar and the sensors.

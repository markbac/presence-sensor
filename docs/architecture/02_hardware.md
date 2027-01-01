# Hardware

## Product block diagram

```dot title="Product block diagram"
digraph product {
  rankdir=LR; labeljust=l; ranksep=0.9;
  node [shape=box, style="rounded,filled", fillcolor="#eef4fb", fontname="Helvetica", fontsize=11];
  edge [fontname="Helvetica", fontsize=9];
  usb [label="USB-C plug\n5 V 1 A", shape=ellipse, fillcolor="#ffffff"];
  subgraph cluster_unit {
    label="Presence sensor"; style="rounded"; color="#1168bd"; fontname="Helvetica";
    subgraph cluster_upper {
      label="Upper bay: board and radar"; style="rounded,dashed"; color="#7a8ca3"; fontsize=10;
      mcu [label="XIAO ESP32-C6\nprocessor, Thread radio,\nUSB, 3.3 V supply", fillcolor="#85bbf0"];
      r1 [label="HLK-LD2412\nroom presence, distance"];
      r2 [label="HLK-LD2450\nposition (optional)", style="rounded,filled,dashed", fillcolor="#dcefe6"];
      btn [label="Mode button"];
    }
    subgraph cluster_window {
      label="Front window: large case only"; style="rounded,dashed"; color="#7a8ca3"; fontsize=10;
      lux [label="BH1750\nlight level", style="rounded,filled,dashed", fillcolor="#dcefe6"];
      tof [label="VL53L1X\nlaser distance (optional)", style="rounded,filled,dashed", fillcolor="#dcefe6"];
    }
    subgraph cluster_lower {
      label="Lower bay: vented"; style="rounded,dashed"; color="#7a8ca3"; fontsize=10;
      sht [label="SHT41\ntemperature, humidity"];
      co2 [label="SCD41\nCO2 (optional)", style="rounded,filled,dashed", fillcolor="#dcefe6"];
    }
  }
  net [label="Thread or Wi-Fi\nHome Assistant", shape=ellipse, fillcolor="#ffffff"];
  usb -> mcu [label="power, console"];
  mcu -> r1 [dir=both, label="UART 115200"];
  mcu -> r2 [dir=both, label="UART 256000"];
  btn -> mcu;
  mcu -> lux [dir=both, label="I2C"];
  mcu -> tof [dir=both, label="I2C"];
  mcu -> sht [dir=both, label="I2C"];
  mcu -> co2 [dir=both, label="I2C"];
  mcu -> net [dir=both, label="Matter over Thread,\nor web page and API"];
}
```

## PCB block diagram

```dot title="PCB block diagram"
digraph pcb {
  rankdir=LR; nodesep=0.35;
  node [shape=box, style="rounded,filled", fillcolor="#eef4fb", fontname="Helvetica", fontsize=11];
  edge [fontname="Helvetica", fontsize=9];
  subgraph cluster_board {
    label="Carrier board"; style="rounded"; color="#1168bd"; fontname="Helvetica";
    u1 [label="U1 sockets, 2 x 7 pin\nXIAO ESP32-C6", fillcolor="#85bbf0"];
    j1 [label="J1 sockets, 3 and 4 pin, 2.54 mm\nLD2412"];
    j2 [label="J2 socket, 2 x 4 pin, 2 mm\nLD2450"];
    j3 [label="J3, J4, J5 JST-SH 4 pin\nI2C modules"];
    j6 [label="J6 2.54 mm\nI2C for a DIY build"];
    sw [label="SW1\nmode button"];
    c1 [label="C1 100 uF + C2 100 nF"];
    c3 [label="C3 100 uF + C4 100 nF"];
    c5 [label="C5 22 uF"];
    tp [label="Test pads\n5V, 3V3, GND, D1, D9, D10,\nfour radar serial lines"];
  }
  u1 -> c1 [label="5V", color="#c0392b"]; c1 -> j1 [label="5V", color="#c0392b"];
  u1 -> c3 [label="5V", color="#c0392b"]; c3 -> j2 [label="5V", color="#c0392b"];
  u1 -> c5 [label="3V3", color="#d68910"]; c5 -> j3 [label="3V3", color="#d68910"];
  u1 -> j1 [dir=both, label="D6 TX, D7 RX, D0 OUT", color="#1168bd"];
  u1 -> j2 [dir=both, label="D2 TX, D3 RX", color="#1168bd"];
  u1 -> j3 [dir=both, label="D4 SDA, D5 SCL", color="#2e7d5b"];
  j3 -> j6 [dir=none, style=dashed, color="#2e7d5b"];
  sw -> u1 [label="D8 to GND"];
  u1 -> tp [dir=none, style=dotted];
}
```

## Board layout

The board is 55 x 42 mm with two layers. The radars sit on the front, facing the room. The XIAO, the capacitors, the button and the sensor sockets sit on the back. The sockets are on the bottom edge, next to the vented bay.

![Front of the board, with the sockets for both radars](images/board-front.png)

![Back of the board, with the XIAO sockets, button, capacitors and sensor sockets](images/board-back.png)

There is no copper around the XIAO's antenna on either side. The rest of both sides is ground.

![Schematic](images/schematic.svg)

The KiCad project, the factory files and the script that makes them are in [hardware/pcb](https://github.com/markbac/presence-sensor/tree/main/hardware/pcb).

**Do not order the board yet.** It passes KiCad's electrical and layout checks, but it has not been built. First check the radars against the tables below, and finish the bench steps of the breadboard plan.

## Radar modules

Sizes and pins are from Hi-Link's manuals for the LD2412 and the LD2450, as seen from the antenna side.

| | HLK-LD2412 | HLK-LD2450 |
|---|---|---|
| Size | 28 x 11 mm | 44 x 15 mm |
| Pins | Two rows at the ends, 2.54 mm apart | 2 x 4 header on the back, 2 mm apart |
| Left, top to bottom | OUT, GND, +5V | RX, TX, DP, DM, then 5V, 3V3, PA9, GND |
| Right, top to bottom | TX, RX, G, 3V3 | None |
| Row position | 0.9 mm from each end | 4 and 6 mm from the left end |

Both modules also have a 3.3 V pin. The board leaves it open, because they run from 5 V.

## Pins

```dot title="I2C bus, 100 kHz"
digraph i2c {
  rankdir=TB; nodesep=0.3; ranksep=0.35;
  node [shape=box, style="rounded,filled", fillcolor="#eef4fb", fontname="Helvetica", fontsize=11];
  edge [dir=none, color="#2e7d5b"];
  xiao [label="XIAO ESP32-C6\ncontroller", fillcolor="#85bbf0"];
  bus [label="I2C bus: D4 SDA, D5 SCL", shape=box, style=filled, fillcolor="#dcefe6", width=6.2, height=0.3];
  sht41 [label="SHT41\nclimate\n0x44"];
  bh1750 [label="BH1750\nlight\n0x23"];
  vl53 [label="VL53L1X\nlaser\n0x29", style="rounded,filled,dashed"];
  scd41 [label="SCD41\nCO2\n0x62", style="rounded,filled,dashed"];
  xiao -> bus; bus -> sht41; bus -> bh1750; bus -> vl53; bus -> scd41;
}
```

| XIAO pin | GPIO | Net | Connects to |
|---|---|---|---|
| D0 | 0 | RAD1_OUT | LD2412 OUT, pulled down in firmware |
| D1 | 1 | SPARE1 | Test pad |
| D2 | 2 | RAD2_RX | LD2450 RX |
| D3 | 21 | RAD2_TX | LD2450 TX |
| D4 | 22 | SDA | J3 to J6 |
| D5 | 23 | SCL | J3 to J6 |
| D6 | 16 | RAD1_RX | LD2412 RX |
| D7 | 17 | RAD1_TX | LD2412 TX |
| D8 | 19 | BUTTON | SW1 to GND, pulled up in firmware |
| D9, D10 | 20, 18 | SPARE2, SPARE3 | Test pads |
| 5V | - | +5V | J1, J2 |
| 3V3 | - | +3V3 | J3 to J6 |

A Waveshare ESP32-C6-DEV-KIT-N8 can be used on a breadboard, with the LD2412 on GPIO 18 (TX) and 20 (RX). The circuit board takes only the XIAO (ADR-021).

Nets are named from the radar's side: `RAD1_RX` is the line the LD2412 listens on. GPIO 3 and 14 are inside the XIAO and select its antenna. The board definition `seeed_xiao_esp32c6` sets both low, which selects the built-in antenna.

A XIAO ESP32-C5 has the same pin names in the same places, with other GPIO numbers: D0 is 1, D2 25, D3 7, D4 23, D5 24, D6 11, D7 12 and D8 8 (ADR-023).

## Power

```mermaid title="Power tree"
flowchart LR
  psu["USB plug<br/>5 V 1 A"] --> xusb["XIAO USB-C"]
  xusb -->|5V pin| a["LD2412<br/>90 mA average"]
  xusb -->|5V pin| b["LD2450, optional<br/>120 mA average"]
  xusb --> reg["XIAO 3.3 V regulator"]
  reg --> cpu["ESP32-C6"]
  reg -->|3V3 pin| i2c["I2C modules"]
```

The radars use about 210 mA on average with both fitted. The maker asks for a supply that can give each radar 200 mA. The total with the processor is *to check* on the breadboard, with a limit of 700 mA from the 1 A plug. The SCD41 draws short peaks from the 3.3 V pin while it measures, so its peak is also *to check*, with the radio busy.

## Parts

The [parts list](https://github.com/markbac/presence-sensor/blob/main/hardware/parts.md) gives the data sheet, a UK stockist and the price of each.

| Ref | Part | Small | Large |
|---|---|---|---|
| U1 | Seeed XIAO ESP32-C6 and two rows of 7 sockets, 2.54 mm, 8.5 mm high | 1 | 1 |
| J1 | HLK-LD2412 and a 3-pin and a 4-pin socket, 2.54 mm, 8.5 mm high | 1 | 1 |
| J2 | 2 x 4 pin, 2 mm socket; HLK-LD2450 with its header, optional | - | optional |
| J3 to J5 | JST-SH 4-pin sockets, fitted by the factory | 1 or more | 3 |
| J6 | 4-pin right-angle header, 2.54 mm, in a DIY build instead of J3 to J5 | 1 | 1 |
| - | SHT41 or SHT40 breakout with JST-SH socket and cable | 1 | 1 |
| - | SCD41 breakout with JST-SH socket and cable | - | optional |
| - | BH1750 breakout with JST-SH socket and cable | - | 1 |
| C1, C3 | 100 uF, 10 V or more | 1 | 2 |
| C2, C4 | 100 nF, optional | 1 | 2 |
| C5 | 22 uF, optional | 1 | 1 |
| SW1 | Side-pressed push button, APEM PHAP5-30RA2F2T2N2 | 1 | 1 |
| - | USB plug, 5 V 1 A, and a USB-C cable | 1 | 1 |

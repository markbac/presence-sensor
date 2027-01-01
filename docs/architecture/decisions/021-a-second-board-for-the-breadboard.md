---
title: "ADR-021: A Waveshare board for the breadboard only"
status: Accepted
date: 2027-01-01
---

# ADR-021: A Waveshare board for the breadboard only

## Context

The breadboard tests decide whether the design works, and need an ESP32-C6. The XIAO is often sold out at the cheaper UK shops. The Waveshare ESP32-C6-DEV-KIT-N8 is easy to get, and the user has two. It has the same chip, and twice the flash.

## Options considered

| Option | For | Against |
|---|---|---|
| **Waveshare for the breadboard, XIAO for the finished unit** | Testing can start at once; the circuit board and cases stay as they are | Two sets of pins in the firmware |
| XIAO only | One board everywhere | Testing waits for a part |
| Design the circuit board and cases again for the Waveshare | One board, easy to buy | It is 55 x 25.4 mm, against about 21 x 18 mm. Both cases grow, and its extra chips and power light add heat |

## Decision

The firmware builds for both boards. The Waveshare build is for the breadboard, and the circuit board takes only the XIAO.

## Why this option

Everything that the breadboard tests measure comes from the radar and the chip, which are the same. Only the wiring differs.

## Consequences

- The LD2412 is wired to GPIO 18 and 20 on the Waveshare board. Its USB serial chip already drives GPIO 17.
- Each board's pins are in `src/pins.h`, and a PC test checks that they are free.
- The Waveshare board feeds its 5V pin through a diode, so the radar gets a little less than 5 V. Compare with a XIAO before you trust a weak radar result.
- Repeat the current, distance and temperature checks on the XIAO, because those depend on the board.

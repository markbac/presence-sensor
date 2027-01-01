---
title: "ADR-023: The XIAO ESP32-C5 as an alternative"
status: Accepted
date: 2027-01-01
---

# ADR-023: The XIAO ESP32-C5 as an alternative

## Context

The XIAO ESP32-C6 is often sold out in the UK. Its newer relative, the XIAO ESP32-C5, was in stock at The Pi Hut on 1 January 2027. It has the same size and the same pin names, and it also has a Thread radio.

## Options considered

| Option | For | Against |
|---|---|---|
| **Support both, and design for the C6** | Work can go on with whichever is in the shops | A third set of pins; the C5 needs a place for its aerial |
| C6 only | One board; an aerial of its own on the board | Waiting for stock |
| Change to the C5 | In stock; twice the flash; 5 GHz Wi-Fi | About £1 more; a loose aerial on a cable; its heat and its current are not known here |

## Decision

The firmware also builds for the XIAO ESP32-C5. The circuit board and the cases stay designed for the C6.

## Why this option

The pins D0 to D10, 5V, 3V3 and GND are in the same places, so the C5 should work in the same sockets. What has not been settled is the aerial and the heat, and those need a real board.

## Consequences

- Build with `pio run -e xiao_c5`. The build sets a flag that gives the C5 Matter over Thread. Without it, the library would use Wi-Fi.
- The C5's aerial is a separate flexible strip on a cable. Before a C5 goes into a case, choose a place for it that is clear of the radar and the steel washers.
- D2 and D3, used only for the LD2450, are start-up pins on the C5. They choose the SDIO timing and the debug source, which this design does not use.
- Measure the current, the heat and Thread with a C5 before you rely on it.
- Nothing has been tried on a real C5.

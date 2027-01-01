---
title: "ADR-022: The LD2420 as a second radar to compare"
status: Accepted
date: 2027-01-01
---

# ADR-022: The LD2420 as a second radar to compare

## Context

No UK shop was found with the LD2412 (ADR-004). The HLK-LD2420 is sold in the UK for about £3.50. Its maker states 8 m for a moving person and 6 m for small movements. Nothing was found that proves how well it holds someone who lies still, or how steady its distance is.

## Options considered

| Option | For | Against |
|---|---|---|
| **Support both on the breadboard, and compare** | A cheap part from the UK answers the question; testing need not wait for China | More firmware to keep |
| LD2412 only | Nothing to add | One source, one to two weeks away |
| Change the design to the LD2420 now | Every part from the UK | The mirror feature would rest on a distance that nobody has tested |

## Decision

The firmware supports either radar on the same serial port, and finds out by itself which one is fitted. The circuit board and the cases stay as they are, for the LD2412.

## Why this option

Both radars use the same speed and the same form of message, so the same wires serve both. An LD2420 reading always holds 35 bytes of data, which tells it from an LD2412's.

## Consequences

- If the LD2420 passes the same room tests, the circuit board and both cases need a new version. It has other pins, and it runs from 3.3 V.
- It does not say whether a person moves, so each person counts as still. Presence and close presence work the same way.
- Its steps are always 70 cm, against 20, 50 or 75 cm for the LD2412. An ignored band is therefore coarser.
- The two threshold settings scale the maker's own levels, because its levels are not on a scale of 0 to 100.
- Firmware older than 1.5.3 is not supported. It uses another speed and swaps two pins.
- Its messages come from ESPHome's `ld2420` component and were not tried on a real module.

---
title: "ADR-001: Plug-in modules on a carrier board"
status: Accepted
date: 2026-12-28
---

# ADR-001: Plug-in modules on a carrier board

## Context

Several units are needed, with different parts fitted. They are soldered by hand.

## Options considered

| Option | For | Against |
|---|---|---|
| **Carrier board with plug-in modules** | Hand-soldered; modules can be swapped; one board for every unit | Larger; depends on the shape of bought modules |
| Bare chips on one board | Smallest; cheapest in large numbers | Factory assembly; radio layout work; one mistake costs the whole board |
| Hand wiring, no board | No wait for a board | Slow to repeat; joints fail; every unit differs |

## Decision

A two-layer board carries sockets for a Seeed XIAO ESP32-C6, the radars and the I2C sensors.

## Why this option

Only a handful of units will be built, so ease of building and repair matter more than size.

## Consequences

- A faulty or outdated module can be swapped.
- The cases are larger than those of a bare-chip design.
- Module shapes must be measured before the board is ordered.

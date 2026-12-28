---
title: "ADR-010: Fit an LD2450 connector, unused at first"
status: Accepted
date: 2026-12-28
---

# ADR-010: Fit an LD2450 connector, unused at first

## Context

The LD2450 uses more than one receive antenna and reports positions. It runs from the 5V pin.

## Options considered

| Option | For | Against |
|---|---|---|
| **Connector now, features later** | Costs a header; no new board later | Uses two pins and board space |
| Leave it out | Smaller board | Position zones would need a new board |
| Use it in version 1 | Zones from the start | More firmware before the basics are proven |

## Decision

The board has a 2 x 4 pin, 2 mm header for an LD2450 on its own serial port. Version 1 detects and logs it, and does not use its positions.

## Why this option

A header is cheap and a new board is not, and version 1 does not need positions.

## Consequences

- Zones by position can be added in firmware.
- Running both 24 GHz radars together needs a test first.

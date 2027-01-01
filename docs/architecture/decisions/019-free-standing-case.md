---
title: "ADR-019: A free-standing case that holds its cable"
status: Accepted
date: 2026-12-28
---

# ADR-019: A free-standing case that holds its cable

## Context

The first enclosure had a ball joint, with a table foot or a wall plate. The user wants a unit that simply stands, and that its USB cable cannot pull over. The USB socket is halfway up the side, where a tug has the most leverage.

## Options considered

| Option | For | Against |
|---|---|---|
| **Weighted foot with a cable clamp** | A tug acts near the table; few parts | Needs washers; no tilt |
| Ball joint on a foot | Can tilt, or fix to a wall | More parts, and the cable still pulls high up |
| A wide foot without a clamp | Simplest | The cable pulls on the plug and the case |

## Decision

The case is screwed upright to a foot with washers inside. The cable runs down the side and is clamped in the foot.

## Why this option

It moves the pull from about 60 mm above the table to about 8 mm. By calculation, a level pull then slides the unit long before it could tip.

## Consequences

- A right-angle USB-C plug is needed.
- The unit is aimed by turning it. Wall mounting is dropped.
- Pressing the mode button can tip the unit, so it needs a second hand. The button is used rarely. ADR-020 later chose a lighter button.

---
title: "ADR-005: Detect the mirror seat by distance"
status: Accepted
date: 2026-12-28
---

# ADR-005: Detect the mirror seat by distance

## Context

This build stands on a dressing table and faces the seat, with a bed beyond. Anyone at the mirror is much nearer than anyone else.

## Options considered

| Option | For | Against |
|---|---|---|
| **Distance from the LD2412** | No extra part; same hardware in every unit | Coarse, so the seat must be clearly nearer |
| VL53L1X laser sensor | Precise to a few centimetres | Extra part; needs an open hole and a clear line |
| LD2450 zone | True position | Extra radar; two 24 GHz radars side by side |
| A pressure pad on the seat | Certain | Separate device and wiring |

## Decision

A second occupancy sensor, called close, turns on when the nearest person is within a set distance for 3 seconds. It uses the LD2412 in 0.5 m steps.

## Why this option

It costs nothing extra and fits where the unit stands. Steps of 0.5 m reach 7 m: 0.2 m steps reach only 2.8 m, and 0.75 m steps are coarser.

## Consequences

- If the breadboard cannot separate the seat from the walkway, the laser sensor is added to this build.
- Someone at the mirror may hide the bed. The room stays occupied because the person at the mirror counts.

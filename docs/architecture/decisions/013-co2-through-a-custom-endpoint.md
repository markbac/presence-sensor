---
title: "ADR-013: CO2 as an option, no VOC sensor"
status: Proposed
date: 2026-12-28
---

# ADR-013: CO2 as an option, no VOC sensor

## Context

CO2 shows when a bedroom or office needs fresh air. The Arduino Matter library has no air quality class.

## Options considered

| Option | For | Against |
|---|---|---|
| **SCD41, true CO2** | Measures CO2 itself; plugs into the I2C socket | The most expensive module; needs fresh air each week to stay accurate |
| SGP41 or BME688, VOC | Cheaper | A relative index that is hard to act on; estimated CO2 is unreliable |
| Particle sensor, PM2.5 | Useful for smoke and cooking | Large, with a fan |
| None | Simplest | No air quality |

## Decision

The SCD41 is an optional module for the large case. The firmware adds a Matter air quality endpoint for it, built on the ESP-Matter functions under the Arduino library. No VOC sensor is fitted.

## Why this option

CO2 gives a clear action: open a window. The others are vague or bulky for these rooms.

## Consequences

- The endpoint compiles and links with the installed library. It has not run on a board yet, so this decision stays proposed.
- This is the last firmware task, so a problem with it does not hold up presence.
- A VOC module could still use a free I2C socket later.

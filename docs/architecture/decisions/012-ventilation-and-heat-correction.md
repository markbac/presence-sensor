---
title: "ADR-012: Ventilation and heat correction"
status: Accepted
date: 2026-12-28
---

# ADR-012: Ventilation and heat correction

## Context

The radar and processor warm the case. A similar design by FeatureNAB takes 6 °C off its reading. The heat also makes humidity read low.

## Options considered

| Option | For | Against |
|---|---|---|
| **Two air paths and a live correction** | Follows warm-up and load; humidity stays right | Needs calibrating once per unit |
| Fixed offset only | Simple | Wrong while warming up, and wrong when the load changes |
| Ventilation only | Nothing to calibrate | Some heat always reaches the sensor |
| Sensor outside on a cable | Most accurate | A second box and a cable |
| A fan | Strong air flow | Noise in a bedroom; dust; its movement may show on radar |

## Decision

The case has two separate air paths, and the firmware corrects what remains. The correction follows the processor temperature, and humidity is recalculated to match.

## Why this option

Air paths remove most of the heat. A live correction handles the rest, both when cold and when warm.

## Consequences

- Each unit is calibrated once against a thermometer, after it has run for 2 hours.
- If the correction is above 3 °C, the ventilation must be improved first.

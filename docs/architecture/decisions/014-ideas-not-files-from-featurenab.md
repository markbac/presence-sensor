---
title: "ADR-014: Ideas, not files, from FeatureNAB"
status: Accepted
date: 2026-12-28
---

# ADR-014: Ideas, not files, from FeatureNAB

## Context

FeatureNAB/mmWave-Sensor uses the same ESP32 board. Its licence is CC BY-NC-SA 4.0.

## Options considered

| Option | For | Against |
|---|---|---|
| **Ideas only** | Free choice of licence; design fits these modules | Everything is drawn from scratch |
| Adapt its board and case | Faster start | Its licence would apply; no LD2412, light sensor or vented bay |
| Build it unchanged | Fastest | Not Matter; one radar only |

## Decision

Take ideas only: the slower processor speed, the ball-joint mount and room for plug-in cables. Copy no files.

## Why this option

The parts that differ are the ones that matter most here, so little would be saved by copying.

## Consequences

- This project keeps its own licence.

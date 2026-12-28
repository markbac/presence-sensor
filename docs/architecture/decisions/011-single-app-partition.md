---
title: "ADR-011: One 3 MB application partition"
status: Accepted
date: 2026-12-28
---

# ADR-011: One 3 MB application partition

## Context

The XIAO ESP32-C6 has 4 MB of flash. Matter firmware is large.

## Options considered

| Option | For | Against |
|---|---|---|
| **One 3 MB slot** | Room for Matter and the drivers | No updates over the network |
| Two smaller slots | Updates over the network | Each slot is under 2 MB, too small for Matter firmware |
| A board with 8 MB of flash | Room for both | Larger board; a different socket |

## Decision

Use the Arduino `huge_app` layout: one 3 MB application slot. Updates are by USB.

## Why this option

A test sketch with these endpoints over Thread built to 2.73 MB on 2026-12-28. That does not fit in half of 4 MB, and these units are within reach of a laptop.

## Consequences

- There are no over-the-air updates.
- The image must stay below 3 MB (3,145,728 bytes). The complete firmware, with Matter, CO2, Wi-Fi, the web page and the API, builds to 2.58 MB. That leaves 0.56 MB.

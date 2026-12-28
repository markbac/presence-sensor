---
title: "ADR-009: Settings over USB serial"
status: Accepted
date: 2026-12-28
---

# ADR-009: Settings over USB serial

ADR-015 adds a web page over USB, and a page and an API in Wi-Fi mode. The commands below stay, and the page uses them.

## Context

Distances, times and sensitivity need tuning in place.

## Options considered

| Option | For | Against |
|---|---|---|
| **USB serial with JSON replies** | Nothing on the network to protect; easy to script | Needs a laptop beside the unit |
| Web page on the unit | Tune from a phone | Needs Wi-Fi rather than Thread; needs a login; uses memory |
| Custom Matter attributes | Tune from the controller | Home Assistant does not show unknown attributes without extra work |
| Fixed values in the build | Least code | Flash again for every change |

## Decision

Settings are read and changed with text commands over USB serial. Every reply is one line of JSON.

## Why this option

Tuning happens a few times per unit. It does not justify a network interface with its own security.

## Consequences

- Tuning needs a laptop.
- Scripts can read the unit during tests.

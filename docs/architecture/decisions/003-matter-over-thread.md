---
title: "ADR-003: Matter over Thread"
status: Accepted
date: 2026-12-28
---

# ADR-003: Matter over Thread

## Context

The sensor must report to Home Assistant. Matter is a requirement. A Thread border router is assumed to be in place.

## Options considered

| Option | For | Against |
|---|---|---|
| **Matter over Thread** | Works with several controllers; stays off the Wi-Fi | Custom firmware; needs a border router; Thread and Wi-Fi channels can overlap |
| Matter over Wi-Fi | Same firmware; no border router | One more Wi-Fi device; more power and heat |
| ESPHome over Wi-Fi | Radar support exists; updates over the network; least work | Not Matter; tied to Home Assistant |
| Zigbee | Simple, low power | Not Matter; needs an adapter; tuning needs custom support |

## Decision

The firmware is a Matter device on Thread, written with the Arduino Matter library. ADR-015 adds a Wi-Fi mode without Matter.

## Why this option

Matter was a requirement. Thread suits a small sensor, and Wi-Fi mode remains one setting away.

## Consequences

- The radar drivers are written for this project.
- The sensor shows as uncertified.
- Matter carries readings but not tuning, so tuning is done over USB (ADR-009).

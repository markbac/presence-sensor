---
title: "ADR-008: The unit reports, Home Assistant decides"
status: Accepted
date: 2026-12-28
---

# ADR-008: The unit reports, Home Assistant decides

## Context

Whether a light should come on depends on darkness, the time, and what someone did by hand.

## Options considered

| Option | For | Against |
|---|---|---|
| **Rules in Home Assistant** | Easy to change; knows the time and other devices | Lights depend on Home Assistant |
| Direct Matter binding to lights | Works without Home Assistant | Not every light is a Matter device; no rules for sleep or darkness |
| Rules in the sensor | Works alone | Flash the sensor to change a rule |

## Decision

The unit publishes only what it senses, with short on and off delays. All light rules are Home Assistant automations.

## Why this option

Home Assistant can control lights of any make, and the rules will change more often than the firmware.

## Consequences

- Rules change without touching the sensor.
- The lights do not respond if Home Assistant is down.

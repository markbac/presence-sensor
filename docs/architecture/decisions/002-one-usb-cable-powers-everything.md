---
title: "ADR-002: One USB cable powers everything"
status: Accepted
date: 2026-12-28
---

# ADR-002: One USB cable powers everything

## Context

The builder does not want to make a power supply.

## Options considered

| Option | For | Against |
|---|---|---|
| **Power from the XIAO pins** | One cable; no extra parts | Modules that need a strong 3.3 V supply cannot be used |
| A regulator on the board | Allows the HLK-LD6004 and its 3D zones | An extra supply to design and test, which the builder ruled out |
| Battery | No cable | The radar runs all the time and would empty it quickly |

## Decision

USB-C on the XIAO powers the unit. The radars run from its 5V pin and the I2C sensors from its 3.3 V pin. The board has capacitors but no regulator.

## Why this option

It is the only option that meets the builder's rule, and it is enough for the chosen radars.

## Consequences

- The HLK-LD6004 cannot be used. It peaks at 600 mA on 3.3 V.
- Every unit needs a USB plug nearby.

---
title: "ADR-004: HLK-LD2412 as the room radar"
status: Accepted
date: 2026-12-28
---

# ADR-004: HLK-LD2412 as the room radar

## Context

The room sensor must hold presence for someone sitting or lying still, and report how far away they are.

## Options considered

| Option | For | Against |
|---|---|---|
| **HLK-LD2412** | Distance for moving and still people; up to 9 m; 5 V; small | Distance in steps; no direction |
| HLK-LD2410C | Cheaper; widely used | Up to about 5 m |
| HLK-LD2420 | Sold in the UK; about £3.50; 6 m for small movements | Added later. One distance only; not proven with still people; 3.3 V. Compared on the breadboard (ADR-022) |
| HLK-LD2450 | Position of three people | Weak with still people beyond about 2 m |
| DFRobot C4001 | Good at holding a seated person in the maker's test | No documented distance for a still person; shortest maximum range 2.4 m; larger |
| HLK-LD6004 | 3D zones; ignored areas for fans | Needs its own 3.3 V supply (ADR-002); still range not stated |
| TI IWR6843 or IWRL6432 | Most capable | Costly; a radar project in itself |

## Decision

Every unit has an HLK-LD2412.

## Why this option

It is the only one found that runs from the 5V pin and documents both still people and their distance. The mirror feature needs both.

## Consequences

- Holding a still person must be proven on the breadboard before a board is ordered.
- No UK shop was found with the LD2412 in stock. The nearest radar that UK sellers stock is the LD2410C. It has a shorter range and would need changes to the firmware, the board and the case.
- The LD2410C, C4001 and LD6004 would need a different socket.

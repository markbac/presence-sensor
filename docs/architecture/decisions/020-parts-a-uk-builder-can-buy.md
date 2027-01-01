---
title: "ADR-020: Parts a UK builder can buy cheaply"
status: Accepted
date: 2027-01-01
---

# ADR-020: Parts a UK builder can buy cheaply

## Context

The first parts list used 5 mm high sockets and a button that few UK shops sell. The large distributors stock them, but charge about £22 delivery on a small order. The user asked for parts that are easy to get in the UK, with a sensible delivery cost.

## Options considered

| Option | For | Against |
|---|---|---|
| **Ordinary 8.5 mm sockets and a deeper case** | Sold by many UK shops for pennies; modules still unplug | Each case is 7 mm deeper |
| Keep the 5 mm sockets | Slimmer case | Hard to find; high delivery cost |
| Solder the modules to the board | Slimmest; no sockets | A faulty module cannot be changed (ADR-001) |

## Decision

- A part must come from a UK shop that sells single parts or small packs, with delivery of about £4 or less.
- The sockets are the ordinary 2.54 mm type, 8.5 mm high. Each row of seven is a 3-way and a 4-way side by side.
- The button is the APEM PHAP5-30RA2F2T2N2.
- An SHT40 may be used in place of the SHT41.

## Why this option

Only the case had to change. By the makers' drawings, the APEM button has the same pin spacing and length as the C&K part it replaces. The SHT40 answers the same command at the same address.

## Consequences

- Both cases are 43 mm deep, and the foot is 91 x 91 mm. The LD2412 is still 6.2 mm from its window.
- An optional LD2450 is now 10.7 mm from the window instead of 7.2 mm. The effect must be checked on the bench.
- The circuit board does not change.
- The button needs about 1.6 N instead of 2 to 3 N, so a press is less likely to tip the unit.
- **One exception:** no UK shop was found with the LD2412. It is sold with free delivery from China. The radars that UK sellers stock are weaker at the main job (ADR-004).
- The factory build still uses the factory's own small parts.

---
title: "ADR-017: The board is made by a script"
status: Accepted
date: 2026-12-28
---

# ADR-017: The board is made by a script

## Context

The module sizes and pins come from manuals, and no real module has been measured yet. A correction must not mean drawing the board again by hand.

## Options considered

| Option | For | Against |
|---|---|---|
| **A script that writes a KiCad project** | One number to change; the same result every time; checks run by themselves | The script must be understood to change the layout |
| Draw it in KiCad by hand | Familiar | Each correction means moving parts and tracks again |
| An online editor | Nothing to install | The design depends on one company's service |

## Decision

`hardware/pcb/design.py` holds the parts, nets and positions. `build.sh` makes the schematic and the board, runs KiCad's checks, and writes the factory files.

## Why this option

Corrections are likely, and a script makes them quick. The result is an ordinary KiCad project that anyone can open.

## Consequences

- Changes made by hand in KiCad are lost at the next build. Change `design.py` instead.
- The build stops if a check finds anything, warnings included.
- KiCad 10 is needed to build, but not to order.

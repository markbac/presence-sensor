---
title: "ADR-016: A thin cover over the radar"
status: Accepted
date: 2026-12-28
---

# ADR-016: A thin cover over the radar

## Context

The first design had a 2 mm front. Radar waves reflect from both faces of a cover, so its thickness and its distance from the antenna matter. Hi-Link's manuals for both radars give the same rules:

- **Thickness:** half a wavelength in the plastic, within 20 %, or an eighth or less. In ABS these are 3.9 mm and 1 mm.
- **Distance from the antenna:** a multiple of 6.2 mm, within 1.2 mm.

At 2 mm, a cover is near a quarter of a wavelength, where the two reflections add up.

## Options considered

| Option | For | Against |
|---|---|---|
| **0.8 mm window in a thicker front** | Works for every common plastic; little material in the way | The window can bend if pressed |
| 3.9 mm front | Stiff | Must match the plastic and have no gaps inside, which a printer cannot promise |
| Keep 2 mm | Simple | The worst thickness for the radar |

## Decision

The front has a flat window over the radars, 0.8 mm thick and printed solid. Its inside is 6.2 mm from the LD2412's antenna. The rest of the front is thicker.

## Why this option

A thin cover does not depend on the exact plastic, and a printer makes 0.8 mm as four full layers.

## Consequences

- The LD2450's antenna is about 1 mm lower, so its distance is 7.2 mm. This is within the limit.
- No text, pattern or rib goes on the window, and nothing metal goes near it.
- The breadboard checks should be repeated with a printed cover in front of the radar.

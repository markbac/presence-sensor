---
title: "ADR-006: One board, two enclosures"
status: Accepted
date: 2026-12-28
---

# ADR-006: One board, two enclosures

## Context

The light sensor needs a window and more room, but not every unit needs one.

## Options considered

| Option | For | Against |
|---|---|---|
| **One board, two cases** | Small where possible; one board to order | Two cases to maintain |
| One case for all | One design | Every unit is as big as the largest |
| Two boards, two cases | Each as small as possible | Two boards to order, test and stock |

## Decision

All units share one board. A small case holds the LD2412 and SHT41. A large case adds the light window and space for every optional module.

## Why this option

Printing a second case is cheap. Designing, ordering and testing a second board is not.

## Consequences

- Both cases share the board mounts, weighted foot and vented bays.
- Adding a light sensor to a small unit means printing a large case.

---
title: "ADR-018: One board for factory or DIY assembly"
status: Accepted
date: 2026-12-28
---

# ADR-018: One board for factory or DIY assembly

## Context

The three sensor sockets have pins 1 mm apart. They are the only parts on the board that are hard to solder by hand. The builder wants to solder connectors and pins only.

## Options considered

| Option | For | Against |
|---|---|---|
| **One board, both ways** | The builder chooses with each order; no change to the cases | Some places stay empty in every build |
| Factory assembly only | Neat, and the least soldering | A minimum order and a fee, even for one unit |
| Change to 2.54 mm connectors | Easy to solder | Larger plugs, a larger case and special cables for every build |

## Decision

J3 to J5 and the capacitors are listed for the factory. A DIY build leaves J3 to J5 empty and uses J6, which is on the same bus with 2.54 mm pins. The sensors are then linked one to the next.

## Why this option

J6 was already on the board, so both ways cost nothing extra.

## Consequences

- A DIY build needs sensor boards with two sockets.
- C1 and C3 stay in every build that has their radar. C2, C4 and C5 can be left out if the breadboard tests run well without them.
- Part numbers can go out of stock. Check them when you order.

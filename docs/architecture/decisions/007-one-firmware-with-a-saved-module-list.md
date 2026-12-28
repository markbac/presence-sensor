---
title: "ADR-007: One firmware with a saved module list"
status: Accepted
date: 2026-12-28
---

# ADR-007: One firmware with a saved module list

## Context

Units differ in the parts fitted. A Matter controller expects a device to keep the same endpoints.

## Options considered

| Option | For | Against |
|---|---|---|
| **Find once, then remember** | One file for every unit; a loose cable does not change the endpoints | Adding a module needs a command |
| Find at every start | Nothing to remember | A loose cable removes an endpoint and upsets the pairing |
| One build per unit | Simple code | Several builds to keep and to mix up |
| Always create every endpoint | Endpoints never change | Empty sensors in Home Assistant |

## Decision

One firmware finds the fitted modules on first start and saves the list. Endpoints are created from the saved list, in a fixed order. The list changes only on a rescan command.

## Why this option

It keeps the pairing stable, which the others with a single build do not, or do only by showing sensors that are not there.

## Consequences

- A module that fails keeps its endpoint and raises a fault.
- After a rescan the unit may need to be paired again.

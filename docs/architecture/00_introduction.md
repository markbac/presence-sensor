---
title: Presence sensor architecture
subtitle: How the modular mmWave presence sensor is built
author: Mark Bacon
version: "0.1"
status: Draft
document_number: PS-AD-001
description: The product, its circuit board, enclosures and firmware, and the decisions behind them.
keywords: [ESP32-C6, mmWave, LD2412, Matter, Thread, C4]
---

# Introduction

This document describes the design of a presence sensor that can be built several times. Every unit uses the same circuit board and firmware. Optional modules and two enclosures cover the differences. It is for whoever builds, changes or repairs a unit.

The serial, web, radar and Matter interfaces are in the interface specification, `docs/api`. The design as first agreed is in `docs/superpowers/specs/2026-12-28-presence-sensor-design.md`. The numbered requirements are [Groma files](../../requirements).

The C4 chapters that follow are generated from `docs/architecture/workspace.dsl`. Change the model, not those chapters.

## What the sensor does

```mermaid title="From a person to a light"
flowchart LR
  person(["Person"]) --> radar["LD2412 radar<br/>present? how far?"]
  air["Room air"] --> sht["SHT41"]
  light["Daylight"] --> bh["BH1750<br/>(large case)"]
  radar --> fw["Sensor firmware<br/>on and off delays"]
  sht --> fw
  bh --> fw
  fw -->|Matter over Thread| ha["Home Assistant<br/>light rules"]
  ha --> lamps["Room lights"]
  ha --> mirror["Mirror light"]
```

## Goals

- **Never leave a still person in the dark.** Presence holds while someone sits or lies still.
- **Know when someone is at the mirror**, from distance alone.
- **One design for every room.** A new unit is a choice of modules and a case.
- **Build by hand** with a soldering iron and a 3D printer.

## Status

This is a design. Nothing in it has been measured yet. Values marked *to check* must be confirmed on real parts before the board is ordered.

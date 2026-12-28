---
title: "ADR-015: Thread mode or Wi-Fi mode, with a web page"
status: Accepted
date: 2026-12-28
---

# ADR-015: Thread mode or Wi-Fi mode, with a web page

## Context

ADR-009 chose settings by text commands over USB. A web page is easier to use, both over a cable and over Wi-Fi. Scripts should also be able to read a unit over Wi-Fi. The ESP32-C6 has one 2.4 GHz radio, which Thread and Wi-Fi would share.

## Options considered

| Option | For | Against |
|---|---|---|
| **One mode at a time: Thread with Matter, or Wi-Fi with a page and an API** | The radio does one job; nothing to log in to in Thread mode | A unit on Wi-Fi is not a Matter device |
| Wi-Fi mode with Matter as well | Matter and the API together | Matter and the page would both control the Wi-Fi connection; hard to test and recover |
| Thread all the time, with Wi-Fi switched on for ten minutes when asked | Tune a Thread unit from a phone | Two networks share one radio, just when someone checks how well it works |
| Page over USB only | No network risk | No phone, and no API |

For the page in Wi-Fi mode:

| Option | For | Against |
|---|---|---|
| **The unit's own small page and API, with a password** | Works with no other server | A login to protect; uses some flash |
| A page on a home server | Nothing to store on the unit | Needs that server, and still needs an API on the unit |

## Decision

- The `network` setting picks the mode. In `thread` mode the unit is a Matter device, and Wi-Fi stays off. In `wifi` mode it serves a web page and an API, and Matter stays off.
- In Wi-Fi mode the unit joins the home network. If it has no home network, or cannot reach it for a minute, it makes its own Wi-Fi.
- One file, `web/index.html`, is the page for both routes. The unit serves it over Wi-Fi. Opened from a computer in Chrome or Edge, it uses the USB cable.
- USB commands, the page and the API all run the same command code.
- The button changes the mode, so a unit can be moved to Wi-Fi without a computer.

## Why this option

Each mode is simple to explain and to test. Thread stays the best choice for lights, because it reports a change at once. Wi-Fi suits a unit that is being tuned, or a home without Thread.

## Consequences

- In Wi-Fi mode, Home Assistant reads the API every few seconds, so lights react more slowly than over Matter.
- The page uses HTTP, not HTTPS. Anyone who can record the traffic of the same network could read the password. Use a password that is used nowhere else.
- Each unit makes up its own password at first start. It is shown only over USB.
- Changing the mode restarts the unit. The Matter pairing is kept for when it goes back.
- The page, the server and the API add to the image, which must stay below 3 MB (ADR-011).

# Connect with Thread and Matter

A new unit starts in Thread mode, so there is nothing to switch.

## Before you start

- Home Assistant has the **Matter** integration.
- You have a **Thread border router** on the same network. Home Assistant can show it under its Thread integration.
- Your phone has the Home Assistant app, with Bluetooth on.

## Pair it

!!! warning "One new unit at a time"
    Every unit has the same test pairing code. Power up and pair one before you power up the next, or you may pair the wrong one.

1. Plug the unit in near your phone.
2. Get the pairing code: open the [settings page](../settings/index.html) over USB, or send the command `pair`.
3. In the Home Assistant app, add a device and choose Matter.
4. Enter the code, and wait. Joining can take a minute.
5. Name the sensors after the room.

```mermaid title="What happens while it pairs"
sequenceDiagram
  participant P as Phone
  participant U as Unit
  participant B as Border router
  participant H as Home Assistant
  P->>U: Pairing code, over Bluetooth
  P->>U: Details of your Thread network
  U->>B: Joins Thread
  B->>H: The unit is reachable
  H->>U: Which sensors do you have?
  U-->>H: Presence, temperature, humidity
```

## What appears

| In Home Assistant | When |
|---|---|
| Occupancy | Always: someone is in the room |
| Temperature and humidity | Always |
| Light level | With a BH1750 |
| A second occupancy | When **Report someone close** is on. Name it after its use, such as "Mirror" |
| Air quality and CO2 | With an SCD41 |

**If you add a module or turn close presence on or off later**, remove the unit from Home Assistant and pair it again. Home Assistant reads the list of sensors only once.

## Start again

Hold the button for 10 seconds, until its light is steady. This clears the pairing and keeps your other settings. Then remove the old entry in Home Assistant.

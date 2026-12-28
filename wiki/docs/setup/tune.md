# Tune it

Stand the unit where it will live, then tune it there. Open the [settings page](../settings/index.html) over USB, or the unit's own page over Wi-Fi. Both show live readings while you change things.

!!! note
    The first values are a sensible guess. They have not been tried in a real room.

## The room

1. Set **Furthest distance** to just past the far end of the room. This stops the radar looking through thin walls.
2. Sit or lie as still as you can for a few minutes.
3. If the unit loses you, lower **Still threshold** a little and try again.
4. Leave the room. If it does not become empty, raise the thresholds.
5. Set **Room empty after** to how long the lights should wait. The first value is 30 seconds.

```mermaid title="Which setting to change"
flowchart TD
  a{"What goes wrong?"}
  a -->|"Lights go off<br/>on someone still"| b["Lower the still threshold,<br/>or wait longer"]
  a -->|"Lights come on<br/>in an empty room"| c{"Is there a fan<br/>or a curtain?"}
  c -->|"Yes"| d["Ignore that distance"]
  c -->|"No"| e["Raise the moving threshold,<br/>or shorten the range"]
```

## Someone close, for a mirror light

1. Turn on **Report someone close** and restart the unit. On Thread, pair it again.
2. Sit in your usual place, choose **Measure my seat**, and keep still for 10 seconds.
3. Get up and walk past. If close turns on, make **Close turns on after** longer.

Close turns off only when you move 25 cm beyond the distance, so the light does not flicker at the edge.

## A fan or a curtain

Read its distance on the live strip while the room is empty. Then set **Ignore from** and **Ignore to** around it.

**The unit then sees nobody at that distance either.** Moving the unit is better if you can.

## Temperature

The case is always a little warmer than the room.

1. Leave the unit running for 2 hours in its place.
2. Put a thermometer you trust beside it.
3. Enter that temperature, and choose **Correct the heat**.

If the unit reports a `heat` fault, more than 3 °C has to come off. Check that the slots are clear.

All settings and their limits are in the [settings table](../reference/commands.md#settings).

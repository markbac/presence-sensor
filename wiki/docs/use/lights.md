# Light rules

The unit only reports. The rules live in Home Assistant, where you can change them without touching the unit. The names below are examples: put your own in.

## A mirror light

On as soon as someone has sat down, off once they have left.

```yaml
alias: Mirror light
triggers:
  - trigger: state
    entity_id: binary_sensor.mirror
    to: ["on", "off"]
actions:
  - action: "light.turn_{{ trigger.to_state.state }}"
    target:
      entity_id: light.mirror
```

## Room lights, only when it is dark

```yaml
alias: Room light on
triggers:
  - trigger: state
    entity_id: binary_sensor.room_occupancy
    to: "on"
conditions:
  - condition: numeric_state
    entity_id: sensor.room_illuminance
    below: 30
actions:
  - action: light.turn_on
    target:
      entity_id: light.room
```

```yaml
alias: Room light off
triggers:
  - trigger: state
    entity_id: binary_sensor.room_occupancy
    to: "off"
actions:
  - action: light.turn_off
    target:
      entity_id: light.room
```

A small unit has no light sensor. Use sunset instead:

```yaml
conditions:
  - condition: state
    entity_id: sun.sun
    state: below_horizon
```

## In a bedroom

Stop the room light coming on when someone turns over. Add quiet hours to the first rule, with your own times:

```yaml
  - condition: time
    after: "07:00:00"
    before: "22:00:00"
```

!!! tip "Do not put a delay in Home Assistant"
    The unit already waits before it says the room is empty. Set that wait with **Room empty after**, so that there is one place to change it.

The full set of rules, including what happens when you switch a light off by hand, is under [Home Assistant rules](../reference/rules.md).

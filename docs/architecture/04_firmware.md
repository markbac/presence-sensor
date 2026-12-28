# Firmware behaviour

## Data flow

```mermaid title="One pass of the main loop"
flowchart LR
  uart["Radar bytes"] --> parse["Frame parser"] --> reading["Reading:<br/>moving, still, distance"]
  reading --> room["Room presence"]
  reading --> near["Close presence"]
  i2c["I2C sensors"] --> filter["Offset and<br/>change filter"]
  room --> pub["Matter node"]
  near --> pub
  filter --> pub
```

## Start-up

```mermaid title="Start-up and the module list"
sequenceDiagram
  participant App
  participant Mod as Module list
  participant NVS
  participant Mat as Matter node
  App->>NVS: Load settings
  App->>Mod: Probe modules (2 s)
  Mod->>NVS: Read the saved list
  alt No saved list, LD2412 and SHT41 found
    Mod->>NVS: Save what was found
  else No saved list, a required module missing
    Mod-->>App: Stay unpaired, report the fault
  else Saved list exists
    Mod-->>App: Use it, mark missing modules as faults
  end
  App->>Mat: Create endpoints in the fixed order
  Mat-->>App: Paired, or show the pairing code
```

## Room presence

```mermaid title="Room presence"
stateDiagram-v2
  [*] --> Empty
  Empty --> Occupied: any target
  Occupied --> Holding: no target
  Holding --> Occupied: any target
  Holding --> Empty: room_hold_s passes (30 s)
```

## Close presence

```mermaid title="Close presence, used for the mirror"
stateDiagram-v2
  [*] --> Away
  Away --> Arriving: nearest <= close_cm
  Arriving --> Away: nearest > close_cm, or no target
  Arriving --> Close: close_on_s passes (3 s)
  Close --> Leaving: nearest > close_cm + 25, or no target
  Leaving --> Close: nearest <= close_cm + 25
  Leaving --> Away: close_off_s passes (30 s)
```

The nearest target is the smaller of the moving and still distances that the radar marks as valid. The extra 25 cm stops the light flickering at the edge.

## Heat correction

The case is always a little warmer than the room. The extra heat at the SHT41 follows how hot the processor runs, so the correction uses the ESP32-C6's own temperature sensor.

```mermaid title="Heat correction"
flowchart LR
  s["SHT41 temperature"] --> c["room = sensor<br/>- heat_factor x (chip - sensor)<br/>+ temp_offset_c"]
  p["Chip temperature<br/>averaged over 5 min"] --> c
  c --> t["Temperature sent"]
  h["SHT41 humidity"] --> hc["Recalculate for<br/>the room temperature"]
  c --> hc --> o["Humidity sent"]
```

- `heat_factor` starts at 0, which means no correction. `learn temp <reading>` works it out from a trusted thermometer.
- The learn is refused until the unit has run for 2 hours, or if the chip is less than 5 °C warmer than the SHT41. It is also refused if more than 6 °C would have to come off.
- The correction never takes off more than 6 °C. Above 3 °C, `status` shows the fault `heat`: improve the ventilation.
- Cooler air of the same moisture has a higher relative humidity, so humidity is multiplied by the ratio of saturation pressures at the two temperatures and limited to 100 %.
- The processor runs at 80 MHz to make less heat. If the chip passes 85 °C, `status` shows the fault `hot`.

## When something fails

| Failure | What the unit does |
|---|---|
| LD2412 sends nothing for 10 s | Uses the OUT pin for the room, lets close presence time out, reports a fault |
| SHT41 or BH1750 stops answering | Keeps the last value, reports a fault, tries again every 30 s |
| Saved module missing at start-up | Keeps its endpoint, reports a fault |
| Thread lost | Keeps sensing; the Matter library reconnects |
| Setting out of range | Refuses it and keeps the old value |
| Power returns | Starts as empty, then reports the first reading |

A fault shows in `status` over USB. The Arduino Matter library cannot mark a value as unknown, so Home Assistant sees the last value.

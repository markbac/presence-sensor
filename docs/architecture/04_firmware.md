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
  alt No saved list, radar and SHT41 found
    Mod->>NVS: Save what was found
  else No saved list, a required module missing
    Mod-->>App: Stay unpaired, report the fault
  else Saved list exists
    Mod-->>App: Use it, mark missing modules as faults
  end
  App->>Mat: Create endpoints in the fixed order
  Mat-->>App: Paired, or show the pairing code
```

Matter starts once the first temperature has been read, or after 3 seconds. Otherwise Home Assistant would see 0 °C after every power cut. In Wi-Fi mode the web server starts instead of Matter.

## Two modes

```mermaid title="Thread mode and Wi-Fi mode"
stateDiagram-v2
  state "Thread mode" as T
  state "Wi-Fi mode" as W {
    [*] --> Home: home Wi-Fi saved
    [*] --> Own: none saved
    state "On the home network" as Home
    state "Its own Wi-Fi" as Own
    Home --> Own: away for 60 s
    Own --> Home: back for 60 s
  }
  [*] --> T
  T --> W: button 3 to 10 s, or network = wifi
  W --> T: button 3 to 10 s, or network = thread
```

A change of mode restarts the unit. On its own Wi-Fi, a unit with a saved home network looks for it every 2 minutes.

## The button

| Hold | Light on the board | In Thread mode | In Wi-Fi mode |
|---|---|---|---|
| Below 3 s | Off | Nothing | Nothing |
| 3 to 10 s, then let go | Blinks | Changes to Wi-Fi mode | Changes to Thread mode |
| 10 s | Steady | Clears the Matter pairing | Forgets the home Wi-Fi and makes a new page password |

The other settings are kept. The light is off at all other times. A button that is stuck from the start does nothing.

## Web requests

```mermaid title="A request to the API"
sequenceDiagram
  participant B as Browser or script
  participant S as Web server task
  participant L as Main loop
  B->>S: Request with the password
  S->>L: Leaves the command in a queue
  L->>L: Runs it between radar readings
  L-->>S: JSON reply
  S-->>B: 200, or 202 when it takes longer than 1.5 s
```

The main loop never waits for a browser, so a slow phone cannot hold up the sensing.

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
  Away --> Arriving: within<br/>close_cm
  Arriving --> Away: beyond<br/>close_cm
  Arriving --> Close: close_on_s passes (3 s)
  Close --> Leaving: beyond<br/>close_cm + 25
  Leaving --> Close: within<br/>close_cm + 25
  Leaving --> Away: close_off_s passes (30 s)
```

The nearest target is the smaller of the moving and still distances that the radar marks as valid. No target counts as beyond. The extra 25 cm stops the light flickering at the edge.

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
| The radar sends nothing for 10 s | Uses the OUT pin for the room, lets close presence time out, reports a fault |
| SHT41 or BH1750 stops answering | Keeps the last value, reports a fault, tries again every 30 s |
| Saved module missing at start-up | Keeps its endpoint, reports a fault |
| Thread lost | Keeps sensing; the Matter library reconnects |
| The unit restarts while it is setting up the radar | Closes the module's configuration at the start, so that readings return |
| Home Wi-Fi lost | Tries every 15 s, and makes its own Wi-Fi after a minute |
| A radar message with an impossible distance or energy | Drops it. The limits are 1200 cm and 100 |
| Setting out of range | Refuses it and keeps the old value |
| Power returns | Starts as empty, then reports the first reading |

A fault shows in `status` and on the web page. The Arduino Matter library cannot mark a value as unknown, so Home Assistant sees the last value.

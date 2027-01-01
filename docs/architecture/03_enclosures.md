# Enclosures

Two cases share one board, one mount and one vented bay.

| | Small | Large |
|---|---|---|
| Outside size | 71 x 74 x 43 mm | 71 x 89 x 43 mm |
| On its foot | 91 x 91 mm, 100 mm high | 91 x 91 mm, 115 mm high |
| Fits | Board, LD2412, SHT41 | Everything |
| Light window | No | Yes, clear plastic |
| Laser hole | No | 8 mm, plugged when unused |
| Use for | Rooms where Home Assistant can judge darkness | Any room that needs its own light sensor |

![Small and large case on their feet](images/enclosures.png)

![Back of both cases, with the USB cable running down to the clamp in the foot](images/enclosure-cable.png)

![Inside the large case: board and radars at the top, light sensor and laser plug below, vented bay at the bottom](images/enclosure-inside.png)

The print files and assembly notes are in [hardware/enclosure](https://github.com/markbac/presence-sensor/tree/breadboard/hardware/enclosure). **Nothing has been printed yet.** The sizes come from the board design and the makers' drawings, and typical sizes for the sensor breakouts.

```mermaid title="Which case?"
flowchart TD
  a{"Light, laser, LD2450<br/>or CO2 module?"} -->|No| s["Small case"]
  a -->|Yes| l["Large case"]
```

The depth allows for ordinary 8.5 mm sockets on both sides of the board (ADR-020).

## Ventilation

```mermaid title="Two separate air paths"
flowchart BT
  a["Slots in the bottom"] --> l["Lower bay<br/>SHT41, SCD41"] --> b["Slots in both sides<br/>of the lower bay"]
  c["Slots low in the back<br/>of the upper bay"] --> u["Upper bay<br/>radar, XIAO"] --> d["Slots along the top"]
  u -. "wall with an air gap" .- l
```

- **Upper bay:** cool air enters through slots low in the back and leaves through slots along the top. This carries away heat from the radar and XIAO.
- **Lower bay:** slots in the bottom, front and both sides, so room air passes the SHT41.
- The wall between the bays is two 1.2 mm skins with a 2 mm air gap. The cable slot is only as large as the plug.
- Each bay has at least 300 mm2 of open slots. Slots are 2 mm wide.
- Four short posts lift the case 11 mm above the foot, so the bottom slots stay open.
- Slots stay clear of the flat area in front of the radar.
- The SHT41 sits at the inlet side of the bay, at least 15 mm from the SCD41.
- The firmware corrects the heat that remains.

## Rules for both

- The front over the radar is a flat window, 0.8 mm thick and printed solid. It is 6.2 mm from the LD2412, and 10.7 mm from an LD2450. The front around it is 2.4 mm thick. Use no metal, metallic paint or carbon-filled filament.
- The vented bay is at the bottom, because heat rises. A wall with one cable slot separates it from the board.
- The USB-C cable leaves at the side of the upper bay. The opening is 9 x 23 mm, for a right-angle plug with its cable pointing down.
- The mode button has a printed cap, at least 10 mm across, set level with the side of the case. A finger can press it, and a knock does not. It is on the opposite side to the USB cable.
- A spot of the wall beside the button is 0.6 mm thick, so that the light on the XIAO shows through while the button is held.
- The case stands upright on a weighted foot. To aim it, turn it. It does not tilt or fix to a wall.
- The Neutralino logo is engraved 0.5 mm deep on the front, below the radar window.
- Screws are M2.5, into the board mounts.
- The JST-SH plugs have 6 mm of room below the board's sockets, and about 5 mm behind the breakouts. Use thin, flexible cables.
- The radar window reaches 10.8 mm past the right side of the LD2412, for a view of about 60 degrees.

## Standing up to a pull

The cable runs down the side and through a clamp in the foot, about 8 mm above the table. A tug pulls on the foot, not on the USB plug.

These figures are calculated for the lightest build, about 320 g with 28 washers in the foot, on rubber feet on wood. Nothing has been measured.

| Force | Small | Large |
|---|---|---|
| Cable pulled level: slides at | 1.5 to 2.5 N | 1.6 to 2.6 N |
| Cable pulled level: would tip at | 17 N | 17 N |
| Cable pulled up and back at 45 degrees: slides at | 1.4 to 1.9 N | 1.5 to 2.0 N |
| Cable pulled up and back at 45 degrees: would tip at | 2.3 N | 2.4 N |
| Push at the button: tips at | 2.2 N | 1.9 N |

So a pull on the cable slides the unit before it tips. The mode button takes 1.1 to 2.1 N, so a stiff one could still tip the large case. Hold the other side of the case while you press.

## Where to put it

- **Dressing table:** facing the seat, with the room beyond. Keep the front clear of bottles and metal.
- **Office:** on a table, facing the chair.
- Face it away from a fan. If that is not possible, set an ignored distance.

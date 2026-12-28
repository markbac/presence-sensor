# Enclosures

Two cases share one board, one mount and one vented bay.

| | Small | Large |
|---|---|---|
| Outside size | 64 x 74 x 36 mm | 68 x 89 x 36 mm |
| On its table foot | 93 mm high, 84 mm deep | 108 mm high, 84 mm deep |
| Fits | Board, LD2412, SHT41 | Everything |
| Light window | No | Yes, clear plastic |
| Laser hole | No | 8 mm, plugged when unused |
| Use for | Rooms where Home Assistant can judge darkness | Any room that needs its own light sensor |

![Small case, large case and wall plate](images/enclosures.png)

![Inside the large case: board and radars at the top, light sensor and laser plug below, vented bay at the bottom](images/enclosure-inside.png)

The print files and assembly notes are in [hardware/enclosure](https://github.com/markbac/presence-sensor/tree/breadboard/hardware/enclosure). **Nothing has been printed yet.** The sizes come from the board design and the makers' drawings, and typical sizes for the sensor breakouts.

```mermaid title="Which case?"
flowchart TD
  a{"Light, laser, LD2450<br/>or CO2 module?"} -->|No| s["Small case"]
  a -->|Yes| l["Large case"]
```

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
- The table foot lifts the case at least 10 mm, so the bottom slots stay open.
- Slots stay clear of the flat area in front of the radar.
- The SHT41 sits at the inlet side of the bay, at least 15 mm from the SCD41.
- The firmware corrects the heat that remains.

## Rules for both

- The front over the radar is a flat window, 0.8 mm thick and printed solid. It is 6.2 mm from the LD2412. The front around it is 2.4 mm thick. Use no metal, metallic paint or carbon-filled filament.
- The vented bay is at the bottom, because heat rises. A wall with one cable slot separates it from the board.
- The USB-C cable leaves at the side of the upper bay. The opening is 13 x 8 mm, to fit thick plugs.
- The mode button has a printed cap, at least 10 mm across, set level with the side of the case. A finger can press it, and a knock does not. It is on the opposite side to the USB cable.
- A spot of the wall beside the button is 0.6 mm thick, so that the light on the XIAO shows through while the button is held.
- A ball joint on the back fits a table foot or a wall plate.
- Screws are M2.5, into the board mounts.
- The JST-SH plugs have 6 mm of room below the board's sockets, and about 5 mm behind the breakouts. Use thin, flexible cables.
- To the right of the LD2412, the window ends after 2.5 mm in the small case and 6.5 mm in the large case. Beyond about 60 degrees on that side, the radar looks through thicker plastic.

## Where to put it

- **Dressing table:** facing the seat, with the room beyond. Keep the front clear of bottles and metal.
- **Office:** on a table or a wall, facing the chair.
- Face it away from a fan. If that is not possible, set an ignored distance.

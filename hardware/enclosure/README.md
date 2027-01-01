# Enclosures

A small and a large case, each on a weighted foot. **Nothing has been printed yet**, so expect to adjust the fits. They were designed as solid models and checked there for clashes.

![Small and large case on their feet](../../docs/architecture/images/enclosures.png)

![Back of both cases, with the cable clamped in the foot](../../docs/architecture/images/enclosure-cable.png)

![Inside the large case](../../docs/architecture/images/enclosure-inside.png)

The foot is a separate part. The case stands without it, but then it tips easily, the cable is not held, and the bottom slots are blocked. Without the foot, stick rubber feet on the case.

| Folder | What it holds |
|---|---|
| `print/` | An STL for each part, and two 3MF plates with everything except the light window |
| `step/` | The same parts and the whole assembly, to open in CAD software |
| `source/` | The model as text, in Partdown format |

## Which parts to print

| Part | Small | Large |
|---|---|---|
| `small_case_body`, `small_case_cover` | Yes | |
| `large_case_body`, `large_case_cover` | | Yes |
| `weighted_foot`, `weight_lid`, `cable_clamp`, `button_cap` | Yes | Yes |
| `light_window` in clear filament, `laser_hole_plug` | | Yes |
| `ld2450_rest` | | With an LD2450 |

Use plain PETG, with no metallic or carbon-filled filament. Print the covers solid and front face down, because gaps inside the plastic disturb the radar. No supports are needed.

The logo is 0.5 mm deep. For a second colour, change the filament at that height, or paint it.

**Print one small cover first.** Hold it in front of the breadboard radar, and check that the readings stay the same.

## What to buy for each case

| Item | Small | Large |
|---|---|---|
| M12 washers, 24 x 13 x 2.5 mm, about 176 g | 28 | 28 |
| M2.5 x 16 countersunk screws | 5 | 5 |
| M2.5 x 12 pan-head screws | 6 | 6 |
| M2.5 x 6 pan-head screws | - | 2 |
| Stick-on rubber feet, 10 x 3 mm | 4 | 4 |
| USB-C cable with a right-angle plug, 3 to 5 mm thick | 1 | 1 |

Stockists are in the [parts list](../parts.md#to-build-the-case). Any steel that fills the foot will do. A lighter foot tips more easily.

The cable must leave the plug along its wide side, so that it points down when plugged in.

## Put it together

1. Push the button cap into its hole from inside.
2. Slide the sensor breakouts into the vented bay, and lead the cables through the slot.
3. Fix the board from the front with four M2.5 x 12 pan-head screws.
4. In the large case, fix the light sensor with two M2.5 x 6 pan-head screws. Put the rest and a little foam tape under the free end of the LD2450.
5. Hook the cover under the roof, close it, and fit one M2.5 x 16 countersunk screw from the back.
6. Screw the foot to the case from below with four M2.5 x 16 countersunk screws.
7. Put four washers in each of the seven wells of the foot. Glue the lid on, and stick on the rubber feet.
8. Plug in the cable, lay it in the channel of the foot, and fit the clamp with two M2.5 x 12 pan-head screws. Leave a little slack at the plug.

## Check on real parts

- The sockets were taken as 8.5 mm high, with 2.5 mm of plastic on the pins of each module. Measure yours before you print.
- The breakouts were taken as 25.4 x 17.8 mm, with holes 20.3 x 12.7 mm apart.
- The plug was taken as 20.5 x 7.5 x 9.5 mm. Measure yours before you print the body.
- Pull the cable and press the button, and check that the unit stays up.

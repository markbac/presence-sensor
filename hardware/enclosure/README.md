# Enclosures

A small and a large case, a table foot for each, and a wall plate. **Nothing has been printed yet**, so expect to adjust the fits. They were designed as solid models and checked there for clashes.

| Folder | What it holds |
|---|---|
| `print/` | An STL for each part, and two 3MF plates with everything except the light window |
| `step/` | The same parts and the whole assembly, to open in CAD software |
| `source/` | The model as text, in Partdown format |

## Which parts to print

| Part | Small | Large |
|---|---|---|
| `small_case_body`, `small_case_cover`, `small_button_cap` | Yes | |
| `large_case_body`, `large_case_cover`, `large_button_cap` | | Yes |
| `light_window` in clear filament, `laser_hole_plug` | | Yes |
| `ld2450_rest` | | With an LD2450 |
| `ball_socket`, `lock_collar`, `ball_stud` | Yes | Yes |
| `table_foot_small` or `table_foot_large`, or `wall_plate` | One | One |

Use plain PETG, with no metallic or carbon-filled filament. Print the covers solid, because gaps inside the plastic disturb the radar. No supports are needed.

**Print one small cover first.** Hold it in front of the breadboard radar, and check that the readings stay the same.

## Put it together

1. Fix the ball socket to the back with two M2.5 x 5 countersunk screws.
2. Push the button cap into its hole from inside.
3. Slide the sensor breakouts into the vented bay, and lead the cables through the slot.
4. Fix the board from the front with four M2.5 x 12 pan-head screws.
5. In the large case, fix the light sensor with two M2.5 x 6 pan-head screws. Put the rest and a little foam tape under the free end of the LD2450.
6. Hook the cover under the roof, close it, and fit one M2.5 x 16 countersunk screw from the back.
7. Push the ball into the socket, set the angle, and tighten the collar.

## Check on real parts

- The breakouts were taken as 25.4 x 17.8 mm, with holes 20.3 x 12.7 mm apart.
- Try your USB plug in the opening.
- Check how firmly the ball joint holds, and that the unit does not tip.

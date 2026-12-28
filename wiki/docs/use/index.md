# Where to put it

The unit stands on a table or shelf and looks straight ahead. To aim it, turn it.

<div class="pair" markdown>
![Two cases seen from the front, on their feet](../images/enclosures.png)
![The back of both cases, with the USB cable running down to a clamp in the foot](../images/enclosure-cable.png)
</div>

| Do | Why |
|---|---|
| Face the place where people sit or lie | Still people are the hardest to see |
| Keep the front clear of bottles and metal | They hide the room from the radar |
| Keep the slots clear, top and bottom | The heat must get out, and room air must reach the thermometer |
| Keep it out of the sun and away from heaters | The temperature would be wrong |
| Lay the cable in the clamp in the foot | A tug then pulls the foot, not the plug |

| Avoid | Why |
|---|---|
| A fan, or a curtain in a draught, in view | The radar sees them move |
| Facing a thin wall or a door | The radar can see through them |
| Metallic paint or stickers on the front | They block the radar |

## At a dressing table

Stand it on the table, facing the seat with the room beyond. One unit then does both jobs: *close* is the seat, and *room* is everything else.

```dot title="One unit, two distances"
digraph seat {
  rankdir=LR; nodesep=0.3; ranksep=0.9;
  node [shape=box, style="rounded,filled", fillcolor="#eef4fb", fontname="Helvetica", fontsize=12, margin="0.2,0.14"];
  edge [fontname="Helvetica", fontsize=11, dir=none, color="#7a8ca3"];
  unit [label="Sensor\non the table", fillcolor="#85bbf0"];
  seat [label="Seat\nclose: mirror light", fillcolor="#dcefe6"];
  bed [label="Bed and door\nroom: room lights"];
  unit -> seat [label="up to 1 m"];
  seat -> bed [label="up to 7 m"];
}
```

These are the first values. You set both distances yourself when you [tune it](../setup/tune.md).

## Will the cable pull it over?

On paper, a level pull on the cable slides the unit before it tips. The figures are under [Enclosures](../design/enclosures.md#standing-up-to-a-pull). Hold the case with your other hand when you press the button, because a firm press can tip it.

# Choose a build

Every unit uses the same board and the same firmware. You choose the case, the modules and who solders the small parts.

## 1. Which case?

```mermaid title="Small or large"
flowchart TD
  a{"Should the unit measure<br/>light, CO2 or position?"} -->|"No"| s["Small case<br/>71 x 74 x 43 mm"]
  a -->|"Yes, any of them"| l["Large case<br/>71 x 89 x 43 mm"]
```

| | Small | Large |
|---|---|---|
| Room presence and distance | Yes | Yes |
| Someone close by, for a mirror light | Yes | Yes |
| Temperature and humidity | Yes | Yes |
| Light level | No. Home Assistant uses an outdoor sensor or sunset | Yes |
| CO2 | No | Optional |
| Position of up to three people | No | Socket fitted. The firmware only logs it for now |

Both can stand on the same weighted foot. The foot is a separate part, but use it if you can: without it the case tips easily and the cable is not held.

## 2. Who solders the small parts?

=== "The factory"

    The board factory fits the three tiny sensor sockets and the capacitors. You solder the sockets for the modules and the button. Each sensor gets its own cable.

    **Choose this if** you are making several, or do not want to handle capacitors.

=== "You"

    You order a bare board. You solder one ordinary 4-pin header and two capacitors as well as the sockets and button. The sensors are linked one to the next.

    **Choose this if** you are making one, or want the lowest cost.

It is the same board, so you can change your mind with each order. The steps for both are under [Circuit board](board.md#two-ways-to-build-it).

## 3. Thread or Wi-Fi?

You do not have to choose now. The unit holds both, and [the button](../use/button.md) changes between them.

| | Thread | Wi-Fi |
|---|---|---|
| Works with | Any Matter home, such as Home Assistant | Home Assistant, a browser, your own scripts |
| Needs | A Thread border router | Only your Wi-Fi, or nothing |
| Settings page | Over USB | Over USB or Wi-Fi |
| API | No | Yes |
| Speed of a light | Best: changes are sent at once | A little later: Home Assistant asks every few seconds |

**For lights, choose Thread.** Choose Wi-Fi if you have no border router or want the API.

## Two examples

| | Office | Dressing table |
|---|---|---|
| Case | Small or large | Large |
| Modules | LD2412, SHT41 | LD2412, SHT41, BH1750 |
| Close presence | Off | On, for the mirror light |
| Faces | The chair | The seat, with the room beyond |

Next: [the parts to buy](parts.md).

# Try it on a breadboard

Do this before you order a board or print a case. It answers the question that matters most: does the radar see you when you sit or lie still, in your own room?

You need the XIAO, a radar (the LD2412, or the LD2420 to compare), an SHT41 or SHT40, a breadboard, wires and a 100 uF capacitor.

A Waveshare ESP32-C6-DEV-KIT-N8 can stand in for the XIAO here. It has the same chip, but it does not fit the circuit board or the cases, and two of its wires go to other pins.

## Wire it

!!! danger "Check 5V and GND on your radar first"
    Compare the names printed on the module with this table. Swapping them can destroy it. The pin order here comes from the maker's manual, not from a real module.

```dot title="Breadboard wiring"
digraph bb {
  rankdir=LR; nodesep=0.5; ranksep=1.6;
  node [shape=box, style="rounded,filled", fillcolor="#eef4fb", fontname="Helvetica", fontsize=12, margin="0.2,0.12"];
  edge [fontname="Helvetica", fontsize=11, dir=none, penwidth=1.6];
  xiao [label="XIAO ESP32-C6", fillcolor="#85bbf0", height=2.6];
  radar [label="LD2412"];
  cap [label="100 uF\nlong leg to 5V"];
  sht [label="SHT41"];
  xiao -> radar [label="5V and GND", color="#c0392b"];
  radar -> cap [label="across 5V and GND", color="#c0392b"];
  xiao -> radar [label="D6 to RX", color="#1168bd"];
  xiao -> radar [label="D7 to TX", color="#1168bd"];
  xiao -> radar [label="D0 to OUT", color="#1168bd"];
  xiao -> sht [label="3V3 and GND", color="#d68910"];
  xiao -> sht [label="D4 to SDA, D5 to SCL", color="#2e7d5b"];
}
```

The drawing shows the XIAO. The names are the ones printed on each board.

| XIAO | Waveshare | Goes to |
|---|---|---|
| 5V | 5V | LD2412 5V, and the long leg of the capacitor |
| GND | G | LD2412 GND, SHT41 GND, and the short leg of the capacitor |
| D6 | **18** | LD2412 RX |
| D7 | **20** | LD2412 TX |
| D0 | 0 | LD2412 OUT |
| 3V3 | 3V3 | SHT41 power. Leave the LD2412's own 3.3 V pin empty |
| D4 | 22 | SHT41 SDA |
| D5 | 23 | SHT41 SCL |
| D8 | 19 | A push button to GND, if you want one |

On the Waveshare board, leave the pins marked TX and RX empty. Its own USB chip uses them.

Put the capacitor close to the radar.

### With an LD2420 instead

The LD2420 is easy to buy in the UK, so you can start with it, or [compare the two](../design/decisions/022-ld2420-for-comparison.md). Use one at a time. The unit finds out which one is fitted.

!!! danger "3.3 V only"
    The LD2420 takes 3.3 V. The 5V pin can destroy it.

| LD2420 pin | XIAO | Waveshare |
|---|---|---|
| 1, 3V3 | 3V3 | 3V3 |
| 2, GND | GND | G |
| 3, OT1 (sends) | D7 | 20 |
| 4, RX | D6 | 18 |
| 5, OT2 (someone is there) | D0 | 0 |

Put the capacitor across 3V3 and GND instead. This order is for module firmware 1.5.3 or newer. Older modules swap pins 3 and 5 and use another speed, and they do not work here.

After you swap radars, choose **Find modules** on the settings page. Then restart the unit, and pair it again if it uses Matter. The circuit board and the cases take only the LD2412.

### With the Logger HAT

The XIAO Logger HAT has an SHT40 and a BH1750 on one small board, so it can stand in for both sensors here. Push it into the breadboard by itself and connect five of its pins. The names are those of the XIAO pins that it would sit on.

| Logger HAT pin | Goes to |
|---|---|
| 3V3 | 3V3 |
| **D10** | **3V3 as well**. This pin powers both sensors |
| GND | GND |
| D4 | SDA: D4 on a XIAO, 22 on the Waveshare |
| D5 | SCL: D5 on a XIAO, 23 on the Waveshare |

Leave its other pins empty. Do not stack it on a XIAO: the clock on it shares D0 with the radar, and nothing would power the sensors. Use it or a separate SHT41, not both, because they have the same address.

### With a XIAO ESP32-C5

The wiring is the same as for the other XIAO. Connect the aerial that comes with it, and use its own build, `pio run -e xiao_c5 -t upload`. See [what is not yet known about it](../design/decisions/023-xiao-esp32-c5.md).

## See it work

1. [Load the firmware](../setup/index.md). The Waveshare board needs its own command.
2. Open the [settings page](../settings/index.html) in Chrome or Edge, choose **Connect**, and pick the unit.
3. Walk to 1, 2 and 4 m from the radar. The distance shown should be within 0.5 m each time.
4. Measure the current from the USB plug. It should stay below 700 mA.
5. Cover the radar with a flat piece of the plastic you will print with, 0.8 mm thick. The readings should not change.

The [test cases](../reference/test-cases.md#bn-on-the-bench) list every bench check.

## Decide whether to go on

Stand the unit where it will live, then try these. **All of them must pass before you order a board.**

| Try | It passes when |
|---|---|
| Sit still at the mirror or desk for 30 minutes | Room never turns off |
| Lie still in bed for 60 minutes | Room never turns off |
| Sit down in the close seat 20 times | Close turns on 20 times, within 5 seconds |
| Walk past the seat 20 times | Close never turns on |
| One person in bed, another in the seat | Close turns on and stays on |
| Leave the room empty for 60 minutes with a fan on | Room never turns on |
| Leave it paired for 48 hours | Thread is never lost for more than 5 minutes |

If a check fails, [tune the unit](../setup/tune.md) and try again. If lying still fails after tuning, stop and [choose another radar](../design/decisions/004-ld2412-as-the-room-radar.md) before you spend anything on a board.

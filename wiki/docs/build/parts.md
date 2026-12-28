# Parts to buy

This list is for one unit. It is written for new parts, bought as ready-made modules. No chips have to be soldered.

## For every unit

| Part | Number | Notes |
|---|---|---|
| Seeed XIAO ESP32-C6 | 1 | The processor and both radios. Its own aerial is used |
| HLK-LD2412 radar | 1 | Get the bare module. Solder pins to it if it comes without |
| SHT41 breakout with JST-SH sockets | 1 | Temperature and humidity. JST-SH is also sold as Qwiic or STEMMA QT |
| Carrier board | 1 | See [Circuit board](board.md) |
| 2.54 mm sockets, 5 mm high | 2 x 7 pins, 1 x 3, 1 x 4 | For the XIAO and the radar. The height matters: the case depends on it |
| Push button, C&K PTS645VL31-2 LFS | 1 | Pressed from the side |
| Capacitor, 100 uF, 10 V or more | 1 | Two legs, 2.5 mm apart. The factory can fit it |
| USB plug, 5 V 1 A | 1 | One unit for each plug |
| USB-C cable with a right-angle plug | 1 | 3 to 5 mm thick, and pointing down when plugged in |

## For the sensor cables

| If the factory fits the sockets | If you fit J6 yourself |
|---|---|
| One cable for each sensor, JST-SH at both ends | One 4-pin right-angle header, 2.54 mm |
| | One cable from JST-SH to four female sockets |
| | One cable for each further sensor, JST-SH at both ends |

With J6 the sensors are linked in a line, so every sensor board except the last needs two sockets.

## Only in the large case

| Part | Adds | Notes |
|---|---|---|
| BH1750 breakout, JST-SH | Light level | The usual reason to choose the large case |
| SCD41 breakout, JST-SH | CO2 | Optional |
| HLK-LD2450 radar | Position | Optional. Add a 2 x 4 pin, 2 mm socket and a second 100 uF capacitor. The firmware only logs it |
| VL53L1X breakout, JST-SH | Laser distance | Optional spare. The hole is ready, but the firmware does not use it yet |

!!! tip "Leave the optional parts until later"
    A module can be added at any time without a new board or case. After you add one, choose **Find modules** on the settings page. A unit on Thread must then be paired again.

Screws, washers and rubber feet are listed under [Case](case.md#what-to-buy-for-each-case).

## Check before you pay

- Both radars have look-alikes with other pins. The names must be exactly **LD2412** and **LD2450**.
- The XIAO must be the **C6**. The C3 and S3 have no Thread radio.
- Part numbers can go out of stock. The full list with factory numbers is in [`jlcpcb-bom.csv`](https://github.com/markbac/presence-sensor/blob/breadboard/hardware/pcb/fab/jlcpcb-bom.csv).

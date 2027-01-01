# Parts to buy

This list is for one unit, soldered by you, with parts that are easy to buy in the UK. All are ready-made modules, so no chips have to be soldered. [Where to buy them](#where-to-buy-in-the-uk) is below.

## For every unit

| Part | Number | Notes |
|---|---|---|
| Seeed XIAO ESP32-C6 | 1 | The processor and both radios. Its own aerial is used |
| HLK-LD2412 radar | 1 | Get the bare module. Solder pins to it if it comes without |
| SHT41 or SHT40 breakout with two JST-SH sockets | 1 | Temperature and humidity. JST-SH is also sold as Qwiic or STEMMA QT |
| Carrier board | 1 | See [Circuit board](board.md) |
| 2.54 mm sockets, 8.5 mm high | 3 of 3-way, 3 of 4-way | The ordinary kind. Each side of the XIAO takes a 3-way and a 4-way, and so does the radar |
| Push button, APEM PHAP5-30RA2F2T2N2 | 1 | Pressed from the side. Button length 3.15 mm, 160 g |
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

## Where to buy in the UK

Prices include VAT. They and the stock were checked on 1 January 2027, and will change.

| Shop | Delivery | Buy there |
|---|---|---|
| [Switch Electronics](https://www.switchelectronics.co.uk) | £3.99, free over £30 | [3-way](https://www.switchelectronics.co.uk/products/3-way-single-row-pcb-socket-2-54mm) and [4-way](https://www.switchelectronics.co.uk/products/4-way-single-row-pcb-socket-2-54mm) sockets, 22p each; [button](https://www.switchelectronics.co.uk/products/phap5-30ra2f2t2n2-apem-3-15mm-button-6mm-x-6mm-right-angle-through-hole-tactile-switch-160g), 25p; [100 uF capacitor](https://www.switchelectronics.co.uk/products/100uf-25v-low-impedance-electrolytic-capacitor-105-c), 13p; [right-angle header](https://www.switchelectronics.co.uk/products/10-way-right-angle-male-header-2-54mm) to snap to 4 pins, 23p; [breadboard](https://www.switchelectronics.co.uk/products/400-point-solderless-pcb-breadboard), £1.52; [jumper wires](https://www.switchelectronics.co.uk/products/40pcs-dupont-male-to-female-10cm-jumper-wire-connectors), £1.53 |
| [SB Components](https://shop.sb-components.co.uk) | £3.85 | [SHT40](https://shop.sb-components.co.uk/products/adafruit-sensirion-sht40-temperature-humidity-sensor-stemma-qt-qwiic), £7.14; [BH1750](https://shop.sb-components.co.uk/products/adafruit-bh1750-light-sensor-stemma-qt-qwiic), £5.90; [JST-SH to female sockets](https://shop.sb-components.co.uk/products/stemma-qt-qwiic-jst-sh-4-pin-cable-premium-female-sockets-150mm), £1.14; [JST-SH cable, 100 mm](https://shop.sb-components.co.uk/products/stemma-qt-qwiic-jst-sh-4-pin-cable-100mm-long), £1.14; [JST-SH to pins](https://shop.sb-components.co.uk/products/stemma-qt-qwiic-jst-sh-4-pin-to-premium-male-headers-cable-150mm) for the breadboard, £1.14 |
| eBay, sellers in the UK | Usually free | XIAO ESP32-C6, about £14; M2.5 screws, M12 washers, rubber feet and a right-angle USB-C cable, about £2 to £4 a pack |
| eBay, from China | Free, one to two weeks | HLK-LD2412, about £7 |

- **The LD2412 is the one part no UK shop was found to stock.** Order it first. The nearest radar sold from the UK is the LD2410C, but this design does not support it.
- [The Pi Hut](https://thepihut.com/products/seeed-xiao-esp32c6) sells the XIAO for £5.70 when it has stock, with £3.99 delivery.
- DigiKey and Mouser charge about £22 delivery on a small order, so they are not used here.

## Check before you pay

- Both radars have look-alikes with other pins. The names must be exactly **LD2412** and **LD2450**.
- The XIAO must be the **C6**. The C3 and S3 have no Thread radio.
- If the board factory fits the small parts, it uses its own stock. Those numbers are in [`jlcpcb-bom.csv`](https://github.com/markbac/presence-sensor/blob/breadboard/hardware/pcb/fab/jlcpcb-bom.csv).

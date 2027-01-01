# Parts to buy

Everything for one unit that you solder yourself, with the data sheet and a UK shop for each part. All the sensors are ready-made modules, so no chips have to be soldered.

- Prices include VAT. Prices, stock and links were checked on 1 January 2027, and will change.

## Electronics for every unit

| Ref | Part | Number | Data sheet | Stockist | Price |
|---|---|---|---|---|---|
| U1 | Seeed XIAO ESP32-C6, part 113991254 | 1 | [Board](https://wiki.seeedstudio.com/xiao_esp32c6_getting_started/), [circuit](https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32C6/XIAO-ESP32-C6_v1.0_SCH_PDF_24028.pdf), [chip](https://documentation.espressif.com/esp32-c6_datasheet_en.pdf) | [eBay, UK seller](https://www.ebay.co.uk/itm/147721370916). [The Pi Hut](https://thepihut.com/products/seeed-xiao-esp32c6) when in stock | £13.85, or £5.70 |
| J1 | HLK-LD2412 radar | 1 | [Manual](https://d.hlktech.net/download/HLK-LD2412/1/HLK-LD2412%20Human%20presence%20sensor%20module%20user%20manual%20V1.01%20%281%29.pdf), [messages](https://assets.super.so/79c0d2a8-d37a-438f-8fbe-c44778f3b0dd/files/6b5abbe3-d359-4ef3-a125-61b32b1620b1/HLK-LD2412_Serial_Communication_Protocol_V1.05_240808.pdf) | [eBay, from China](https://www.ebay.co.uk/itm/900098262119) | £7.19 |
| - | SHT40 breakout with two JST-SH sockets, Adafruit type. An SHT41 works as well | 1 | [Sensor](https://sensirion.com/resource/datasheet/sht4x), [breakout](https://learn.adafruit.com/adafruit-sht40-temperature-humidity-sensor) | [SB Components](https://shop.sb-components.co.uk/products/adafruit-sensirion-sht40-temperature-humidity-sensor-stemma-qt-qwiic) | £7.14 |
| U1, J1 | 3-way socket, 2.54 mm, 8.5 mm high | 3 | [Sheet](https://cdn.shopify.com/s/files/1/0695/1347/8453/files/329015.pdf) | [Switch Electronics](https://www.switchelectronics.co.uk/products/3-way-single-row-pcb-socket-2-54mm) | £0.22 |
| U1, J1 | 4-way socket, 2.54 mm, 8.5 mm high | 3 | [Sheet](https://cdn.shopify.com/s/files/1/0695/1347/8453/files/329016.pdf) | [Switch Electronics](https://www.switchelectronics.co.uk/products/4-way-single-row-pcb-socket-2-54mm) | £0.22 |
| SW1 | Push button, APEM PHAP5-30RA2F2T2N2 | 1 | [Sheet](https://cdn.shopify.com/s/files/1/0695/1347/8453/files/PHAP530.pdf) | [Switch Electronics](https://www.switchelectronics.co.uk/products/phap5-30ra2f2t2n2-apem-3-15mm-button-6mm-x-6mm-right-angle-through-hole-tactile-switch-160g) | £0.25 |
| C1 | 100 uF, 25 V, 6.3 x 11 mm, legs 2.5 mm apart | 1 | [Sheet](https://cdn.shopify.com/s/files/1/0695/1347/8453/files/EXR.pdf) | [Switch Electronics](https://www.switchelectronics.co.uk/products/100uf-25v-low-impedance-electrolytic-capacitor-105-c) | £0.13 |
| J6 | Right-angle pins, 2.54 mm, 10-way. Snap off 4 | 1 | [Sheet](https://cdn.shopify.com/s/files/1/0695/1347/8453/files/329012.pdf) | [Switch Electronics](https://www.switchelectronics.co.uk/products/10-way-right-angle-male-header-2-54mm) | £0.23 |
| - | Cable, JST-SH to four female sockets, 150 mm | 1 | - | [SB Components](https://shop.sb-components.co.uk/products/stemma-qt-qwiic-jst-sh-4-pin-cable-premium-female-sockets-150mm) | £1.14 |
| - | Circuit board | 1 | [Files and steps](pcb/README.md) | A board factory, from the Gerber files | Ask for a quote |
| - | USB-C cable, right-angle plug, round, 3 to 5 mm thick | 1 | - | eBay, UK sellers. Measure it first | £2 to £4 |
| - | USB plug, 5 V 1 A | 1 | - | Any. One unit for each plug | - |

Each side of the XIAO takes a 3-way and a 4-way socket side by side, and so does the radar. The cable must leave the plug along its wide side, so that it points down.

With J6 the sensors are linked in a line, so every sensor board except the last needs two JST-SH sockets. JST-SH is also sold as Qwiic or STEMMA QT.

## More electronics, only for the large case

| Ref | Part | Adds | Data sheet | Stockist | Price |
|---|---|---|---|---|---|
| - | BH1750 breakout, Adafruit type | Light level | [Sensor](https://www.mouser.com/datasheet/2/348/bh1750fvi-e-186247.pdf), [breakout](https://learn.adafruit.com/adafruit-bh1750-ambient-light-sensor) | [SB Components](https://shop.sb-components.co.uk/products/adafruit-bh1750-light-sensor-stemma-qt-qwiic), or [Pimoroni](https://shop.pimoroni.com/products/adafruit-bh1750-light-sensor-stemma-qt-qwiic) | £5.90, or £3.75 |
| - | Cable, JST-SH at both ends, 100 mm. One for each sensor after the first | - | - | [SB Components](https://shop.sb-components.co.uk/products/stemma-qt-qwiic-jst-sh-4-pin-cable-100mm-long) | £1.14 |
| - | SCD41 breakout, Adafruit type. Optional | CO2 | [Sensor](https://sensirion.com/products/catalog/SCD41) | [SB Components](https://shop.sb-components.co.uk/products/adafruit-scd-41-true-co2-temperature-and-humidity-sensor-stemma-qt-qwiic-1) | £49.95 |
| J2 | HLK-LD2450 radar. Optional, and the firmware only logs it | Position | [Manual](https://cdn.shopify.com/s/files/1/0792/0959/5187/files/HLK-LD2450-Instruction-Manual.pdf) | [eBay, UK seller](https://www.ebay.co.uk/itm/287786943346) | from £10.99 |
| J2 | 2 x 4 socket, 2 mm pitch, about 4.3 mm high. Only with the LD2450 | - | - | [eBay, from China](https://www.ebay.co.uk/itm/226928649930) | £3.60 for 5 |
| C3 | Second 100 uF capacitor, as C1. Only with the LD2450 | - | As C1 | As C1 | £0.13 |
| - | VL53L1X breakout, Adafruit type. Spare: the firmware does not use it yet | Laser distance | [Sensor](https://www.st.com/resource/en/datasheet/vl53l1x.pdf) | [SB Components](https://shop.sb-components.co.uk/products/adafruit-vl53l1x-time-of-flight-distance-sensor-30-to-4000mm-stemma-qt-qwiic) | £17.94 |

**Leave the optional parts until later.** You can add a module at any time without a new board or case. Then choose **Find modules** on the settings page. A unit on Thread must be paired again.

## Optional capacitors

Fit these only if the breadboard tests show restarts or odd readings.

| Ref | Part | Stockist | Price |
|---|---|---|---|
| C2, C4 | 100 nF, 50 V, legs 2.54 mm apart | [Switch Electronics](https://www.switchelectronics.co.uk/products/0-1uf-50v-x7r-0805-2-54mm-radial-ceramic-capacitor-10) | £0.11 |
| C5 | 22 uF, 25 V | [Switch Electronics](https://www.switchelectronics.co.uk/products/22uf-25v-radial-aluminium-electrolytic-capacitor-20) | £0.07 |

## To build the case

One set for each unit, small or large. Each also needs about 130 g of plain PETG and some glue.

| Part | Number | Stockist | Price |
|---|---|---|---|
| M12 washers, 24 x 13 x 2.5 mm, steel | 28 | [eBay, UK seller](https://www.ebay.co.uk/itm/175379604065), or [Screwfix](https://www.screwfix.com/p/easyfix-steel-flat-washers-m12-x-2-5mm-100-pack/984ft) | up to £11.45, by pack size |
| M2.5 x 16 mm countersunk screws | 5 | [eBay, UK seller](https://www.ebay.co.uk/itm/360528498041) | from £1.05 |
| M2.5 x 12 mm pan-head screws | 6 | [eBay, UK seller](https://www.ebay.co.uk/itm/123382571075) | £3.19 for 50, with delivery |
| M2.5 x 6 mm pan-head screws. Large case only | 2 | [Switch Electronics](https://www.switchelectronics.co.uk/products/m2-5-x-6mm-pozidrive-pan-head-machine-screw-pack-of-100) | £3.78 for 100 |
| Stick-on rubber feet, 10 x 3 mm | 4 | [eBay, UK seller](https://www.ebay.co.uk/itm/195228852847) | £3.90 |

## For the breadboard test

| Part | Number | Stockist | Price |
|---|---|---|---|
| Waveshare ESP32-C6-DEV-KIT-N8, if you do not have a XIAO yet ([board](https://docs.waveshare.com/ESP32-C6-DEV-KIT-N8), [circuit](https://files.waveshare.com/wiki/ESP32-C6-DEV-KIT-N8/ESP32-C6-DEV-KIT-N8-Schematic.pdf)). It does not fit the circuit board | 1 | Amazon UK, in a pack of 2 | See the shop |
| HLK-LD2420 radar, to compare with the LD2412 or to start without it ([manual](https://www.elemon.com.ar/images/productos/hojas-de-datos/radar-modulos/hlk-ld2420.pdf)). It does not fit the circuit board | 1 | [The Pi Hut](https://thepihut.com/products/ld2420-24ghz-human-presence-sensor), £3.99 delivery | £3.50 |
| Breadboard, 400 points | 1 | [Switch Electronics](https://www.switchelectronics.co.uk/products/400-point-solderless-pcb-breadboard) | £1.52 |
| Jumper wires, male to female, pack of 40 | 1 | [Switch Electronics](https://www.switchelectronics.co.uk/products/40pcs-dupont-male-to-female-10cm-jumper-wire-connectors) | £1.53 |
| Cable, JST-SH to four pins, 150 mm | 1 | [SB Components](https://shop.sb-components.co.uk/products/stemma-qt-qwiic-jst-sh-4-pin-to-premium-male-headers-cable-150mm) | £1.14 |

### All from The Pi Hut

Everything in this table was in stock on 1 January 2027, so one delivery is enough for the whole breadboard test. With an ESP32-C6 board that you already have, it comes to £20.00, and £23.99 with delivery.

| Part | Number | Price |
|---|---|---|
| [HLK-LD2420 radar](https://thepihut.com/products/ld2420-24ghz-human-presence-sensor) | 1 | £3.50 |
| [Breadboard, 400 points](https://thepihut.com/products/raspberry-pi-breadboard-half-size) | 1 | £3.00 |
| [Jumper wires, male to female, 150 mm, pack of 20](https://thepihut.com/products/premium-female-male-extension-jumper-wires-20-x-6) | 1 | £1.70 |
| [47 uF, 25 V capacitors, pack of 10](https://thepihut.com/products/47uf-25v-electrolytic-capacitors-pack-of-10). Use two side by side in place of 100 uF | 1 | £1.70 |
| [XIAO Logger HAT](https://thepihut.com/products/xiao-logger-hat), an SHT40 and a BH1750 on one small board. [Wiring](../wiki/docs/build/breadboard.md#with-the-logger-hat) | 1 | £8.40 |
| [Jumper wires, male to male, 150 mm, pack of 20](https://thepihut.com/products/premium-male-male-jumper-wires-20-x-6-150mm), for the Logger HAT | 1 | £1.70 |
| [XIAO ESP32-C5 with pins soldered on](https://thepihut.com/products/seeed-studio-xiao-esp32-c5), only if you have no ESP32-C6 board (ADR-023) | 1 | £7.40 |

- Add the [cable from JST-SH to four pins](https://thepihut.com/products/stemma-qt-qwiic-jst-sh-4-pin-to-premium-male-headers-cable), £1.00, for a sensor. They also sell it with [four sockets](https://thepihut.com/products/stemma-qt-qwiic-jst-sh-4-pin-cable-with-premium-female-sockets-150mm-long) and with [JST-SH at both ends](https://thepihut.com/products/stemma-qt-qwiic-jst-sh-4-pin-cable-100mm-long), £1.00 each.
- Out of stock that day: the [SHT40](https://thepihut.com/products/adafruit-sensirion-sht40-temperature-humidity-sensor-stemma-qt-qwiic) at £5.60, the [SHT41](https://thepihut.com/products/adafruit-sensirion-sht41-temperature-humidity-sensor-stemma-qt-qwiic) at £5.90, the [BH1750](https://thepihut.com/products/adafruit-bh1750-light-sensor-stemma-qt-qwiic) at £4.20, and the [XIAO ESP32-C6](https://thepihut.com/products/seeed-xiao-esp32c6) from £5.70.
- Without an SHT40 or SHT41 you can watch the radar with `watch on`, but the unit cannot be paired.
- The Logger HAT is for the breadboard only. In a finished unit it would sit above the warm processor, outside the vented bay.
- Check whether the Logger HAT comes with its pins soldered on. The shop does not say.

## Other light sensors

The firmware reads only the **BH1750**, at address 0x23. The Adafruit type is the one that the large case is designed for.

| Sensor | Where | Price | Works now | Fits the case |
|---|---|---|---|---|
| Adafruit BH1750 | [Pimoroni](https://shop.pimoroni.com/products/adafruit-bh1750-light-sensor-stemma-qt-qwiic) | £3.75 | Yes | Yes |
| M5Stack DLight Unit, a boxed BH1750 | [The Pi Hut](https://thepihut.com/products/m5stack-dlight-unit-ambient-light-sensor-bh1750fvi-tr) | £5.50 | Should, on a breadboard. It needs a [Qwiic to Grove cable](https://thepihut.com/products/qwiic-cable-grove-adapter-100mm), £1.90, and is described for 5 V | No |
| GY-302, a bare BH1750 board | [Amazon UK](https://www.amazon.co.uk/SHILLEHTEK-Pre-Soldered-Intensity-Raspberry-Microcontrollers/dp/B0CN55S7Z9), with pins fitted | About £8.99, seen in search results only | Should, on a breadboard, from 3V3 | No |
| Adafruit LTR-303 or LTR-329 | [The Pi Hut](https://thepihut.com/products/adafruit-ltr-303-light-sensor-stemma-qt-qwiic) | £4.40 | **No.** It has the VL53L1X's address, 0x29, and would be taken for one | Same board size |
| Adafruit VEML7700 | [The Pi Hut](https://thepihut.com/products/adafruit-veml7700-lux-sensor-i2c-light-sensor-ada4162) | £4.70 | **No.** It needs new firmware | No, the board is smaller |

## What delivery costs

| Shop | Delivery in the UK |
|---|---|
| Switch Electronics | £3.99, free over £30 |
| SB Components | £3.85 |
| The Pi Hut | £3.99 |
| Pimoroni | About £3.90 |
| eBay | Usually free |
| DigiKey, Mouser | About £22 on a small order, so not used here |

## If the factory fits the small parts

The factory takes these from its own stock, so you do not buy them. You still buy the modules, sockets and button above, and one cable with JST-SH at both ends for each sensor.

| Ref | Part | Stock number |
|---|---|---|
| J3 to J5 | JST SM04B-SRSS-TB socket | [C160404](https://www.lcsc.com/product-detail/C160404.html) |
| C1, C3 | Rubycon 25YXF100MEFC6.3X11, 100 uF | C108856 |
| C2, C4 | Vishay K104K15X7RF53L2, 100 nF | C1620173 |
| C5 | Rubycon 50YXF22MEFC5X11, 22 uF | C88755 |

## Check before you pay

- **No UK shop was found with the LD2412.** It comes from China in one to two weeks, so order it first. The LD2420 is sold in the UK and works on the breadboard, but it does not fit the circuit board or the cases.
- Both radars have look-alikes with other pins. The names must be exactly **LD2412** and **LD2450**.
- The XIAO must be the **C6**, or the C5 with its own build and a loose aerial (ADR-023). The C3 and S3 have no Thread radio.
- Get the LD2412 as a bare module. Solder pins to it if it comes without.
- The eBay listings have several sizes. Choose the size named here.

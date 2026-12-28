# Presence sensor

A modular mmWave presence sensor with temperature and humidity, and optional light and CO2 sensing. It reports over Matter on Thread. In Wi-Fi mode it has a web page and an API instead. One circuit board and one firmware serve every unit, with a small and a large enclosure.

![Small and large case on their feet](docs/architecture/images/enclosures.png)

| Front of the board | Back of the board |
|---|---|
| ![Front of the board, with the radar sockets and logo](docs/architecture/images/board-front.png) | ![Back of the board, with the XIAO sockets, button and sensor sockets](docs/architecture/images/board-back.png) |

These are computer drawings. No board or case has been made yet.

Status: design, with the firmware on the `breadboard` branch. It compiles and its logic is tested on a PC, but nothing has run on a board yet.

| Document | Covers |
|---|---|
| [Architecture](docs/architecture/00_introduction.md) | C4 model, product and board block diagrams, enclosures, ventilation, firmware behaviour |
| [Interfaces](docs/api/00_interfaces.md) | Matter endpoints, serial console, web page and API, settings, radar messages, Home Assistant rules |
| [Decisions](docs/architecture/decisions/) | Nineteen decision records, with the options considered |
| [Circuit board](hardware/pcb/README.md) | KiCad project, factory files, and how to fit the parts |
| [Enclosures](hardware/enclosure/README.md) | Print files for both cases, and how to put them together |
| [Agreed design](docs/superpowers/specs/2026-12-28-presence-sensor-design.md) | Requirements and acceptance checks |
| [Breadboard plan](docs/superpowers/plans/2026-12-28-presence-sensor-breadboard.md) | The first stage of the build |

## Change the settings

- **With a USB cable:** open [the settings page](https://markbac.github.io/presence-sensor/) in Chrome or Edge on a computer, and choose Connect. The settings go straight from the browser to the unit.
- **Over Wi-Fi:** hold the button for 3 to 10 seconds and let go. Then open the unit's page, as described under [Web page and API](docs/api/00_interfaces.md#web-page-and-api).

To try the page without a unit, run `python test/fake_unit.py`.

The settings page is the `web` folder, published from the `gh-pages` branch. After a change to it, run `git subtree push --prefix web origin gh-pages`.

Build the documents with [techwright](https://github.com/markbac/techwright): `py-doc build` from this folder.

## Contributing

This repository is public. Do not add recordings from a real home, real device names, Wi-Fi details or Matter pairing codes. Keep personal notes in `local/`, which Git ignores.

## Licence

- Firmware, tools and documents: [MIT](LICENSE).
- Hardware design, meaning the circuit board and enclosures with their drawings: [CERN-OHL-P-2.0](LICENSE-HARDWARE).

# Presence sensor

A modular mmWave presence sensor with temperature and humidity, and optional light and CO2 sensing. It reports over Matter on Thread. In Wi-Fi mode it has a web page and an API instead. One circuit board and one firmware serve every unit, with a small and a large enclosure.

**[Read the wiki](https://markbac.github.io/presence-sensor/)**: how to build, set up and use one, with the reference and the design.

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
| [Decisions](docs/architecture/decisions/) | Twenty-three decision records, with the options considered |
| [Requirements](https://markbac.github.io/presence-sensor/reference/requirements/) | What the sensor must do, and the test for each. Kept as [Groma](https://github.com/markbac/groma) files in `requirements` |
| [Test cases](docs/testing/test_cases.md) | What to test, how, and what must happen |
| [Parts to buy](hardware/parts.md) | Every part, with its data sheet, a UK stockist and the price |
| [Circuit board](hardware/pcb/README.md) | KiCad project, factory files, and how to fit the parts |
| [Enclosures](hardware/enclosure/README.md) | Print files for both cases, and how to put them together |
| [Agreed design](docs/superpowers/specs/2026-12-28-presence-sensor-design.md) | The design as first agreed, and its acceptance checks |
| [Breadboard plan](docs/superpowers/plans/2026-12-28-presence-sensor-breadboard.md) | The first stage of the build |

## Change the settings

- **With a USB cable:** open [the settings page](https://markbac.github.io/presence-sensor/settings/) in Chrome or Edge on a computer, and choose Connect. The settings go straight from the browser to the unit.
- **Over Wi-Fi:** hold the button for 3 to 10 seconds and let go. Then open the unit's page, as described under [Web page and API](docs/api/00_interfaces.md#web-page-and-api).

To try the page without a unit, run `python test/fake_unit.py`.

## The wiki

The `wiki` folder holds the guide pages. The design and reference pages are read from `docs` and `hardware` when the wiki is built, so change them there. The settings page in `web` is published with it, under `/settings/`.

1. Install Graphviz, Mermaid CLI (`npm install -g @mermaid-js/mermaid-cli`) and the Python parts: `pip install -r wiki/requirements.txt`.
2. Look at it with `python -m mkdocs serve -f wiki/mkdocs.yml`.
3. After a change to `docs/architecture/workspace.dsl`, run `bash wiki/c4.sh`.
4. Commit, then publish with `bash wiki/publish.sh`. It stops on a broken link, or on a diagram that cannot be drawn.

The look is the [Neutralino theme](https://github.com/markbac/neutralino-mkdocs). The copy in `wiki/nt` is not edited here.

## Requirements

The requirements are [Groma](https://github.com/markbac/groma) files: one file each in `requirements`, with the settings in `.groma`. Each has acceptance criteria that name their test cases. Change them with Groma, not by hand, because it keeps their numbers and history. From this folder:

```bash
groma serve --browser     # read and edit them
groma validate            # check them
groma show FR-001         # read one
```

Groma's own `decisions` and `principles` are not used. The decisions are in `docs/architecture/decisions`.

## Printed documents

Build the documents with [techwright](https://github.com/markbac/techwright): `py-doc build` from this folder.

## Contributing

This repository is public. Do not add recordings from a real home, real device names, Wi-Fi details or Matter pairing codes. Keep personal notes in `local/`, which Git ignores.

## Licence

- Firmware, tools and documents: [MIT](LICENSE).
- Hardware design, meaning the circuit board and enclosures with their drawings: [CERN-OHL-P-2.0](LICENSE-HARDWARE).

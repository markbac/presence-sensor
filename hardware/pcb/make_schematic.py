"""Writes the schematic from design.py. Run with KiCad's own Python."""
import re
import uuid
from pathlib import Path

from design import MODULES, NAME, PARTS, REVISION

HERE = Path(__file__).parent
SYMBOLS = Path(__import__("sys").executable).parent.parent / "share/kicad/symbols"
GRID = 2.54
POWER_OUT = {("U1", "+5V"), ("U1", "+3V3"), ("U1", "GND")}


def uid(*parts):
    """The same every time, so that a rebuild changes only what changed."""
    return str(uuid.uuid5(uuid.NAMESPACE_URL, "/".join((NAME, *map(str, parts)))))


def block(text, start):
    depth = 0
    quoted = False
    for i in range(start, len(text)):
        c = text[i]
        if c == '"' and text[i - 1] != "\\":
            quoted = not quoted
        elif not quoted and c in "()":
            depth += 1 if c == "(" else -1
            if depth == 0:
                return text[start:i + 1]
    raise ValueError("unbalanced")


def stock(name):
    """A symbol of KiCad's own library, and its pins as number: (x, y, turn)."""
    library, symbol = name.split(":")
    text = (SYMBOLS / f"{library}.kicad_sym").read_text(encoding="utf8")
    body = block(text, text.index(f'(symbol "{symbol}"'))
    pins = {}
    for match in re.finditer(r"\(pin ", body):
        pin = block(body, match.start())
        x, y, turn = map(float, re.search(r"\(at ([-\d.]+) ([-\d.]+) ([-\d.]+)\)", pin).groups())
        pins[int(re.search(r'\(number "(\d+)"', pin)[1])] = (x, y, int(turn))
    return body.replace(f'(symbol "{symbol}"', f'(symbol "{name}"', 1), pins


def effects(extra=""):
    return f"(effects (font (size 1.27 1.27)){extra})"


def box(ref, value, pins):
    """A plain box for a module, half of its pins on each side."""
    left = (len(pins) + 1) // 2
    height = max(left, len(pins) - left) * GRID
    places, drawn = {}, []
    for i, (number, (name, net)) in enumerate(pins.items()):
        right = i >= left
        row = i - left if right else i
        x, y, turn = (15.24 if right else -15.24), round(((left - 1) // 2 - row) * GRID, 2), (180 if right else 0)
        places[number] = (x, y, turn)
        kind = "no_connect" if net is None else "power_out" if (ref, net) in POWER_OUT else \
            "power_in" if net and (net[0] == "+" or net == "GND") else "bidirectional"
        drawn.append(f'(pin {kind} line (at {x} {y} {turn}) (length 5.08) (name "{name}" {effects()}) '
                     f'(number "{number}" {effects()}))')
    name = f"presence:{ref}"
    return (f'(symbol "{name}" (pin_names (offset 1.016)) (exclude_from_sim no) (in_bom yes) (on_board yes) '
            f'(property "Reference" "{ref[0]}" (at 0 {height / 2 + 3.81} 0) {effects()}) '
            f'(property "Value" "{value}" (at 0 {-height / 2 - 3.81} 0) {effects()}) '
            f'(property "Footprint" "" (at 0 0 0) {effects(" (hide yes)")}) '
            f'(symbol "{ref}_0_1" (rectangle (start -10.16 {height / 2 + GRID}) (end 10.16 {-height / 2 - GRID}) '
            f'(stroke (width 0.254) (type default)) (fill (type background)))) '
            f'(symbol "{ref}_1_1" {" ".join(drawn)}))'), places


SHEET = {"U1": (66.04, 66.04), "J1": (152.4, 50.8), "J2": (152.4, 86.36),
         "J3": (228.6, 45.72), "J4": (228.6, 66.04), "J5": (228.6, 86.36), "J6": (228.6, 106.68),
         "C1": (45.72, 127.0), "C2": (66.04, 127.0), "C3": (86.36, 127.0), "C4": (106.68, 127.0), "C5": (127.0, 127.0),
         "SW1": (157.48, 127.0)}
SHEET |= {f"TP{i}": (40.64 + 17.78 * (i - 1), 162.56) for i in range(1, 11)}
SHEET |= {f"H{i}": (228.6 + 12.7 * (i - 1), 162.56) for i in range(1, 5)}
NOTES = [("Radars, 5 V", 137.16, 33.02), ("I2C sensors, 3.3 V. Pin order as Qwiic and STEMMA QT", 205.74, 33.02),
         ("C1, C2 beside J1. C3, C4 beside J2. C5 beside J3 to J5", 40.64, 111.76),
         ("RX and TX are named from the radar's side", 137.16, 101.6)]


def main():
    library, own, items = {}, [], []
    for ref, (symbol, value, footprint, pins) in PARTS.items():
        X, Y = SHEET[ref]
        if symbol == "box":
            text, places = box(ref, value, pins)
            own.append(text.replace('(symbol "presence:', '(symbol "', 1))
            symbol = f"presence:{ref}"
        else:
            text, places = stock(symbol)
        library[symbol] = text
        nets = {n: p[1] if isinstance(p, tuple) else p for n, p in pins.items()}
        beside = symbol.startswith(("Device", "Connector", "Switch", "Mechanical"))
        aside = 5.08 if beside and ref[0] != "S" else 0  # text to the right of small symbols, above the others
        top = -(len(places) + 1) // 2 * GRID / 2 - GRID - 1.27 if not beside else -7.62
        items.append(
            f'(symbol (lib_id "{symbol}") (at {X} {Y} 0) (unit 1) (exclude_from_sim no) '
            f'(in_bom {"no" if ref[0] in "TH" else "yes"}) (on_board yes) (dnp {"yes" if ref == "J6" else "no"}) '
            f'(uuid "{uid(ref)}") '
            f'(property "Reference" "{ref}" (at {X + aside} {Y - 1.27 if aside else Y + top - 2.54} 0) {effects()}) '
            f'(property "Value" "{value}" (at {X + aside} {Y + 1.27 if aside else Y + top} 0) '
            f'{effects(" (justify left)" if aside else "") if ref[0] != "T" else effects(" (hide yes)")}) '
            f'(property "Footprint" "{footprint}" (at {X} {Y} 0) {effects(" (hide yes)")}) '
            + " ".join(f'(pin "{n}" (uuid "{uid(ref, n)}"))' for n in places)
            + f' (instances (project "{NAME}" (path "/{uid("root")}" (reference "{ref}") (unit 1)))))')
        for number, (px, py, turn) in places.items():
            x, y = round(X + px, 2), round(Y - py, 2)
            if nets.get(number) is None:
                items.append(f'(no_connect (at {x} {y}) (uuid "{uid(ref, number, "nc")}"))')
                continue
            dx, dy = {0: (-GRID, 0), 180: (GRID, 0), 90: (0, GRID), 270: (0, -GRID)}[turn]
            ex, ey = round(x + dx, 2), round(y + dy, 2)
            angle = {0: 180, 180: 0, 90: 270, 270: 90}[turn]
            justify = "right" if angle in (180, 270) else "left"
            items.append(f'(wire (pts (xy {x} {y}) (xy {ex} {ey})) (stroke (width 0.2) (type default)) '
                         f'(uuid "{uid(ref, number, "wire")}"))')
            items.append(f'(global_label "{nets[number]}" (shape passive) (at {ex} {ey} {angle}) '
                         f'{effects(f" (justify {justify})")} (uuid "{uid(ref, number, "label")}"))')
    for text, x, y in NOTES:
        items.append(f'(text "{text}" (exclude_from_sim no) (at {x} {y} 0) {effects(" (justify left)")} (uuid "{uid(text)}"))')
    head = '(version 20251024) (generator "presence")'
    (HERE / f"{NAME}.kicad_sch").write_text(
        f'(kicad_sch {head} (uuid "{uid("root")}") (paper "A4") '
        f'(title_block (title "Presence sensor") (rev "{REVISION}") (comment 1 "Made by hardware/pcb/make_schematic.py")) '
        f'(lib_symbols {" ".join(library.values())})\n' + "\n".join(items)
        + '\n(sheet_instances (path "/" (page "1"))))\n', encoding="utf8", newline="\n")
    (HERE / "presence.kicad_sym").write_text(f"(kicad_symbol_lib {head}\n" + "\n".join(own) + ")\n",
                                             encoding="utf8", newline="\n")

    def table(kind, folder, suffix, used):
        rows = [f'(lib (name "presence") (type "KiCad") (uri "${{KIPRJMOD}}/presence.{suffix}") (options "") (descr ""))']
        rows += [f'(lib (name "{n}") (type "KiCad") (uri "${{KICAD10_{folder}_DIR}}/{n}.{suffix}") (options "") (descr ""))'
                 for n in sorted(used - {"presence"})]
        (HERE / f"{kind}-lib-table").write_text(f"({kind}_lib_table\n  (version 7)\n  " + "\n  ".join(rows) + "\n)\n",
                                                encoding="utf8", newline="\n")
    table("sym", "SYMBOL", "kicad_sym", {s.split(":")[0] for s in library})
    table("fp", "FOOTPRINT", "pretty", {p[2].split(":")[0] for p in PARTS.values()})


main()

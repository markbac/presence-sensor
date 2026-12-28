"""Writes the parts list and positions in JLCPCB's columns, for the parts in FACTORY only."""
import csv
from pathlib import Path

import pcbnew

from design import FACTORY, NAME, PARTS

HERE = Path(__file__).parent


def save(name, rows):
    with open(HERE / f"fab/{name}", "w", newline="", encoding="utf8") as f:
        csv.writer(f, lineterminator="\n").writerows(rows)


def middle(footprint):
    """The middle of the pads: KiCad places a capacitor by its first leg, a factory by its middle."""
    if footprint.GetReference().startswith("J"):
        return footprint.GetPosition()
    pads = [pad.GetPosition() for pad in footprint.Pads()]
    return pcbnew.VECTOR2I(sum(p.x for p in pads) // len(pads), sum(p.y for p in pads) // len(pads))


board = pcbnew.LoadBoard(str(HERE / f"{NAME}.kicad_pcb"))
groups, places = {}, [("Designator", "Mid X", "Mid Y", "Layer", "Rotation")]
for ref in sorted(FACTORY):
    footprint = board.FindFootprintByReference(ref)
    at = middle(footprint)
    places.append((ref, f"{pcbnew.ToMM(at.x):.2f}mm", f"{-pcbnew.ToMM(at.y):.2f}mm",
                   "Bottom" if footprint.IsFlipped() else "Top", round(footprint.GetOrientationDegrees() % 360)))
    groups.setdefault(FACTORY[ref], []).append(ref)
save("jlcpcb-positions.csv", places)
save("jlcpcb-bom.csv", [("Comment", "Designator", "Footprint", "LCSC Part #")] + [
    (part, ",".join(refs), PARTS[refs[0]][2].split(":")[1], number) for (number, part), refs in groups.items()])

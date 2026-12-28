"""Builds and routes the board from design.py and the schematic's netlist. Run with KiCad's own Python."""
import functools
import itertools
import json
import math
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

import pcbnew
from pcbnew import B_Cu, F_Cu, FromMM, ToMM, VECTOR2I

from design import (BOARD, CLEARANCE, EDGE, GROUND_TRACK, KEEP_OUT, LABELS, LOGO, MODULES, NAME, PARTS, PIN_NAMES, PLACES, ROOM_BOX,
                    TEST_PADS, TRACK, TRACK_OTHER, VIA, VIA_DRILL, WORDS)
from router import STEP, Grid

HERE = Path(__file__).parent
FOOTPRINTS = Path(sys.executable).parent.parent / "share/kicad/footprints"
LAYERS = (F_Cu, B_Cu)


def at(x, y):
    return VECTOR2I(FromMM(x), FromMM(y))


def line(parent, layer, points, width):
    for (x0, y0), (x1, y1) in zip(points, points[1:]):
        shape = pcbnew.PCB_SHAPE(parent, pcbnew.SHAPE_T_SEGMENT)
        shape.SetStart(at(x0, y0))
        shape.SetEnd(at(x1, y1))
        shape.SetLayer(layer)
        shape.SetWidth(FromMM(width))
        parent.Add(shape)


def text(parent, words, x, y, layer=pcbnew.F_SilkS, size=1.0, mirrored=False):
    t = pcbnew.PCB_TEXT(parent)
    t.SetText(words)
    t.SetPosition(at(x, y))
    t.SetLayer(layer)
    t.SetTextSize(at(size, size))
    t.SetTextThickness(FromMM(size * 0.15))
    t.SetMirrored(mirrored)
    parent.Add(t)


def make_modules():
    """The footprints of the three modules, from their makers' drawings."""
    folder = HERE / "presence.pretty"
    folder.mkdir(exist_ok=True)
    for name, m in MODULES.items():
        w, h = m["size"]
        f = pcbnew.FOOTPRINT(None)
        f.SetFPIDAsString(f"presence:{name}")
        f.SetAttributes(pcbnew.FP_THROUGH_HOLE)
        outline = [(0, 0), (w, 0), (w, h), (0, h), (0, 0)]
        line(f, pcbnew.F_Fab, outline, 0.1)
        for y in (0.1, h - 0.1):  # only two sides, clear of the pads and the board edge
            line(f, pcbnew.F_SilkS, [(2.5, y), (w - 5, y)], 0.15)
        # The module stands on sockets, so other parts may sit under it. Only the sockets need their own room.
        for group in m["sockets"]:
            xs, ys = zip(*(m["pads"][n] for n in group))
            x0, y0, x1, y1 = min(xs) - 1.35, min(ys) - 1.35, max(xs) + 1.35, max(ys) + 1.35
            line(f, pcbnew.F_CrtYd, [(x0, y0), (x1, y0), (x1, y1), (x0, y1), (x0, y0)], 0.05)
        for number, (x, y) in m["pads"].items():
            pad = pcbnew.PAD(f)
            pad.SetNumber(str(number))
            pad.SetAttribute(pcbnew.PAD_ATTRIB_PTH)
            pad.SetShape(pcbnew.PAD_SHAPE_RECT if number == 1 else pcbnew.PAD_SHAPE_CIRCLE)
            size = m["drill"] + (0.7 if m["drill"] >= 1 else 0.5)
            pad.SetSize(at(size, size))
            pad.SetDrillSize(at(m["drill"], m["drill"]))
            pad.SetLayerSet(pad.PTHMask())
            pad.SetPosition(at(x, y))
            f.Add(pad)
        for path, pin, turn in m["models"]:
            model = pcbnew.FP_3DMODEL()
            model.m_Filename = "${KICAD10_3DMODEL_DIR}/" + path
            x, y = m["pads"][pin]
            model.m_Offset = pcbnew.VECTOR3D(x, -y, 0)
            model.m_Rotation = pcbnew.VECTOR3D(0, 0, turn)
            f.Models().push_back(model)
        f.Reference().SetPosition(at(w / 2, h / 2 - 1))
        f.Value().SetPosition(at(w / 2, h / 2 + 1))
        f.Value().SetLayer(pcbnew.F_Fab)
        pcbnew.PCB_IO_MGR.FindPlugin(pcbnew.PCB_IO_MGR.KICAD_SEXP).FootprintSave(str(folder), f)


def place(board, netlist):
    nets, wires = {}, {}
    for net in netlist.iter("net"):
        item = pcbnew.NETINFO_ITEM(board, net.get("name"))
        board.Add(item)
        for node in net.iter("node"):
            nets[node.get("ref"), node.get("pin")] = item
    ids = {c.get("ref"): c.findtext("tstamps") for c in netlist.iter("comp")}
    for ref, (_, value, footprint, _) in PARTS.items():
        library, name = footprint.split(":")
        folder = HERE / "presence.pretty" if library == "presence" else FOOTPRINTS / f"{library}.pretty"
        f = pcbnew.FootprintLoad(str(folder), name)
        f.SetFPIDAsString(footprint)
        f.SetReference(ref)
        f.SetValue(value)
        f.SetPath(pcbnew.KIID_PATH("/" + ids[ref]))
        x, y, side, turn = PLACES[ref]
        if library == "presence" and side == "back":
            x += MODULES[name]["size"][0]  # its left side becomes its right side
        f.SetPosition(at(x, y))
        board.Add(f)
        if side == "back":
            f.Flip(f.GetPosition(), pcbnew.FLIP_DIRECTION_LEFT_RIGHT)
        f.SetOrientationDegrees(turn + (f.GetOrientationDegrees() if side == "back" else 0))
        if ref == "J6":
            f.SetDNP(True)
        if ref[0] in "TH":
            f.SetExcludedFromBOM(True)
            f.SetExcludedFromPosFiles(True)
            f.Reference().SetVisible(False)
        if ref in LABELS:
            x, y, size = LABELS[ref]
            f.Reference().SetPosition(at(x, y))
            f.Reference().SetTextAngleDegrees(0)
            f.Reference().SetTextSize(at(size, size))
            f.Reference().SetTextThickness(FromMM(size * 0.15))
        for pad in f.Pads():
            if pad.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH:
                pad.SetLocalClearance(FromMM(0.4))
            if (ref, pad.GetNumber()) in nets:
                pad.SetNet(nets[ref, pad.GetNumber()])
    return nets


def inside(x, y, polygon):
    result = False
    for (x0, y0), (x1, y1) in zip(polygon, polygon[1:] + polygon[:1]):
        if (y0 > y) != (y1 > y) and x < (x1 - x0) * (y - y0) / (y1 - y0) + x0:
            result = not result
    return result


@functools.cache
def allowed(x, y, edge):
    if not (edge <= x <= BOARD[0] - edge and edge <= y <= BOARD[1] - edge):
        return False
    r = edge - EDGE + 0.05
    return not any(inside(x + dx, y + dy, KEEP_OUT) for dx in (-r, 0, r) for dy in (-r, 0, r))


def route(board):
    grid, pads = Grid(*BOARD), {}
    for pad in board.GetPads():
        box = pad.GetBoundingBox()
        x0, y0, x1, y1 = (ToMM(v) for v in (box.GetLeft(), box.GetTop(), box.GetRight(), box.GetBottom()))
        layers = tuple(i for i, layer in enumerate(LAYERS) if pad.IsOnLayer(layer))
        net = pad.GetNetname() or None
        x, y = ToMM(pad.GetPosition().x), ToMM(pad.GetPosition().y)
        if pad.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH:
            grid.add_circle(x, y, ToMM(pad.GetDrillSize().x) / 2 + 0.15, (0, 1), None)
            continue
        if pad.GetShape() == pcbnew.PAD_SHAPE_CIRCLE:
            grid.add_circle(x, y, (x1 - x0) / 2, layers, net)
        else:
            grid.add_box(x0, y0, x1, y1, layers, net)
        ground = (pad.GetParentFootprint().GetReference(), pad.GetNumber()) in GROUND_TRACK
        if net and (net != "GND" or ground) and not net.startswith("unconnected"):
            reach = min(x1 - x0, y1 - y0) / 2 - 0.05
            cells = [(layer, i, j) for layer in layers
                     for i in range(round((x - reach) / STEP), round((x + reach) / STEP) + 1)
                     for j in range(round((y - reach) / STEP), round((y + reach) / STEP) + 1)
                     if (i * STEP - x) ** 2 + (j * STEP - y) ** 2 <= reach ** 2]
            pads.setdefault(net, []).append(((x, y), cells))
    order = sorted(pads, key=lambda n: (n == "GND", -TRACK.get(n, 0), len(pads[n])))
    waiting, laid, moved = list(order), {}, 0
    while waiting:
        if moved > 300:
            raise SystemExit("not routed")
        net = waiting.pop(0)
        laid[net], in_the_way = wire_net(grid, net, pads[net])
        for other in in_the_way:
            grid.wires.pop(other)
            laid.pop(other)
            grid.price[other] = grid.price.get(other, 30) + 30
            waiting.append(other)
            moved += 1
    print(len(order), "nets routed,", moved, "moved out of the way")
    draw(board, [wire for net in order for wire in laid[net]])


def wire_net(grid, net, pads):
    """The tracks and vias of one net, and the nets it crosses."""
    width = TRACK.get(net, TRACK_OTHER)
    track_reach, via_reach = CLEARANCE + 0.02 + width / 2, CLEARANCE + VIA / 2 + 0.05
    tracks = grid.blocked(net, track_reach, EDGE + width / 2, allowed)
    vias = grid.blocked(net, via_reach, EDGE + VIA / 2, allowed)
    joined, rest, made, used, holes = [pads[0]], pads[1:], [], [], []
    cells, wires = list(pads[0][1]), []
    while rest:
        goals = {c: p for p in rest for c in p[1]}
        path = grid.path(cells, goals, tracks, vias)
        if path is None:
            raise SystemExit(f"no way for {net}, whatever is moved")
        used += path
        end = goals[path[-1]]
        start = next((p for p in joined if path[0] in p[1]), None)
        points = [(layer, i * STEP, j * STEP) for layer, i, j in path]
        if start:
            points.insert(0, (points[0][0], *start[0]))
        points.append((points[-1][0], *end[0]))
        for (la, xa, ya), (lb, xb, yb) in zip(points, points[1:]):
            if la != lb:
                made.append(("via", net, xa, ya))
                wires.append(("circle", (0, 1), net, (xa, ya, VIA / 2)))
                holes += [(layer, round(xa / STEP), round(ya / STEP)) for layer in (0, 1)]
            elif (xa, ya) != (xb, yb):
                made.append(("track", net, xa, ya, xb, yb, width, la))
                wires.append(("track", (la,), net, (xa, ya, xb, yb, width / 2)))
        cells += path + end[1]
        joined.append(end)
        rest = [p for p in rest if p is not end]
    in_the_way = [n for n in grid.wires if n != net and (grid.crosses(n, used, track_reach) or grid.crosses(n, holes, via_reach))]
    grid.wires[net] = wires
    return made, in_the_way


def add_via(board, net, x, y):
    via = pcbnew.PCB_VIA(board)
    via.SetPosition(at(x, y))
    via.SetWidth(FromMM(VIA))
    via.SetDrill(FromMM(VIA_DRILL))
    via.SetNet(net)
    board.Add(via)


def draw(board, made):
    for item in merged(made):
        net = board.FindNet(item[1])
        if item[0] == "via":
            add_via(board, net, *item[2:])
            continue
        _, _, x0, y0, x1, y1, width, layer = item
        track = pcbnew.PCB_TRACK(board)
        track.SetStart(at(x0, y0))
        track.SetEnd(at(x1, y1))
        track.SetWidth(FromMM(width))
        track.SetLayer(LAYERS[layer])
        track.SetNet(net)
        board.Add(track)


def merged(made):
    """Joins steps that go on in the same direction."""
    out = []
    for item in made:
        last = out[-1] if out else None
        if item[0] == "track" and last and last[0] == "track" and last[1] == item[1] and last[7] == item[7] \
                and last[4:6] == item[2:4]:
            ax, ay, bx, by = last[4] - last[2], last[5] - last[3], item[4] - item[2], item[5] - item[3]
            if abs(ax * by - ay * bx) < 1e-6 and ax * bx + ay * by > 0:
                out[-1] = (*last[:4], *item[4:])
                continue
        out.append(item)
    return out


def zone(board, layers, points, keep_out=False):
    z = pcbnew.ZONE(board)
    chosen = pcbnew.LSET()
    for layer in layers:
        chosen.AddLayer(layer)
    z.SetLayerSet(chosen)
    outline = z.Outline()
    outline.NewOutline()
    for x, y in points:
        outline.Append(FromMM(x), FromMM(y))
    if keep_out:
        z.SetIsRuleArea(True)
        z.SetZoneName("XIAO antenna")
        z.SetDoNotAllowZoneFills(True)
        z.SetDoNotAllowTracks(True)
        z.SetDoNotAllowVias(True)
        z.SetDoNotAllowPads(False)
        z.SetDoNotAllowFootprints(False)
    else:
        z.SetNet(board.FindNet("GND"))
        z.SetLocalClearance(FromMM(0.25))
        z.SetMinThickness(FromMM(0.25))
        z.SetThermalReliefGap(FromMM(0.3))
        z.SetThermalReliefSpokeWidth(FromMM(0.5))
        z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    board.Add(z)


def stitch(board):
    """Joins the two ground areas wherever there is room, about every 6 mm."""
    grid = Grid(*BOARD)
    for pad in board.GetPads():
        box = pad.GetBoundingBox()
        room = 0.2 if pad.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH else 0
        grid.add_box(ToMM(box.GetLeft()) - room, ToMM(box.GetTop()) - room, ToMM(box.GetRight()) + room, ToMM(box.GetBottom()) + room, (0, 1), "x")
    for t in board.GetTracks():
        a, b = t.GetStart(), t.GetEnd()
        grid.items.append(("track", (0, 1), "x", (ToMM(a.x), ToMM(a.y), ToMM(b.x), ToMM(b.y), ToMM(t.GetWidth(F_Cu) if t.Type() == pcbnew.PCB_VIA_T else t.GetWidth()) / 2)))
    taken = [cost != 0 for cost in grid.blocked("GND", VIA / 2 + 0.3, EDGE + VIA / 2 + 0.2, allowed)[0]]
    placed = []
    for j, i in itertools.product(range(grid.h), range(grid.w)):
        x, y = i * STEP, j * STEP
        if not taken[j * grid.w + i] and all((x - a) ** 2 + (y - b) ** 2 > 36 for a, b in placed):
            placed.append((x, y))
            add_via(board, board.FindNet("GND"), x, y)
    print(len(placed), "ground vias")


def fill(board):
    """Fills the ground areas, then takes away each ground via that does not join the main area of both sides."""
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    main_areas = []
    for z in board.Zones():
        if not z.GetIsRuleArea():
            areas = z.GetFilledPolysList(z.GetLayer())
            main_areas.append((areas, max(range(areas.OutlineCount()), key=lambda i: areas.Outline(i).Area())))
    loose = [v for v in board.GetTracks() if v.Type() == pcbnew.PCB_VIA_T and v.GetNetname() == "GND"
             and not all(areas.Contains(v.GetPosition(), best) for areas, best in main_areas)]
    routed = {(t.GetStart().x, t.GetStart().y) for t in board.GetTracks() if t.Type() != pcbnew.PCB_VIA_T} \
        | {(t.GetEnd().x, t.GetEnd().y) for t in board.GetTracks() if t.Type() != pcbnew.PCB_VIA_T}
    for via in loose:
        if (via.GetPosition().x, via.GetPosition().y) not in routed:
            board.Delete(via)
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    print(len(loose), "ground vias taken away")


def words(board):
    """Everything printed on the board. Pin names come from PARTS, so they always match the wiring."""
    for words_, x, y, size, side in WORDS:
        text(board, words_, x, y, pcbnew.B_SilkS if side == "back" else pcbnew.F_SilkS, size, side == "back")
    for ref, pins, dx, dy, side in PIN_NAMES:
        for pad in board.FindFootprintByReference(ref).Pads():
            if int(pad.GetNumber()) in pins:
                at_ = pad.GetPosition()
                text(board, PARTS[ref][3][int(pad.GetNumber())][0], ToMM(at_.x) + dx, ToMM(at_.y) + dy,
                     pcbnew.B_SilkS if side == "back" else pcbnew.F_SilkS, 0.8, side == "back")
    for ref, (x, y, _, _) in PLACES.items():
        if ref.startswith("TP"):
            text(board, TEST_PADS.get(PARTS[ref][1], PARTS[ref][1]), x, y + 1.7, pcbnew.B_SilkS, 0.8, True)
    x, y, w, h = ROOM_BOX
    line(board, pcbnew.F_SilkS, [(x, y), (x + w, y), (x + w, y + h), (x, y + h), (x, y)], 0.2)
    logo(board, *LOGO)


def logo(board, x, y, width):
    """The Neutralino N, from neutralino-light.svg: its 32 x 32 drawing, in one colour."""
    scale = width / 26.6

    def stroke(points, thick):
        line(board, pcbnew.F_SilkS, [(x + (a - 16) * scale, y + (b - 16) * scale) for a, b in points], thick * scale)

    def oval(rx, ry, turn, thick):
        c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
        around = [2 * math.pi * i / 72 for i in range(73)]
        stroke([(16 + rx * math.cos(t) * c - ry * math.sin(t) * s, 16 + rx * math.cos(t) * s + ry * math.sin(t) * c) for t in around], thick)

    stroke([(8.5, 25), (8.5, 7), (13.6, 12.6)], 2.9)
    stroke([(23.5, 7), (23.5, 25), (18.4, 19.4)], 2.9)
    oval(3.4, 3.4, 0, 2.6)
    oval(13.4, 5.0, -24, 1.8)


def project():
    """Rules for a low-cost factory. KiCad reads them with the board."""
    rules = {"min_clearance": CLEARANCE, "min_track_width": 0.2, "min_via_diameter": 0.6, "min_via_annular_width": 0.13,
             "min_through_hole_diameter": 0.3, "min_copper_edge_clearance": 0.3, "min_hole_to_hole": 0.25,
             "min_hole_clearance": 0.25, "min_text_height": 0.8, "min_text_thickness": 0.12, "solder_mask_to_copper_clearance": 0.0}
    net_class = {"name": "Default", "clearance": CLEARANCE, "track_width": TRACK_OTHER, "via_diameter": VIA, "via_drill": VIA_DRILL}
    (HERE / f"{NAME}.kicad_pro").write_text(json.dumps(
        {"board": {"design_settings": {"rules": rules}}, "meta": {"filename": f"{NAME}.kicad_pro", "version": 3},
         "net_settings": {"classes": [net_class], "meta": {"version": 4}}}, indent=2) + "\n", encoding="utf8", newline="\n")


def main():
    project()
    make_modules()
    path = HERE / f"{NAME}.kicad_pcb"
    path.unlink(missing_ok=True)
    board = pcbnew.NewBoard(str(path))
    board.GetDesignSettings().m_HoleClearance = FromMM(0.25)
    board.GetDesignSettings().m_CopperEdgeClearance = FromMM(0.3)
    netlist = ET.parse(HERE / "build/net.xml").getroot()
    line(board, pcbnew.Edge_Cuts, [(0, 0), (BOARD[0], 0), BOARD, (0, BOARD[1]), (0, 0)], 0.1)
    place(board, netlist)
    route(board)
    stitch(board)
    zone(board, [F_Cu, B_Cu], KEEP_OUT, keep_out=True)
    for layer in LAYERS:
        zone(board, [layer], [(0.4, 0.4), (BOARD[0] - 0.4, 0.4), (BOARD[0] - 0.4, BOARD[1] - 0.4), (0.4, BOARD[1] - 0.4)])
    words(board)
    fill(board)
    pcbnew.SaveBoard(str(path), board)


main()

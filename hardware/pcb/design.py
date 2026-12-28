"""The board as data: parts, nets and places. make_schematic.py and make_board.py read it.

Places are in mm seen from the front, the side that faces the room: x to the right, y down, from the
top left corner. Module drawings: Hi-Link LD2412 manual section 4, Hi-Link LD2450 manual section 4,
Seeed XIAO ESP32-C6 footprint.
"""
NAME = "presence-sensor"
REVISION = "A"
BOARD = (55.0, 42.0)

# Own footprints: size of the module, then pads as number: (x, y) from the module's top left corner,
# seen from the side it is fitted on.
MODULES = {
    "XIAO_ESP32C6": {
        "size": (21.0, 17.8),
        "sockets": [range(1, 8), range(8, 15)],
        "drill": 1.0,
        "pads": {**{n: (18.12 - 2.54 * (n - 1), 1.28) for n in range(1, 8)},
                 **{n: (2.88 + 2.54 * (n - 8), 16.52) for n in range(8, 15)}},
        "models": [("Connector_PinSocket_2.54mm.3dshapes/PinSocket_1x07_P2.54mm_Vertical.step", 1, 90),
                   ("Connector_PinSocket_2.54mm.3dshapes/PinSocket_1x07_P2.54mm_Vertical.step", 14, 90)],
    },
    "HLK_LD2412": {
        "size": (28.0, 11.0),
        "sockets": [range(1, 4), range(4, 8)],
        "drill": 1.0,
        "pads": {1: (0.9, 2.96), 2: (0.9, 5.5), 3: (0.9, 8.04),
                 4: (27.1, 1.69), 5: (27.1, 4.23), 6: (27.1, 6.77), 7: (27.1, 9.31)},
        "models": [("Connector_PinSocket_2.54mm.3dshapes/PinSocket_1x03_P2.54mm_Vertical.step", 1, 0),
                   ("Connector_PinSocket_2.54mm.3dshapes/PinSocket_1x04_P2.54mm_Vertical.step", 4, 0)],
    },
    "HLK_LD2450": {
        "size": (44.0, 15.0),
        "sockets": [range(1, 9)],
        "drill": 0.8,
        "pads": {1: (6.0, 4.04), 2: (4.0, 4.04), 3: (6.0, 6.04), 4: (4.0, 6.04),
                 5: (6.0, 8.04), 6: (4.0, 8.04), 7: (6.0, 10.04), 8: (4.0, 10.04)},
        "models": [("Connector_PinSocket_2.00mm.3dshapes/PinSocket_2x04_P2.00mm_Vertical.step", 1, 0)],
    },
}

# Reference: symbol, value, footprint, {pin: (name, net)}. A net of None is left unconnected on purpose.
I2C = {1: "GND", 2: "+3V3", 3: "SDA", 4: "SCL"}
PARTS = {
    "U1": ("box", "XIAO ESP32-C6", "presence:XIAO_ESP32C6", {
        1: ("D0", "RAD1_OUT"), 2: ("D1", "SPARE1"), 3: ("D2", "RAD2_RX"), 4: ("D3", "RAD2_TX"),
        5: ("D4", "SDA"), 6: ("D5", "SCL"), 7: ("D6", "RAD1_RX"), 8: ("D7", "RAD1_TX"),
        9: ("D8", "BUTTON"), 10: ("D9", "SPARE2"), 11: ("D10", "SPARE3"),
        12: ("3V3", "+3V3"), 13: ("GND", "GND"), 14: ("5V", "+5V")}),
    "J1": ("box", "HLK-LD2412", "presence:HLK_LD2412", {
        1: ("OUT", "RAD1_OUT"), 2: ("GND", "GND"), 3: ("+5V", "+5V"), 4: ("TX", "RAD1_TX"),
        5: ("RX", "RAD1_RX"), 6: ("G", "GND"), 7: ("3V3", None)}),
    "J2": ("box", "HLK-LD2450 (optional)", "presence:HLK_LD2450", {
        1: ("5V", "+5V"), 2: ("RX", "RAD2_RX"), 3: ("3V3", None), 4: ("TX", "RAD2_TX"),
        5: ("PA9", None), 6: ("DP", None), 7: ("GND", "GND"), 8: ("DM", None)}),
    **{ref: ("Connector_Generic:Conn_01x04", "I2C JST-SH",
             "Connector_JST:JST_SH_SM04B-SRSS-TB_1x04-1MP_P1.00mm_Horizontal", I2C) for ref in ("J3", "J4", "J5")},
    "J6": ("Connector_Generic:Conn_01x04", "I2C, DIY build only",
           "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical", I2C),
    "C1": ("Device:C_Polarized", "100uF 10V", "Capacitor_THT:CP_Radial_D6.3mm_P2.50mm", {1: "+5V", 2: "GND"}),
    "C2": ("Device:C", "100nF", "Capacitor_THT:C_Disc_D3.8mm_W2.6mm_P2.50mm", {1: "+5V", 2: "GND"}),
    "C3": ("Device:C_Polarized", "100uF 10V", "Capacitor_THT:CP_Radial_D6.3mm_P2.50mm", {1: "+5V", 2: "GND"}),
    "C4": ("Device:C", "100nF", "Capacitor_THT:C_Disc_D3.8mm_W2.6mm_P2.50mm", {1: "+5V", 2: "GND"}),
    "C5": ("Device:C_Polarized", "22uF 10V", "Capacitor_THT:CP_Radial_D5.0mm_P2.00mm", {1: "+3V3", 2: "GND"}),
    "SW1": ("Switch:SW_Push", "Mode, side press",
            "Button_Switch_THT:SW_Tactile_SPST_Angled_PTS645Vx31-2LFS", {1: "BUTTON", 2: "GND"}),
    **{f"TP{i}": ("Connector:TestPoint", net, "TestPoint:TestPoint_Pad_D1.5mm", {1: net}) for i, net in enumerate(
        ("+5V", "+3V3", "GND", "RAD1_RX", "RAD1_TX", "RAD2_RX", "RAD2_TX", "SPARE1", "SPARE2", "SPARE3"), 1)},
    **{f"H{i}": ("Mechanical:MountingHole", "M2.5", "MountingHole:MountingHole_2.7mm_M2.5", {}) for i in range(1, 5)},
}

# What the factory fits, if asked: reference, LCSC part number, maker's part. All on the back.
FACTORY = {
    **{ref: ("C160404", "JST SM04B-SRSS-TB(LF)(SN)") for ref in ("J3", "J4", "J5")},
    **{ref: ("C108856", "Rubycon 25YXF100MEFC6.3X11, 100uF 25V") for ref in ("C1", "C3")},
    **{ref: ("C1620173", "Vishay K104K15X7RF53L2, 100nF 50V") for ref in ("C2", "C4")},
    "C5": ("C88755", "Rubycon 50YXF22MEFC5X11, 22uF 50V"),
}

# Reference: x, y, side, turn. Modules are placed by the top left corner of their outline, the others by their origin.
PLACES = {
    "U1": (0, 17.0, "back", 0), "J1": (25.5, 17.5, "front", 0), "J2": (5.5, 2.0, "front", 0),
    "J3": (10.5, 38.75, "back", 0), "J4": (31.0, 38.75, "back", 0), "J5": (40.0, 38.75, "back", 0),
    "J6": (37.0, 3.5, "back", 90),
    "C1": (34.0, 20.5, "back", 0), "C2": (34.0, 26.5, "back", 0),
    "C3": (18.5, 6.2, "back", 0), "C4": (18.5, 12.6, "back", 0), "C5": (40.0, 31.0, "back", 0),
    "SW1": (52.4, 34.75, "back", 270),
    **{f"TP{i}": (26.5 + 5.6 * ((i - 1) % 5), 9.5 + 4.6 * ((i - 1) // 5), "back", 0) for i in range(1, 11)},
    "H1": (3, 3, "front", 0), "H2": (52, 3, "front", 0), "H3": (3, 39, "front", 0), "H4": (52, 39, "front", 0),
}

# Where each reference is printed: x, y, size.
LABELS = {
    "U1": (8.5, 23.2, 1.0), "J1": (39.5, 21.7, 1.0), "J2": (30.0, 7.7, 1.0), "J3": (15.2, 38.5, 0.8), "J4": (31.0, 35.2, 0.8),
    "J5": (40.0, 35.2, 0.8), "J6": (47.0, 3.5, 0.8), "C1": (37.4, 18.6, 0.8), "C2": (37.0, 26.5, 0.8), "C3": (22.4, 4.0, 0.8),
    "C4": (21.5, 12.6, 0.8), "C5": (42.6, 33.0, 0.8), "SW1": (47.2, 34.2, 0.8),
}

# Other words on the board: text, x, y, size, side.
WORDS = [
    (f"Presence sensor  rev {REVISION}", 14.2, 38.4, 1.1, "front"),
    ("github.com/markbac/presence-sensor", 17.4, 40.5, 0.8, "front"),
    ("ROOM SIDE", 7.6, 24.6, 1.0, "front"), ("sockets down", 7.6, 26.4, 0.8, "front"),
    ("NEUTRALINO", 19.9, 31.0, 0.9, "front"),
    ("LD2450, optional", 30, 9.7, 1.0, "front"), ("5 V", 30, 11.5, 0.8, "front"), ("module lies this way >", 27.0, 5.6, 0.8, "front"),
    ("LD2412", 39.5, 23.5, 1.0, "front"), ("5 V", 39.5, 25.2, 0.8, "front"),
    ("Room:", 30.0, 32.9, 0.8, "front"),
    ("XIAO ESP32-C6", 8.5, 24.5, 1.0, "back"), ("USB >", 3.0, 27.2, 0.9, "back"),
    ("HOLD BUTTON", 43.6, 27.2, 0.8, "back"), ("3 s mode", 45.0, 28.6, 0.8, "back"), ("10 s clear", 45.0, 30.0, 0.8, "back"),
    ("I2C, DIY BUILD", 40.8, 1.3, 0.8, "back"), ("C  D  3V  G", 40.8, 5.8, 0.8, "back"),
    ("I2C SENSORS 3.3 V", 25.6, 33.0, 0.8, "back"), ("G 3V D C", 35.5, 34.2, 0.8, "back"),
    ("TEST PADS", 31.0, 7.4, 0.8, "back"),
    ("100uF", 38.4, 20.1, 0.8, "back"), ("100nF", 38.0, 25.0, 0.8, "back"), ("100uF", 22.9, 5.5, 0.8, "back"),
    ("100nF", 22.4, 14.0, 0.8, "back"), ("22uF", 43.6, 31.6, 0.8, "back"),
]
# Pin names beside the pads: part, pins, how far right and down, side. Radar RX and TX are the radar's own.
PIN_NAMES = [
    ("J1", range(1, 4), 2.6, 0, "front"), ("J1", range(4, 8), -2.6, 0, "front"),
    ("J2", (1, 3, 5, 7), 2.3, 0, "front"), ("J2", (2, 4, 6, 8), -2.0, 0, "front"),
    ("U1", range(8, 15), 0, 1.7, "front"), ("U1", range(1, 8), 0, 1.7, "front"),
    ("U1", range(1, 15), 0, 1.9, "back"),
]
TEST_PADS = {"SPARE1": "D1", "SPARE2": "D9", "SPARE3": "D10"}  # the others are printed as their net
ROOM_BOX = (28.0, 34.0, 20.0, 5.0)  # to write on: x, y, width, height
LOGO = (19.9, 25.6, 8.8)  # middle, width. On the bare patch at the antenna, where no radar covers it

# No copper around the XIAO's antenna, on either side.
KEEP_OUT = [(15.0, 19.6), (19.4, 19.6), (19.4, 17.0), (24.8, 17.0), (24.8, 35.0), (19.4, 35.0), (19.4, 32.2), (15.0, 32.2)]

TRACK = {"+5V": 0.8, "+3V3": 0.5, "GND": 0.5}  # mm
# Ground is an area of copper on both sides. These small pads get a track of their own as well.
GROUND_TRACK = {("J3", "1"), ("J4", "1"), ("J5", "1"), ("C5", "2")}
TRACK_OTHER, CLEARANCE, VIA, VIA_DRILL, EDGE = 0.25, 0.2, 0.7, 0.35, 0.4

#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later
# ruff: noqa: E501  (long SVG strings read better on one line)

"""Draw the TMR stick's first rig on an upright breadboard, as it looks when built (docs/tmr-stick-bench.md).

The same circuit as scripts/draw_tmr_first_rig.py, laid out the way you'd build it:
each part in its holes, wires in their colours, and each used row labelled.

Run from the repo root:

    python3 scripts/draw_tmr_first_rig_real.py

It writes docs/images/tmr-first-rig-breadboard-real.svg.
"""

from pathlib import Path

W, H = 1640, 1500
P = 40  # row pitch, px
X_MINUS, X_PLUS = 360, 404  # rail columns
COLX = {c: 470 + 40 * i for i, c in enumerate("abcde")}
COLX.update({c: 710 + 40 * i for i, c in enumerate("fghij")})
NROW = 22
BOARD_L, BOARD_R = 320, 900


def ry(r):
    return 330 + P * (r - 1)


BOARD_T, BOARD_B = ry(1) - 40, ry(NROW) + 40
STICK_B = 200  # bottom edge of the stick's plate
C3_T = 1290  # top edge of the C3

C = {
    "red": "#e0453a",
    "black": "#333333",
    "grey": "#8a8f94",
    "yellow": "#f2c230",
    "purple": "#8064d8",
    "orange": "#ef9a1f",
    "blue": "#2f78d6",
    "green": "#3a9a3a",
    "pink": "#d6507e",
    "white": "#ffffff",
}
BAND = {"brown": "#7b4a12", "black": "#1b1b1b", "red": "#d32f2f", "gold": "#c9a227"}

out = []
o = out.append


def text(x, y, s, size=16, anchor="start", fill="#444", weight="normal", halo=False):
    h = ' stroke="#fff" stroke-width="4" stroke-linejoin="round" paint-order="stroke"' if halo else ""
    o(
        f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" fill="{fill}" font-weight="{weight}"{h}>{s}</text>'
    )


def path(points):
    return "M" + " L".join(f"{x},{y}" for x, y in points)


def wire(d, color, stripe=None, end=None):
    """A flat wire with a white edge, so crossings read as one over the other; stripe draws a white wire with coloured stripes."""
    o(f'<path d="{d}" fill="none" stroke="#fff" stroke-width="10" stroke-linecap="round" stroke-linejoin="round"/>')
    if stripe:
        o(
            f'<path d="{d}" fill="none" stroke="#c9c9c9" stroke-width="6.5" stroke-linecap="round" stroke-linejoin="round"/>'
        )
        o(
            f'<path d="{d}" fill="none" stroke="#ffffff" stroke-width="4.5" stroke-linecap="round" stroke-linejoin="round"/>'
        )
        o(
            f'<path d="{d}" fill="none" stroke="{C[stripe]}" stroke-width="4.5" stroke-dasharray="10 8" stroke-linejoin="round"/>'
        )
    else:
        o(
            f'<path d="{d}" fill="none" stroke="{C[color]}" stroke-width="5.5" stroke-linecap="round" stroke-linejoin="round"/>'
        )
    if end:
        o(f'<circle cx="{end[0]}" cy="{end[1]}" r="5" fill="{C[stripe or color]}" stroke="#fff" stroke-width="1.5"/>')


def leg(x1, y1, x2, y2):
    o(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#8d8d8d" stroke-width="3"/>')
    for x, y in ((x1, y1), (x2, y2)):
        o(f'<circle cx="{x}" cy="{y}" r="4" fill="#8d8d8d"/>')


def resistor(x1, y1, x2, y2, bands, value):
    leg(x1, y1, x2, y2)
    mx, my = (x1 + x2) / 2, (y1 + y2) / 2
    rot = 0 if abs(x2 - x1) >= abs(y2 - y1) else 90
    o(f'<g transform="translate({mx},{my}) rotate({rot})">')
    o('<rect x="-25" y="-11" width="50" height="22" rx="8" fill="#f7c97a" stroke="#9a6b1c" stroke-width="1.5"/>')
    for x, b in zip((-15, -7, 1, 14), bands, strict=True):
        o(f'<rect x="{x - 2}" y="-11" width="4" height="22" fill="{BAND[b]}"/>')
    o("</g>")
    return mx, my


def hole(x, y):
    o(f'<circle cx="{x}" cy="{y}" r="5.5" fill="#bdbdbd"/>')


def tint(r, half, color, op):
    x0, x1 = (COLX["a"], COLX["e"]) if half == "near" else (COLX["f"], COLX["j"])
    o(f'<rect x="{x0 - 20}" y="{ry(r) - 17}" width="{x1 - x0 + 40}" height="34" rx="9" fill="{color}" opacity="{op}"/>')


o(
    f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" font-family="Roboto, Helvetica, Arial, sans-serif" font-size="16">'
)
o(
    "<title>TMR stick first rig on an upright breadboard, as built: the stick's plate at the top, the ESP32-C3 at the bottom, the 1.8 V divider with its capacitors, the rail check to GPIO4, X and Y to GPIO0 and GPIO1, the push button to GPIO5</title>"
)
o(f'<rect width="{W}" height="{H}" fill="#ffffff"/>')

# --- breadboard ------------------------------------------------------------
o(
    f'<rect x="{BOARD_L}" y="{BOARD_T}" width="{BOARD_R - BOARD_L}" height="{BOARD_B - BOARD_T}" rx="16" fill="#ffffff" stroke="#cfcfcf" stroke-width="2"/>'
)
o(
    f'<line x1="{X_MINUS - 22}" y1="{BOARD_T + 20}" x2="{X_MINUS - 22}" y2="{BOARD_B - 20}" stroke="#2f78d6" stroke-width="3"/>'
)
o(
    f'<line x1="{X_PLUS + 22}" y1="{BOARD_T + 20}" x2="{X_PLUS + 22}" y2="{BOARD_B - 20}" stroke="#e0453a" stroke-width="3"/>'
)
text(X_MINUS, BOARD_T + 22, "−", 20, "middle", "#2f78d6", "bold")
text(X_PLUS, BOARD_T + 22, "+", 20, "middle", "#e0453a", "bold")
cm = (COLX["e"] + COLX["f"]) / 2
o(f'<rect x="{cm - 6}" y="{BOARD_T + 14}" width="12" height="{BOARD_B - BOARD_T - 28}" rx="6" fill="#f1f1f1"/>')
for c in "abcdefghij":
    text(COLX[c], BOARD_T + 22, c, 13, "middle", "#a0a0a0")

# row tints
tint(3, "near", "#d9d9d9", 0.75)
tint(13, "near", "#d9d9d9", 0.75)
tint(6, "near", "#ffd59a", 0.8)
tint(6, "far", "#ffd59a", 0.8)
tint(9, "far", "#d9d0f7", 0.8)
tint(15, "far", "#cfe1f8", 0.8)
tint(17, "far", "#d3ecd3", 0.8)
tint(19, "far", "#e3e3e3", 0.8)

for r in range(1, NROW + 1):
    for x in (X_MINUS, X_PLUS, *COLX.values()):
        hole(x, ry(r))
for r in range(1, NROW + 1):
    text(cm, ry(r) + 4.5, str(r), 12, "middle", "#9a9a9a")

# --- row labels, left of the board -----------------------------------------
LBL = BOARD_L - 100
labels = {
    3: ("GND row", "jumper to the − rail; C1, C2"),
    6: ("1.8 V row, both halves", "R1, C1, C2, R2, the stick's V, 1 kΩ"),
    9: ("R2 continues; 1 kΩ to GPIO4", "100 Ω ends here, 10 Ω starts"),
    11: ("R2 continues", "10 Ω, then 10 Ω"),
    13: ("GND row", "R2 ends; jumper to the − rail"),
    15: ("blue S (X) → GPIO0", ""),
    17: ("green S (Y) → GPIO1", ""),
    19: ("switch → GPIO5", "other side of the switch: − rail"),
}
for r, (a, b) in labels.items():
    bold = r == 6
    text(
        LBL,
        ry(r) + (0 if b else 6),
        a,
        17 if bold else 15.5,
        "end",
        "#1b1b1b" if bold else "#444",
        "bold" if bold else "normal",
    )
    if b:
        text(LBL, ry(r) + 18, b, 12.5, "end", "#7a7a7a")
    o(
        f'<line x1="{LBL + 8}" y1="{ry(r)}" x2="{BOARD_L - 66}" y2="{ry(r)}" stroke="#d0d0d0" stroke-width="1.5" stroke-dasharray="3 4"/>'
    )

# --- the stick's plate, at the top -----------------------------------------
o(
    f'<rect x="{BOARD_L - 80}" y="60" width="{BOARD_R - BOARD_L + 110}" height="{STICK_B - 60}" rx="14" fill="#e2f1ea" stroke="#2c7a5b" stroke-width="2"/>'
)
text(BOARD_L - 54, 98, "TMR stick on the wire plate", 24, fill="#1d5b43", weight="bold")
text(
    BOARD_L - 54,
    124,
    "solid-core Ethernet wires and a black pair; white-striped wires are drawn white with stripes",
    13.5,
    fill="#2c7a5b",
)
lane_lbl = [
    (330, "Bl G"),
    (296, "Gr G"),
    (262, "SW"),
    (690, "SW"),
    (730, "Bl V"),
    (770, "Gr V"),
    (810, "Bl S"),
    (850, "Gr S"),
]
for x, s in lane_lbl:
    text(x, STICK_B - 12, s, 11, "middle", "#2c7a5b")


def from_stick(lane_x, hole_x, hole_y, color, stripe=None):
    wire(path([(lane_x, STICK_B), (lane_x, hole_y - 22), (hole_x, hole_y)]), color, stripe, (hole_x, hole_y))


# --- the C3, at the bottom -----------------------------------------------------
o(
    f'<rect x="{BOARD_L - 30}" y="{C3_T}" width="{1170 - BOARD_L + 60}" height="150" rx="14" fill="#ffffff" stroke="#cfcfcf" stroke-width="2"/>'
)
text(BOARD_L + 120, C3_T + 110, "ESP32-C3 Super Mini", 28, fill="#1b1b1b", weight="bold")
text(BOARD_L + 120, C3_T + 134, "pins by name: find each on your board's silkscreen", 13.5, fill="#7a7a7a")
PADS = {"GND": X_MINUS, "3V3": X_PLUS, "GPIO5": 940, "GPIO1": 1000, "GPIO0": 1060, "GPIO4": 1120}
for name, x in PADS.items():
    o(f'<rect x="{x - 11}" y="{C3_T - 11}" width="22" height="22" fill="#c07a1c"/>')
    text(x, C3_T + 40, name, 15, "middle", "#444")

# --- wires and parts, back to front -------------------------------------------
# C3 power up into the bottom of the rails
wire(path([(PADS["GND"], C3_T), (X_MINUS, ry(NROW))]), "grey", end=(X_MINUS, ry(NROW)))
wire(path([(PADS["3V3"], C3_T), (X_PLUS, ry(NROW))]), "red", end=(X_PLUS, ry(NROW)))
# ground jumpers, - rail to rows 3 and 13, arching over the + rail
for r in (3, 13):
    xa = COLX["a"]
    wire(f"M{X_MINUS},{ry(r)} Q{(X_MINUS + xa) / 2},{ry(r) - 40} {xa},{ry(r)}", "grey", end=(xa, ry(r)))
    o(f'<circle cx="{X_MINUS}" cy="{ry(r)}" r="5" fill="{C["grey"]}" stroke="#fff" stroke-width="1.5"/>')
# node link: near row 6 to far row 6, across the gap
wire(f"M{COLX['e']},{ry(6)} Q{cm},{ry(6) - 34} {COLX['f']},{ry(6)}", "yellow", end=(COLX["f"], ry(6)))
o(f'<circle cx="{COLX["e"]}" cy="{ry(6)}" r="5" fill="{C["yellow"]}" stroke="#fff" stroke-width="1.5"/>')
# rail check and signal jumpers, out to the right and down to the C3
for r, pad, color in ((9, "GPIO4", "purple"), (15, "GPIO0", "blue"), (17, "GPIO1", "green"), (19, "GPIO5", "pink")):
    wire(path([(COLX["j"], ry(r)), (PADS[pad], ry(r)), (PADS[pad], C3_T)]), color, end=(COLX["j"], ry(r)))

# parts
resistor(X_PLUS, ry(6), COLX["a"], ry(6), ["brown", "black", "brown", "gold"], "100 Ω")  # R1
# C1 10 uF: b6 to b3, stripe (-) towards the GND row
xb = COLX["b"]
leg(xb, ry(3), xb, ry(6))
o(
    f'<rect x="{xb - 14}" y="{ry(3) + 14}" width="28" height="{P * 3 - 28}" rx="6" fill="#1a5ea8" stroke="#0f3c6e" stroke-width="1.5"/>'
)
o(f'<rect x="{xb - 14}" y="{ry(3) + 14}" width="28" height="22" rx="6" fill="#b9d3f0"/>')
text(xb, ry(3) + 31, "−", 16, "middle", "#0f3c6e", "bold")
# C2 100 nF: c6 to c3
xc = COLX["c"]
leg(xc, ry(3), xc, ry(6))
o(
    f'<rect x="{xc - 13}" y="{(ry(3) + ry(6)) / 2 - 14}" width="26" height="28" rx="12" fill="#f0a63a" stroke="#9a6213" stroke-width="1.5"/>'
)
text(xc, (ry(3) + ry(6)) / 2 + 4.5, "104", 10, "middle", "#5a3500", "bold")
# R2 = 100 + 10 + 10: d6 to d9, c9 to c11, b11 to b13
resistor(COLX["d"], ry(6), COLX["d"], ry(9), ["brown", "black", "brown", "gold"], "100 Ω")
resistor(COLX["c"], ry(9), COLX["c"], ry(11), ["brown", "black", "black", "gold"], "10 Ω")
resistor(COLX["b"], ry(11), COLX["b"], ry(13), ["brown", "black", "black", "gold"], "10 Ω")
# 1k: i6 to i9
resistor(COLX["i"], ry(6), COLX["i"], ry(9), ["brown", "black", "red", "gold"], "1 kΩ")

# wires from the stick
from_stick(262, X_MINUS, ry(4), "black")  # switch, one side
from_stick(296, X_MINUS, ry(2), "white", "green")  # Gr3 ground
from_stick(330, X_MINUS, ry(1), "white", "blue")  # Bl3 ground
from_stick(690, COLX["f"], ry(19), "black")  # switch, other side
from_stick(730, COLX["g"], ry(6), "orange")  # Bl1 V
from_stick(770, COLX["h"], ry(6), "white", "orange")  # Gr1 V
from_stick(810, COLX["i"], ry(15), "blue")  # Bl2 S
from_stick(850, COLX["i"], ry(17), "green")  # Gr2 S

# part values, beside the parts
text(COLX["a"] - 33, ry(6) - 22, "R1 100 Ω", 12.5, "middle", "#7a5410", "bold", True)
text(COLX["b"] - 24, ry(4) + 26, "C1", 12.5, "end", "#0f3c6e", "bold", True)
text(COLX["b"] - 24, ry(4) + 41, "10 µF", 12.5, "end", "#0f3c6e", "normal", True)
text(COLX["c"] + 18, ry(4) + 12, "C2 100 nF", 12.5, "start", "#7a4a0a", "bold", True)
text(COLX["d"] + 20, ry(7) + 26, "100 Ω", 12.5, "start", "#7a5410", "bold", True)
text(COLX["c"] + 20, ry(10) + 4, "10 Ω", 12.5, "start", "#7a5410", "bold", True)
text(COLX["b"] + 20, ry(12) + 4, "10 Ω", 12.5, "start", "#7a5410", "bold", True)
text(COLX["i"] - 20, ry(7) + 26, "1 kΩ", 12.5, "end", "#7a5410", "bold", True)

# --- build order, right -------------------------------------------------------
LX = 1220
text(LX, 300, "Build order", 22, fill="#1b1b1b", weight="bold")
steps = [
    (
        "Step 3: divider (no stick)",
        [
            "C3 3V3 → + rail, GND → − rail",
            "grey jumpers: − rail → rows 3, 13",
            "R1 100 Ω: + rail → row 6",
            "R2: 100 Ω (6 → 9), 10 Ω (9 → 11),",
            "     10 Ω (11 → 13)",
            "C1 10 µF and C2 100 nF: row 6 → 3,",
            "     C1's stripe (−) to row 3",
            "yellow: row 6 across the gap",
            "Meter row 6: about 1.80 V",
        ],
    ),
    ("Step 4: rail check", ["1 kΩ: far row 6 → 9", "purple: row 9 → GPIO4"]),
    ("Step 5: stick power", ["orange, white-orange → far row 6", "white-blue, white-green → − rail"]),
    ("Step 6: signals", ["blue → row 15, jumper → GPIO0", "green → row 17, jumper → GPIO1"]),
    ("Step 7: push button", ["black → − rail; black → row 19,", "     pink jumper → GPIO5"]),
]
y = 336
for head, lines in steps:
    text(LX, y, head, 15.5, fill="#1b1b1b", weight="bold")
    y += 22
    for line in lines:
        text(LX, y, line.replace("     ", "\u2003"), 13.5, fill="#444")
        y += 19
    y += 12
for line in ["Wire with USB unplugged.", "Row 6 never touches the + rail."]:
    text(LX, y, line, 14, fill="#c0392b", weight="bold")
    y += 20

o("</svg>")
OUT = Path(__file__).resolve().parent.parent / "docs/images/tmr-first-rig-breadboard-real.svg"
OUT.write_text("\n".join(out) + "\n")
print(f"wrote {OUT}")

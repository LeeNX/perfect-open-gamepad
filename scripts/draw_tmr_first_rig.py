#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later
# ruff: noqa: E501  (long SVG strings read better on one line)

"""Draw the TMR stick's first rig on a breadboard (docs/tmr-stick-bench.md).

Run from the repo root:

    python3 scripts/draw_tmr_first_rig.py

It writes docs/images/tmr-first-rig-breadboard.svg.
"""

from pathlib import Path

W, H = 1540, 930
P = 30  # hole pitch, px


def cx(c):
    return 120 + P * c


ROW = dict(a=300, b=330, c=360, d=390, e=420, f=470, g=500, h=530, i=560, j=590)
RAIL_P, RAIL_N = 230, 258  # top rails: + (3V3), - (GND)
BRAIL1, BRAIL2 = 632, 660  # bottom rails, unused
NCOL = 28

out = []
o = out.append

COL = {
    "red": "#d63031",
    "black": "#222222",
    "yellow": "#f1c40f",
    "purple": "#8e44ad",
    "orange": "#e67e22",
    "blue": "#2f6fdb",
    "green": "#27ae60",
    "grey": "#7f8c8d",
}
BAND = {"brown": "#7b4a12", "black": "#111", "red": "#d63031", "gold": "#c9a227"}


def hole(x, y):
    o(f'<rect x="{x - 4}" y="{y - 4}" width="8" height="8" rx="1.5" fill="#3a3a3a"/>')


def dot(x, y, color):
    o(f'<circle cx="{x}" cy="{y}" r="5.5" fill="{color}" stroke="#fff" stroke-width="1.5"/>')


def wire(points, color, striped=False, end_dots=True, path=None):
    d = path or "M" + " L".join(f"{x},{y}" for x, y in points)
    o(f'<path d="{d}" fill="none" stroke="#fff" stroke-width="10" stroke-linecap="round" stroke-linejoin="round"/>')
    o(
        f'<path d="{d}" fill="none" stroke="{COL[color]}" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"/>'
    )
    if striped:
        o(f'<path d="{d}" fill="none" stroke="#fff" stroke-width="5" stroke-dasharray="7 7" stroke-linejoin="round"/>')
    if end_dots and points:
        dot(*points[-1], COL[color])


def resistor(x1, y1, x2, y2, bands, label=None, lpos=None):
    o(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#9aa0a6" stroke-width="3"/>')
    for x, y in ((x1, y1), (x2, y2)):
        o(f'<circle cx="{x}" cy="{y}" r="4" fill="#9aa0a6"/>')
    mx, my = (x1 + x2) / 2, (y1 + y2) / 2
    horiz = abs(x2 - x1) >= abs(y2 - y1)
    L, T = 46, 16
    if horiz:
        o(
            f'<rect x="{mx - L / 2}" y="{my - T / 2}" width="{L}" height="{T}" rx="7" fill="#e9d3a6" stroke="#8a6d3b" stroke-width="1.5"/>'
        )
        for i, b in enumerate(bands):
            bx = mx - L / 2 + 9 + i * 8 + (6 if i == 3 else 0)
            o(f'<rect x="{bx}" y="{my - T / 2 + 1}" width="4" height="{T - 2}" fill="{BAND[b]}"/>')
    else:
        L = min(L, abs(y2 - y1) - 6)
        o(
            f'<rect x="{mx - T / 2}" y="{my - L / 2}" width="{T}" height="{L}" rx="7" fill="#e9d3a6" stroke="#8a6d3b" stroke-width="1.5"/>'
        )
        step = (L - 10) / 4
        for i, b in enumerate(bands):
            by = my - L / 2 + 4 + i * step + (2 if i == 3 else 0)
            o(f'<rect x="{mx - T / 2 + 1}" y="{by}" width="{T - 2}" height="3.5" fill="{BAND[b]}"/>')


def callout(n, x, y):
    o(f'<circle cx="{x}" cy="{y}" r="11" fill="#222" stroke="#fff" stroke-width="2"/>')
    o(f'<text x="{x}" y="{y + 4.5}" font-size="13" font-weight="bold" text-anchor="middle" fill="#fff">{n}</text>')


def text(x, y, s, size=13, anchor="start", fill="#222", weight="normal"):
    o(
        f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" fill="{fill}" font-weight="{weight}">{s}</text>'
    )


o(
    f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" font-family="Helvetica, Arial, sans-serif" font-size="14">'
)
o(
    "<title>TMR stick first rig on a breadboard: ESP32-C3, 1.8 V divider with capacitors, rail check on GPIO4, "
    "X and Y on GPIO0 and GPIO1, push button on GPIO5</title>"
)
o(f'<rect width="{W}" height="{H}" fill="#ffffff"/>')
text(W / 2, 30, "TMR stick first rig: breadboard layout", 20, "middle", weight="bold")

# --- breadboard ---------------------------------------------------------
o(
    f'<rect x="108" y="200" width="{cx(NCOL) + 40 - 108}" height="484" rx="10" fill="#f4f1ea" stroke="#c9c2b0" stroke-width="2"/>'
)
o(f'<rect x="108" y="438" width="{cx(NCOL) + 40 - 108}" height="14" fill="#e4ded0"/>')


# strip highlights
def strip(c, top, color, op=0.35):
    y0, y1 = (ROW["a"], ROW["e"]) if top else (ROW["f"], ROW["j"])
    o(f'<rect x="{cx(c) - 12}" y="{y0 - 13}" width="24" height="{y1 - y0 + 26}" rx="5" fill="{color}" opacity="{op}"/>')


strip(3, True, COL["red"], 0.2)
strip(7, True, COL["yellow"], 0.55)
strip(9, True, COL["yellow"], 0.55)
strip(9, False, COL["purple"], 0.22)
strip(20, False, COL["blue"], 0.2)
strip(23, False, COL["green"], 0.2)
strip(26, False, COL["grey"], 0.25)

# rails
for y, col in (
    (RAIL_P - 14, COL["red"]),
    (RAIL_N + 14, COL["blue"]),
    (BRAIL1 - 14, "#bbb"),
    (BRAIL2 + 14, "#bbb"),
):
    o(f'<line x1="125" y1="{y}" x2="{cx(NCOL) + 25}" y2="{y}" stroke="{col}" stroke-width="2.5"/>')
for c in range(1, NCOL + 1):
    for y in (RAIL_P, RAIL_N, BRAIL1, BRAIL2):
        hole(cx(c), y)
    for r in "abcdefghij":
        hole(cx(c), ROW[r])
for c in (1, 5, 10, 15, 20, 25):
    text(cx(c), 293 - 2 - 8, str(c), 10, "middle", "#777")
    text(cx(c), 615, str(c), 10, "middle", "#777")
for r in "abcdefghij":
    text(127, ROW[r] + 4, r, 10, "middle", "#777")
text(cx(NCOL) + 50, RAIL_P + 5, "+ rail: 3V3", 13, fill=COL["red"], weight="bold")
text(cx(NCOL) + 50, RAIL_N + 5, "− rail: GND", 13, fill=COL["blue"], weight="bold")
text(cx(NCOL) + 50, (BRAIL1 + BRAIL2) / 2 + 5, "not used", 12, fill="#888")
text(cx(8), 449, "1.8 V", 11, "middle", "#8a6d00", "bold")

# --- C3 -------------------------------------------------------------------
C3Y = 770
o(f'<rect x="150" y="{C3Y}" width="820" height="110" rx="10" fill="#1f4e3d" stroke="#123026" stroke-width="2"/>')
o(f'<rect x="118" y="{C3Y + 35}" width="40" height="40" rx="5" fill="#b8b8b8" stroke="#777"/>')
text(112, C3Y + 56, "USB-C", 11, "end", "#444")
text(560, C3Y + 72, "ESP32-C3 Super Mini", 17, "middle", "#fff", "bold")
text(560, C3Y + 93, "pins drawn by name, not position: find each on the board's silkscreen", 12, "middle", "#cfe8dc")
PINS = {"3V3": 190, "GND": 245, "GPIO4": cx(9) + 15, "GPIO0": cx(20) + 15, "GPIO1": cx(23) + 15, "GPIO5": cx(26) + 15}
for name, x in PINS.items():
    o(f'<circle cx="{x}" cy="{C3Y}" r="6" fill="#e8c547" stroke="#7a6512"/>')
    text(x, C3Y + 24, name, 12, "middle", "#fff", "bold")

# --- wires and parts, back to front --------------------------------------
# C3 power to the rails, round the left of the board
wire([(PINS["3V3"], C3Y), (PINS["3V3"], 745), (72, 745), (72, RAIL_P), (cx(1), RAIL_P)], "red")
wire([(PINS["GND"], C3Y), (PINS["GND"], 722), (92, 722), (92, RAIL_N), (cx(2), RAIL_N)], "black")
# + rail to strip 3, hopping over the - rail
x3 = cx(3)
wire(
    [(x3, RAIL_P), (x3, ROW["a"])],
    "red",
    path=f"M{x3},{RAIL_P} C{x3 - 34},{RAIL_P + 10} {x3 - 34},{ROW['a'] - 10} {x3},{ROW['a']}",
)
dot(x3, RAIL_P, COL["red"])
# R1 100: b3 -> b7
resistor(x3, ROW["b"], cx(7), ROW["b"], ["brown", "black", "brown", "gold"])
# yellow link c7 -> c9
x7, x9 = cx(7), cx(9)
wire(
    [(x7, ROW["c"]), (x9, ROW["c"])],
    "yellow",
    path=f"M{x7},{ROW['c']} Q{(x7 + x9) / 2},{ROW['c'] - 26} {x9},{ROW['c']}",
)
dot(x7, ROW["c"], COL["yellow"])
# R2: 100 b9 -> b13, 10 c13 -> c16, 10 a16 -> - rail
resistor(x9, ROW["b"], cx(13), ROW["b"], ["brown", "black", "brown", "gold"])
resistor(cx(13), ROW["c"], cx(16), ROW["c"], ["brown", "black", "black", "gold"])
resistor(cx(16), ROW["a"], cx(16), RAIL_N, ["brown", "black", "black", "gold"])
# C1 10 uF electrolytic a7 / - rail
yc = (ROW["a"] + RAIL_N) / 2
o(f'<line x1="{x7}" y1="{ROW["a"]}" x2="{x7}" y2="{RAIL_N}" stroke="#9aa0a6" stroke-width="3"/>')
o(f'<circle cx="{x7}" cy="{yc}" r="14" fill="#1d3f8f" stroke="#0e2357" stroke-width="1.5"/>')
o(f'<path d="M{x7 - 12},{yc - 7} A14,14 0 0 1 {x7 + 12},{yc - 7} Z" fill="#cfd6e6"/>')
text(x7, yc - 6, "−", 11, "middle", "#0e2357", "bold")
# C2 100 nF ceramic a9 / - rail
o(f'<line x1="{x9}" y1="{ROW["a"]}" x2="{x9}" y2="{RAIL_N}" stroke="#9aa0a6" stroke-width="3"/>')
o(f'<ellipse cx="{x9}" cy="{yc}" rx="12" ry="9" fill="#e0a43a" stroke="#9a6b12" stroke-width="1.5"/>')
text(x9, yc + 3.5, "104", 8, "middle", "#5a3d00", "bold")
# 1k across the channel e9 -> f9, purple jumper j9 -> GPIO4
resistor(x9, ROW["e"], x9, ROW["f"], ["brown", "black", "red", "gold"])
wire([(x9, ROW["j"]), (x9 + 15, ROW["j"] + 15), (x9 + 15, C3Y)], "purple", end_dots=False)
dot(x9, ROW["j"], COL["purple"])
# signal jumpers to the C3
for c, color in ((20, "blue"), (23, "green"), (26, "grey")):
    x = cx(c)
    wire([(x, ROW["j"]), (x + 15, ROW["j"] + 15), (x + 15, C3Y)], color, end_dots=False)
    dot(x, ROW["j"], COL[color])

# --- the stick -----------------------------------------------------------
SY0, SY1 = 52, 158
o(
    f'<rect x="320" y="{SY0}" width="620" height="{SY1 - SY0}" rx="10" fill="#efeae0" stroke="#8b8270" stroke-width="2"/>'
)
o(f'<circle cx="560" cy="{(SY0 + SY1) / 2}" r="30" fill="#555" stroke="#333" stroke-width="2"/>')
o(f'<circle cx="560" cy="{(SY0 + SY1) / 2}" r="12" fill="#888"/>')
text(630, SY0 + 30, "TMR stick on the wire plate", 15, weight="bold")
text(630, SY0 + 50, "wires: Ethernet pairs + a black pair", 12, fill="#555")
text(630, SY0 + 68, "(colours as in the wire table)", 12, fill="#555")
text(375, SY1 - 10, "blue + green sensor V", 11, "middle", "#555")
text(735, SY1 - 10, "blue sensor", 11, "middle", "#555")
text(810, SY1 - 10, "green", 11, "middle", "#555")
text(900, SY1 - 10, "switch", 11, "middle", "#555")


def stick_wire(target_x, target_y, color, striped=False):
    ex = target_x + 15
    pts = [(ex, SY1), (ex, target_y - 15), (target_x, target_y)]
    wire(pts, color, striped)


stick_wire(cx(7), ROW["d"], "orange")  # Bl1 V
stick_wire(cx(9), ROW["d"], "orange", striped=True)  # Gr1 V
stick_wire(cx(18), RAIL_N, "blue", striped=True)  # Bl3 G
stick_wire(cx(20), ROW["f"], "blue")  # Bl2 S
stick_wire(cx(22), RAIL_N, "green", striped=True)  # Gr3 G
stick_wire(cx(23), ROW["f"], "green")  # Gr2 S
stick_wire(cx(25), RAIL_N, "black")  # switch, one side
stick_wire(cx(26), ROW["f"], "black")  # switch, other side

# --- callouts ----------------------------------------------------------
callout(1, 60, 480)
callout(2, cx(3) - 40, 276)
callout(3, cx(5), ROW["b"] - 22)
callout(4, cx(14) + 15, ROW["b"] + 15)
callout(5, cx(7) - 30, 270)
callout(6, cx(9) + 30, 270)
callout(7, cx(9) + 30, 445)
callout(8, cx(9) - 30, 200 - 18 + 10)
callout(9, cx(20) + 2, 200 - 8)
callout(10, cx(24) + 0, ROW["h"])

# --- legend -----------------------------------------------------------
LX = 1190
o(f'<rect x="{LX - 20}" y="60" width="{W - LX}" height="820" rx="10" fill="#fafafa" stroke="#ddd"/>')
legend = [
    ("Step 3: the divider, no stick", None),
    (1, "C3 3V3 → + rail (red), GND → − rail (black)"),
    (2, "+ rail → strip 3 (red jumper)"),
    (3, "R1 100 Ω, strip 3 → strip 7"),
    (4, "R2 = 120 Ω, built as 100 Ω (9 → 13),|10 Ω (13 → 16), 10 Ω (16 → − rail)"),
    (5, "C1 10 µF, strip 7 → − rail,|stripe (−) to the rail"),
    (6, "C2 100 nF (“104”), strip 9 → − rail"),
    ("", "Yellow link: strips 7 and 9 are both|the 1.8 V point. Meter it here."),
    ("Step 4: rail check", None),
    (7, "1 kΩ, strip 9 across the gap to the|bottom strip 9, then purple → GPIO4"),
    ("Step 5: stick power", None),
    (8, "orange (blue V) → strip 7,|white-orange (green V) → strip 9"),
    (9, "white-blue and white-green (G) → − rail"),
    ("Step 6: signals", None),
    ("", "blue (S) → bottom strip 20 → GPIO0|green (S) → bottom strip 23 → GPIO1"),
    ("Step 7: push button", None),
    (10, "black pair: one → − rail,|the other → bottom strip 26 → GPIO5"),
]
y = 92
for n, s in legend:
    if s is None:
        text(LX - 4, y, n, 14, weight="bold")
        y += 24
        continue
    if n != "":
        callout(n, LX + 6, y - 4)
    for k, line in enumerate(s.split("|")):
        text(LX + 26, y + k * 17, line, 12.5)
    y += 17 * len(s.split("|")) + 12
y += 6
for line in [
    "Bands (4-band): 100 Ω brown-black-brown,",
    "10 Ω brown-black-black, 1 kΩ brown-black-red.",
    "Measure every resistor anyway.",
    "",
    "Yellow strips: 1.8 V. Never connect",
    "them to the + rail.",
    "Wire with USB unplugged.",
]:
    text(LX - 4, y, line, 12, fill="#444")
    y += 17

o("</svg>")
OUT = Path(__file__).resolve().parent.parent / "docs/images/tmr-first-rig-breadboard.svg"
OUT.write_text("\n".join(out) + "\n")
print(f"wrote {OUT}")

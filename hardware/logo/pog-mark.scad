// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: CERN-OHL-S-2.0
//
// The POG mark in 2D, for engraving: the open pad, the radar above its
// opening, and the orbit behind it, in one colour. It's drawn from the same
// numbers as docs/logo/pog-mark.svg, with the orbit's line heavier so that it
// still prints when engraved (as on the "engraved" sample on the logo board).
//
//   use <../logo/pog-mark.scad>
//   linear_extrude(0.6) pog_mark(24);   // 24 mm wide, centred on the origin
//
// Rendered on its own, it shows the mark 24 mm wide.

// Drawn in the SVG's units (y down), then turned the right way up and scaled.
pog_mark_extent = [-6.2, -2.8, 70.2, 58.2]; // x0, y0, x1, y1, line widths included

pog_mark(24);

module pog_mark(width, orbit = true) {
  e = pog_mark_extent;
  s = width / (e[2] - e[0]);
  scale([s, -s]) translate([-(e[0] + e[2]) / 2, -(e[1] + e[3]) / 2]) pog_mark_svg_units(orbit);
}

function pog_bez(p0, p1, p2, p3, n = 12) =
  [for (i = [0 : n]) let(t = i / n)
    pow(1 - t, 3) * p0 + 3 * pow(1 - t, 2) * t * p1 + 3 * (1 - t) * t * t * p2 + pow(t, 3) * p3];

// The pad's outline, from the opening's left end round to its right end:
// M26 16H18C10 16 6 22 5 32L3 44C2 50 6 54 11 52L20 44H44L53 52
// C58 54 62 50 61 44L59 32C58 22 54 16 46 16H38
pog_pad_pts = concat(
  [[26, 16]], pog_bez([18, 16], [10, 16], [6, 22], [5, 32]),
  pog_bez([3, 44], [2, 50], [6, 54], [11, 52]), [[20, 44], [44, 44]],
  pog_bez([53, 52], [58, 54], [62, 50], [61, 44]),
  pog_bez([59, 32], [58, 22], [54, 16], [46, 16]), [[38, 16]]);

// A line through the points, with round ends and corners.
module pog_stroke(pts, w) {
  for (i = [0 : len(pts) - 2]) hull() {
    translate(pts[i]) circle(d = w, $fn = 24);
    translate(pts[i + 1]) circle(d = w, $fn = 24);
  }
}

module pog_mark_svg_units(orbit) {
  // pad, stick and the four buttons
  pog_stroke(pog_pad_pts, 4.5);
  difference() {
    translate([20, 30]) circle(r = 7, $fn = 48);
    translate([20, 30]) circle(r = 3, $fn = 48);
  }
  for (p = [[44, 24.5], [50, 31], [44, 37.5], [38, 31]]) translate(p) circle(r = 2.8, $fn = 32);
  // radar: three arcs above the opening
  for (r = [4.5, 8.5, 12.5])
    pog_stroke([for (a = [225 : 90 / 16 : 315]) [32, 12] + r * [cos(a), sin(a)]], 3.5);
  if (orbit) {
    // the orbit, only where it's clear of the pad
    difference() {
      translate([32, 37]) rotate(-15) difference() {
        offset(r = 1.5) scale([38, 18]) circle(1, $fn = 120);
        offset(r = -1.5) scale([38, 18]) circle(1, $fn = 120);
      }
      offset(r = 5) polygon(pog_pad_pts);
    }
    for (p = [[61.45, 19.8], [23.8, 56.7]]) translate(p) circle(r = 2.8, $fn = 32);
  }
}

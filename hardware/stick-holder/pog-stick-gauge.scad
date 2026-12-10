// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: CERN-OHL-S-2.0
//
// Perfect Open Gamepad (POG): stick gauge, a first test print towards a
// holder for the Xbox-style TMR replacement stick (K-SILVER marked).
//
// The stick's dimensions aren't measured yet, so this print measures them:
//   - two hole grids, 2.54 mm (perfboard) and 2.0 mm pitch: press the stick's
//     pins into each. If every pin drops into the 2.54 grid, the holder can
//     use ordinary perfboard; otherwise mark which holes the pins hit (or
//     photograph it) and the footprint can be read off the grid.
//   - the footprint test (part = "footprint"): a board-thick plate with holes
//     where an original Xbox stick's pins go; see below.
// Calipers on the TMR stick, against the model of the original below:
//   blue sensor's outer face to the opposite side:   18.1 mm (model ~17.7)
//   green sensor's outer face to the switch's side:  20.4 mm (model ~20.6-21.2)
// So the green sensor is the one opposite the switch (row B on the plate),
// and the blue one is row A. Close enough to expect the same footprint.
//
// Flat, no supports. Print with the engraved labels facing up.
//
//   openscad -o pog-stick-gauge.stl pog-stick-gauge.scad
//   openscad -D 'part="footprint"' -o pog-stick-footprint-test.stl pog-stick-gauge.scad

part = "all"; // [all, grids, footprint]

/* [Plate] */
plate_t = 2;     // plate thickness
margin = 4;      // edge margin round each grid
label_d = 0.6;   // engraving depth
label_s = 3.5;   // label text size

/* [Grids] */
hole_d = 1.2;    // pin holes (printed small holes come out undersize)
grid_w = 30;     // area covered by each grid
grid_h = 30;

$fn = 12; // enough for 1.2 mm pin holes, and keeps the render fast

module label(t) {
    linear_extrude(label_d + 0.01)
        text(t, size = label_s, halign = "center", valign = "center");
}

module grid_plate(pitch, name) {
    w = grid_w + 2 * margin;
    h = grid_h + 2 * margin + label_s + 2;
    nx = floor(grid_w / pitch) + 1;
    ny = floor(grid_h / pitch) + 1;
    x0 = (w - (nx - 1) * pitch) / 2;
    y0 = margin + label_s + 2 + (grid_h - (ny - 1) * pitch) / 2;
    difference() {
        // built in 2D and extruded: hundreds of 3D holes take CGAL ages
        linear_extrude(plate_t) difference() {
            square([w, h]);
            for (i = [0 : nx - 1], j = [0 : ny - 1])
                translate([x0 + i * pitch, y0 + j * pitch])
                    circle(d = hole_d);
        }
        translate([w / 2, margin / 2 + label_s / 2 + 0.5, plate_t - label_d])
            label(name);
    }
}

module grids() {
    grid_plate(2.54, "2.54");
    translate([grid_w + 2 * margin + 4, 0, 0]) grid_plate(2.0, "2.0");
}

// Footprint test: a 1.6 mm "board" (PCB thickness) with holes where an
// original Xbox stick's pins and pegs go, taken from the measured model
// "Joystick" by arcsiz (https://www.thingiverse.com/thing:3372106, CC BY).
// Seen from above, stick on top: X right, Y away from you; origin = stick
// axis. If the TMR stick drops in, it has the same footprint, and this plate
// becomes the base of the holder (solder wires to the pins underneath).
// NOT VERIFIED against the TMR stick yet: that's what this print is for.
fp_t = 1.6;
fp_w = 30;
fp_h = 34;
pin_d = 1.0;   // round holes for the thin pins
fp_pins = [
    // axis sensor A, left: 3 pins at 2.5 mm pitch
    [-8.93, -2.5], [-8.93, 0], [-8.93, 2.5],
    // axis sensor B, front
    [-2.5, -8.93], [0, -8.93], [2.5, -8.93],
    // press switch, behind the stick
    [-3.15, 5.6], [3.15, 5.6], [-3.15, 10.4], [3.15, 10.4],
];
fp_legs = [[-6.25, -4.95], [6.25, -4.95], [-6.25, 4.95], [6.25, 4.95]]; // 0.5 x 1.0 tabs
fp_pegs = [ // [x, y, hole d]
    [-3.5, -3.5, 2.3], [3.5, -3.5, 2.3], [-3.5, 3.5, 2.3], [3.5, 3.5, 2.3],
    [0, 0, 2.3], [0, 7.95, 2.8],
];

module footprint() {
    difference() {
        linear_extrude(fp_t) difference() {
            translate([-fp_w / 2, -fp_h / 2 + 1.5]) square([fp_w, fp_h]);
            for (p = fp_pins) translate(p) circle(d = pin_d, $fn = 12);
            for (p = fp_legs) translate(p) square([0.9, 1.5], center = true);
            for (p = fp_pegs) translate([p[0], p[1]]) circle(d = p[2], $fn = 24);
        }
        // "A" and "B" next to the sensor rows, "SW" by the switch
        translate([-12.3, 0, fp_t - label_d]) rotate(90) label("A");  // blue sensor
        translate([0, -12.3, fp_t - label_d]) label("B");  // green sensor
        translate([9, 8, fp_t - label_d]) label("SW");
    }
}

if (part == "grids") grids();
else if (part == "footprint") footprint();
else {
    grids();
    translate([0, -38, 0]) translate([15, 17 - 1.5, 0]) footprint();
}

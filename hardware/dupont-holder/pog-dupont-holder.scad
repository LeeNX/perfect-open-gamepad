// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: CERN-OHL-S-2.0
//
// Perfect Open Gamepad (POG): Dupont gang holder, test model v1.
//
// Holds a row of single Dupont jumper housings side by side, so the row
// plugs onto a 2.54 mm header as one block and a tug on the wires goes into
// the holder, not the pins. Two prints and four M3 screws:
//
//   base  a pocket for the housings, a back wall with one slot per wire,
//         and a wire channel behind it; four M3 heat-set inserts.
//   lid   a flat plate that screws down onto the base. It presses on the
//         housings (friction grip) and, with a rib, on the wires behind the
//         back wall (strain relief).
//
// The housings' front ends stand out past the holder by `proud`, so it
// never stops them seating on the header's plastic spacer. Pushing the row
// on presses the housings back against the back wall.
//
// Dimensions marked MEASURE are typical values, not yet checked. Print
// part = "fit-test" first: three row pockets at different clearances, and
// three insert holes at different diameters.
//
//   openscad -o pog-dupont-holder-base.stl pog-dupont-holder.scad
//   openscad -D 'part="lid"' -o pog-dupont-holder-lid.stl pog-dupont-holder.scad
//   openscad -D 'part="fit-test"' -o pog-dupont-holder-fit-test.stl pog-dupont-holder.scad

part = "base"; // [base, lid, fit-test, preview]

/* [Row] */
n = 6;               // housings in the row
pitch = 2.54;        // header pitch
housing_w = 2.54;    // MEASURE: one housing's width across the row
housing_h = 2.54;    // MEASURE: one housing's height
housing_l = 14;      // MEASURE: one housing's length, front face to where the wire leaves
wire_d = 1.4;        // MEASURE: jumper wire outside diameter

/* [Fit] */
fit = 0.4;           // extra pocket width over the whole row (set from the fit test)
crush = 0.2;         // how far the housings stand above the base: the lid squeezes this
wire_crush = 0.3;    // how far the lid's rib squeezes the wires
proud = 1.0;         // housings stick out this far at the front

/* [Holder] */
backwall_t = 2;      // back wall the housings push against
relief_l = 10;       // wire clamp length behind the back wall
lid_t = 3;
lid_gap = 0.2;       // side clearance round the lid's rib

/* [M3 heat-set inserts] */
// AXK kit, M3*5-4.2: M3, 5 mm long, 4.2 mm outside the knurls (box label).
// The hole is a little under the outside diameter so the knurls melt in.
insert_hole_d = 3.8; // set from the fit test
insert_l = 5;        // insert length
insert_wall = 2;     // plastic round the insert hole
screw_hole_d = 3.4;  // M3 clearance in the lid

$fn = 48;

// ---- derived ----
row_w = (n - 1) * pitch + housing_w;
cw = row_w + fit;                      // pocket and channel width
pocket_d = housing_h - crush;          // pocket depth: housings stand `crush` proud
pocket_l = housing_l - proud;
wire_floor = pocket_d - (housing_h - wire_d) / 2; // depth from top to the wires' underside
insert_depth = insert_l + 0.5;
side = insert_hole_d + 2 * insert_wall;
W = cw + 2 * side;
L = pocket_l + backwall_t + relief_l;
base_h = max(pocket_d + 2, insert_depth + 1.2);
rib_h = crush + (wire_floor - wire_d) + wire_crush; // lid underside down to the wires, plus squeeze
screw_x = cw / 2 + side / 2;
screw_y = [pocket_l / 2, pocket_l + backwall_t + relief_l / 2];

function wire_x(i) = -row_w / 2 + housing_w / 2 + i * pitch;

module screw_points() {
    for (sx = [-1, 1], y = screw_y) translate([sx * screw_x, y, 0]) children();
}

module base() {
    difference() {
        translate([-W / 2, 0, 0]) cube([W, L, base_h]);
        // housing pocket, open at the front
        translate([-cw / 2, -1, base_h - pocket_d]) cube([cw, pocket_l + 1, pocket_d + 1]);
        // one slot per wire through the back wall
        for (i = [0 : n - 1])
            translate([wire_x(i) - (wire_d + 0.15) / 2, pocket_l - 0.01, base_h - wire_floor])
                cube([wire_d + 0.15, backwall_t + 0.02, wire_floor + 1]);
        // wire channel behind the back wall
        translate([-cw / 2, pocket_l + backwall_t, base_h - wire_floor])
            cube([cw, relief_l + 1, wire_floor + 1]);
        // heat-set insert holes from the top
        screw_points() translate([0, 0, base_h - insert_depth]) cylinder(d = insert_hole_d, h = insert_depth + 1);
    }
}

// The lid as fitted: underside at z = 0, rib pointing down.
module lid_fitted() {
    difference() {
        union() {
            translate([-W / 2, 0, 0]) cube([W, L, lid_t]);
            translate([-(cw - 2 * lid_gap) / 2, pocket_l + backwall_t + lid_gap, -rib_h])
                cube([cw - 2 * lid_gap, relief_l - 2 * lid_gap, rib_h + 0.01]);
        }
        screw_points() translate([0, 0, -rib_h - 1]) cylinder(d = screw_hole_d, h = lid_t + rib_h + 2);
    }
}

// Printed flat face down, rib up.
module lid() {
    translate([0, 0, lid_t]) mirror([0, 0, 1]) lid_fitted();
}

module label(t, size = 3) {
    linear_extrude(1) text(t, size = size, halign = "center", valign = "center",
                           font = "Liberation Sans:style=Bold");
}

// Three short row pockets at different clearances, and three insert holes
// at different diameters. Printed the same way up as the base, so it tests
// what the base will get.
module fit_test() {
    fits = [fit - 0.2, fit, fit + 0.2];
    holes = [insert_hole_d - 0.2, insert_hole_d, insert_hole_d + 0.2];
    test_l = 8;
    cell = row_w + fits[2] + 3;
    // row pockets
    difference() {
        translate([0, 0, 0]) cube([3 * cell + 3, test_l + 6, pocket_d + 2]);
        for (k = [0 : 2]) {
            translate([3 + k * cell, -1, 2]) cube([row_w + fits[k], test_l + 1, pocket_d + 1]);
            translate([3 + k * cell + (row_w + fits[k]) / 2, test_l + 3, pocket_d + 2 - 0.6])
                label(str(fits[k]), 2.5);
        }
    }
    // insert holes
    translate([0, test_l + 9, 0]) difference() {
        cube([3 * 12 + 3, 12 + 6, insert_depth + 1.2]);
        for (k = [0 : 2]) {
            translate([3 + 6 + k * 12, 6, 1.2]) cylinder(d = holes[k], h = insert_depth + 1);
            translate([3 + 6 + k * 12, 14.5, insert_depth + 1.2 - 0.6]) label(str(holes[k]), 2.5);
        }
    }
}

// Assembled, lid lifted, with stand-in housings and wires.
module preview() {
    color("lightgrey") base();
    color("orange", 0.8) translate([0, 0, base_h + crush + 6]) lid_fitted();
    for (i = [0 : n - 1]) {
        color("black") translate([wire_x(i) - housing_w / 2, -proud, base_h - pocket_d])
            cube([housing_w, housing_l, housing_h]);
        color(["red", "black", "yellow", "green", "blue", "white"][i % 6])
            translate([wire_x(i), housing_l - proud, base_h - pocket_d + housing_h / 2])
                rotate([-90, 0, 0]) cylinder(d = wire_d, h = L - pocket_l + 15);
    }
}

if (part == "base") base();
else if (part == "lid") lid();
else if (part == "fit-test") fit_test();
else if (part == "preview") preview();

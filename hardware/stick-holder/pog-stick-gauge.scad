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
//   openscad -D 'part="solder-test"' -o pog-stick-solder-test.stl pog-stick-gauge.scad
//   openscad -D 'part="shell"' -o pog-stick-shell.stl pog-stick-gauge.scad
//   openscad -D 'part="socket-plate"' -o pog-stick-socket-plate.stl pog-stick-gauge.scad
//   openscad -D 'part="socket-bores"' -o pog-stick-socket-bores.stl pog-stick-gauge.scad

part = "all"; // [all, grids, footprint, solder-test, socket-plate, socket-bores, shell, shell-preview]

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
pin_d = 1.4;   // round holes for the thin pins: 1.0 printed too tight (0.15 mm layers)
fp_pins = [
    // axis sensor A, left: 3 pins at 2.5 mm pitch
    [-8.93, -2.5], [-8.93, 0], [-8.93, 2.5],
    // axis sensor B, front
    [-2.5, -8.93], [0, -8.93], [2.5, -8.93],
    // press switch, behind the stick
    [-3.15, 5.6], [3.15, 5.6], [-3.15, 10.4], [3.15, 10.4],
];
fp_legs = [[-6.25, -4.95], [6.25, -4.95], [-6.25, 4.95], [6.25, 4.95]]; // 0.5 x 1.0 tabs
leg_hole = [1.2, 1.8]; // was 0.9 x 1.5, too tight
fp_pegs = [ // [x, y, hole d]
    [-3.5, -3.5, 2.3], [3.5, -3.5, 2.3], [-3.5, 3.5, 2.3], [3.5, 3.5, 2.3],
    [0, 0, 2.3], [0, 7.95, 2.8],
];

module footprint() {
    difference() {
        linear_extrude(fp_t) difference() {
            translate([-fp_w / 2, -fp_h / 2 + 1.5]) square([fp_w, fp_h]);
            for (p = fp_pins) translate(p) circle(d = pin_d, $fn = 12);
            for (p = fp_legs) translate(p) square(leg_hole, center = true);
            for (p = fp_pegs) translate([p[0], p[1]]) circle(d = p[2], $fn = 24);
        }
        // "A" and "B" next to the sensor rows, "SW" by the switch
        translate([-12.3, 0, fp_t - label_d]) rotate(90) label("A");  // blue sensor
        translate([0, -12.3, fp_t - label_d]) label("B");  // green sensor
        translate([9, 8, fp_t - label_d]) label("SW");
    }
}

// Solder test: the footprint plate made thicker, with a groove in the
// underside from each pin to the nearest edge, and a pocket round each pin.
// Lay a wire in a groove, solder it to the pin inside the plate, and the
// joint stays recessed. The pins stand about 3.6 mm below the body (model),
// so they cross the solid top layer, the groove, and just poke out of the
// bottom. Printed as it is: the grooves face the bed and their roofs bridge.
st_t = 3.0;          // plate thickness
groove_d = 1.6;      // groove depth, from the underside
groove_w = 1.4;      // fits 26-30 AWG wire
pocket_d = 1.8;      // solder pocket round each pin
st_routes = [        // from each pin to beyond the plate's edge
    // sensor A: out to the left
    for (y = [-2.5, 0, 2.5]) [[-8.93, y], [-20, y]],
    // sensor B: out to the front
    for (x = [-2.5, 0, 2.5]) [[x, -8.93], [x, -20]],
    // switch, back pins: straight out to the sides
    for (s = [-1, 1]) [[s * 3.15, 10.4], [s * 20, 10.4]],
    // switch, front pins: angled clear of the frame legs, then to the sides
    for (s = [-1, 1]) [[s * 3.15, 5.6], [s * 5.2, 7.6], [s * 20, 7.6]],
];

module st_groove(r) {
    for (i = [0 : len(r) - 2])
        hull() {
            translate(r[i]) circle(d = groove_w, $fn = 16);
            translate(r[i + 1]) circle(d = groove_w, $fn = 16);
        }
    translate(r[0]) circle(d = pocket_d, $fn = 24);
}

module solder_test() {
    difference() {
        linear_extrude(st_t) difference() {
            translate([-fp_w / 2, -fp_h / 2 + 1.5]) square([fp_w, fp_h]);
            for (p = fp_pins) translate(p) circle(d = pin_d, $fn = 12);
            for (p = fp_legs) translate(p) square(leg_hole, center = true);
            for (p = fp_pegs) translate([p[0], p[1]]) circle(d = p[2], $fn = 24);
        }
        translate([0, 0, -0.01]) linear_extrude(groove_d + 0.01)
            for (r = st_routes) st_groove(r);
        translate([-12.3, 0, st_t - label_d]) rotate(90) label("A");  // blue sensor
        translate([0, -12.3, st_t - label_d]) label("B");  // green sensor
        translate([9, 14, st_t - label_d]) label("SW");
    }
}

// Socket plate: the footprint with tubular pin sleeves (Mill-Max style, as
// in the CYD keypad case) pressed in from above, so the stick plugs in and
// out and nothing is soldered to it. Sleeve: body 1.45, flange 2.00 x 0.20,
// 4.00 long, claw for 0.64-0.9 pins. The stick's pins are flat tabs (about
// 0.25 x 0.65, NOT MEASURED): check they grip. The bore is the one that was
// a snug press fit in the CYD case on the same printer. Sensor pins are only
// 2.5 apart, so each sensor row shares one counterbore slot for the flanges,
// leaving 0.7 of plastic between bores. The plate is as thick as the solder
// test, so it fits the same shell; the sleeves' tails stand 1.2 below it:
// solder the wires there, with the sleeves already pressed in.
sk_t = st_t;          // 3.0: same as the solder test, fits the shell
sk_bore = 1.8;        // sleeve bore (CYD case: 1.8 snug, 1.6 too tight)
sk_cbore_d = 2.4;     // flange counterbore: bore + 0.6
sk_cbore_h = 0.4;
sk_rows = [           // the sensor rows: [start, end] of each slot
    [[-8.93, -2.5], [-8.93, 2.5]],
    [[-2.5, -8.93], [2.5, -8.93]],
];

module sk_holes(bore) {
    for (p = fp_pins) translate(p) circle(d = bore, $fn = 16);
}

module sk_cbores() {
    for (r = sk_rows) hull() for (p = r) translate(p) circle(d = sk_cbore_d, $fn = 24);
    for (i = [6 : 9]) translate(fp_pins[i]) circle(d = sk_cbore_d, $fn = 24);
}

module socket_plate() {
    difference() {
        linear_extrude(sk_t) difference() {
            translate([-fp_w / 2, -fp_h / 2 + 1.5]) square([fp_w, fp_h]);
            sk_holes(sk_bore);
            for (p = fp_legs) translate(p) square(leg_hole, center = true);
            for (p = fp_pegs) translate([p[0], p[1]]) circle(d = p[2], $fn = 24);
        }
        translate([0, 0, sk_t - sk_cbore_h]) linear_extrude(sk_cbore_h + 0.01) sk_cbores();
        translate([-12.3, 0, sk_t - label_d]) rotate(90) label("A");  // blue sensor
        translate([0, -12.3, sk_t - label_d]) label("B");  // green sensor
        translate([9, 14, sk_t - label_d]) label("SW");
    }
}

// Socket bore test: three sleeves side by side at the sensors' 2.5 pitch,
// one row per bore size, labelled. Pick the bore that holds a sleeve
// without cracking the thin wall between neighbours, then set sk_bore.
sk_test_bores = [1.7, 1.8, 1.9];

module socket_bores() {
    n = len(sk_test_bores);
    difference() {
        linear_extrude(sk_t) difference() {
            square([22, n * 6 + 2]);
            for (i = [0 : n - 1], j = [0 : 2])
                translate([4 + j * 2.5, 4 + i * 6]) circle(d = sk_test_bores[i], $fn = 16);
        }
        for (i = [0 : n - 1]) {
            translate([0, 0, sk_t - sk_cbore_h]) linear_extrude(sk_cbore_h + 0.01)
                hull() for (j = [0, 2]) translate([4 + j * 2.5, 4 + i * 6]) circle(d = sk_cbore_d, $fn = 24);
            translate([16.5, 4 + i * 6, sk_t - label_d]) linear_extrude(label_d + 0.01)
                text(str(sk_test_bores[i]), size = 2.5, halign = "center", valign = "center");
        }
    }
}

// Shell: a cover like a controller's top half, for testing on the desk. The
// stick comes up through the hole in the top. Solder the wires to the
// solder-test plate, then push the plate (stick on top) up into the shell
// from below: it stops against blocks at its corners (clear of the stick's
// body) and small bumps on the walls snap under it. The wires come straight
// down out of the grooves into the space below the plate, and leave through
// the notch in the back edge (the switch end). The flared skirt keeps it
// steady and has M3 holes to screw it down.
// Printed upside down (top on the bed): no supports; the flare is 45 degrees.
// The body height (top of the metal frame above the plate) is from the model
// of the original stick: NOT VERIFIED on this one.
sh_fit = 0.3;        // clearance between the plate and the walls
sh_wall = 2.4;
sh_deck = 2;         // top thickness
sh_hole_d = 22;      // opening for the stick (centred on its axis)
sh_body_h = 10.5;    // stick body: plate top to the top of the metal frame
sh_body_clear = 1;   // space above the frame
sh_wires = 6;        // space under the plate for the wires
sh_stop = 4;         // corner stop blocks, square, above each plate corner
sh_bump = 0.4;       // snap bumps under the plate (0 for none)
sh_flare = 10;       // skirt: how far it flares out, and how tall
sh_notch = [10, 5];  // wire notch in the back edge: width, height
m3_d = 3.4;

module shell() {
    pw = fp_w + 2 * sh_fit;                   // plate pocket
    ph = fp_h + 2 * sh_fit;
    ow = pw + 2 * sh_wall;
    oh = ph + 2 * sh_wall;
    plate_z = sh_wires;                       // plate bottom
    deck_z = plate_z + st_t + sh_body_h + sh_body_clear;  // deck underside
    top = deck_z + sh_deck;
    cy = 1.5;                                 // plate centre (footprint coords)
    difference() {
        union() {
            // walls and deck, around the plate's centre
            translate([-ow / 2, cy - oh / 2, 0]) cube([ow, oh, top]);
            // flared skirt
            hull() {
                translate([-ow / 2 - sh_flare, cy - oh / 2 - sh_flare, 0])
                    cube([ow + 2 * sh_flare, oh + 2 * sh_flare, 0.01]);
                translate([-ow / 2, cy - oh / 2, sh_flare]) cube([ow, oh, 0.01]);
            }
        }
        // inside: from the bottom up to the deck
        difference() {
            translate([-pw / 2, cy - ph / 2, -1]) cube([pw, ph, deck_z + 1]);
            // corner stops above the plate
            for (sx = [-1, 1], sy = [-1, 1])
                translate([sx > 0 ? pw / 2 - sh_stop : -pw / 2,
                           cy + (sy > 0 ? ph / 2 - sh_stop : -ph / 2),
                           plate_z + st_t])
                    cube([sh_stop, sh_stop, deck_z]);
            // snap bumps just under the plate, middle of each wall
            if (sh_bump > 0) for (sx = [-1, 1])
                translate([sx * pw / 2, cy, plate_z - 0.6])
                    rotate([90, 0, 0]) cylinder(r = sh_bump, h = 8, center = true, $fn = 4);
        }
        // opening for the stick
        translate([0, 0, deck_z - 1]) cylinder(d = sh_hole_d, h = sh_deck + 2, $fn = 64);
        // wire notch in the back edge, through wall and skirt
        translate([-sh_notch[0] / 2, cy + ph / 2 - 1, -1])
            cube([sh_notch[0], sh_wall + sh_flare + 2, sh_notch[1] + 1]);
        // M3 holes in the skirt's corners
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx * (ow / 2 + sh_flare / 2), cy + sy * (oh / 2 + sh_flare / 2), -1])
                cylinder(d = m3_d, h = sh_flare + 2, $fn = 24);
    }
}

if (part == "grids") grids();
else if (part == "footprint") footprint();
else if (part == "solder-test") solder_test();
else if (part == "socket-plate") socket_plate();
else if (part == "socket-bores") socket_bores();
else if (part == "shell") // upside down for printing, top on the bed
    translate([0, 0, sh_wires + st_t + sh_body_h + sh_body_clear + sh_deck]) rotate([180, 0, 0]) shell();
else if (part == "shell-preview") {
    shell();
    translate([0, 0, sh_wires]) solder_test();
}
else {
    grids();
    translate([0, -38, 0]) translate([15, 17 - 1.5, 0]) footprint();
}

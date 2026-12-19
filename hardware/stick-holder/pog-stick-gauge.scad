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
//   openscad -D 'part="wire-plate"' -o pog-stick-wire-plate.stl pog-stick-gauge.scad
//   openscad -D 'part="wire-clamp"' -o pog-stick-wire-clamp.stl pog-stick-gauge.scad
//   openscad -D 'part="hole-gauge"' -o pog-stick-hole-gauge.stl pog-stick-gauge.scad

part = "all"; // [all, grids, footprint, wire-plate, hole-gauge, wire-clamp, wire-preview, solder-test, socket-plate, socket-bores, shell, shell-preview]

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

// Wire plate: the footprint plate for measuring the stick without soldering
// to it. Each wire (insulated solid 24 AWG, as in Ethernet cable) runs in a
// groove on the underside to its pin hole and up through it; its bared end
// is bent over into a short groove on top, which keeps it apart from its
// neighbours. Pressing the stick in pushes its pin against the wire in the
// hole, and the body holds the bent end down. The wire clamp (below) then
// screws on underneath and presses the wires into their grooves. First tried
// on the footprint plate, threaded by hand (2026-12-13).
// Labels on top (the stick's side): both sensors' pins by function from
// diode-mode readings, V (supply), S (signal), G (ground), with ground at
// the far end as on an Xbox One S controller (see docs/tmr-stick-bench.md);
// the switch pins 1-4 clockwise from above, 1 = left front.
// The frame legs' holes open into a cone underneath, a pocket for glue or
// solder round each leg's tip, so the stick can be fixed to the plate.
// Thicker than a board, so the deep labels leave plastic over the underside
// grooves; the pins still come through about 0.8 mm. Wider than the
// footprint plate, for the labels; it doesn't fit the shell.
wp_t = 2.4;           // v3: back to v1's 2.4; raised labels need no extra depth
wp_w = 42;           // v3: 42 x 38 (v2 42 x 46): "JOYSTICK SIDE" moved to the right
wp_h = 39;
wp_cy = -0.5;           // plate centre's offset from the axis
wp_pin_d = 1.4;       // as the footprint plate: room for a pin and a bare wire
// Added to the pin holes as drawn: small printed holes come out undersize.
// At 0 (v2), the 1.4 mm holes printed as pinholes in PLA (0.15 mm layers)
// and PETG on a 0.4 mm nozzle (2026-12-19). Print the hole gauge
// (part = "hole-gauge") and set this from the row that takes a pin and a
// bare wire. Above 0.6 the wall between sensor pins (2.5 mm pitch) gets thin.
wp_hole_comp = 0.2;  // hole gauge, 2026-12-19: 1.4 fits but tight, 1.6 better
wp_groove_w = 0.8;    // top: the bent-over bare end (24 AWG, 0.51 mm)
wp_groove_d = 0.4;    // shallower than the wire, so the body clamps it
wp_under_w = 1.2;     // underside: the insulated wire (24 AWG, about 0.9-1.0 mm)
wp_under_d = 1.0;     // as deep as the wire, so the clamp's ridges press it in
// Pin holes: a chamfer at the top guides the pin in, and each hole leans
// outward (its bottom wp_slant further from the stick, along its top groove),
// so a pin going straight down is pushed against the wire. Not tried yet.
wp_chamfer = 0.7;     // extra diameter at the top face (capped below, so neighbours don't merge)
wp_chamfer_d = 0.5;   // chamfer depth
wp_slant = 0.3;
// Labels are raised (v3; engraved ones filled in when printed), all reading
// the same way, and all outside the stick's body so it still sits flat.
wp_text = 2.4;        // pin names
wp_row_text = 2.2;    // row names
wp_side_text = 1.8;   // "JOYSTICK SIDE": fits between the body and the edge
wp_raise = 0.6;       // label height above the top face
wp_body = [[-10.9, -10.9], [8.2, 10.5]];  // the stick's body + 0.5 mm: no labels under it
// Cable-tie slots (v3): two ties (2.5 mm) or a thick paper clip, front to
// back over the stick's frame, to hold it down. Not tried yet.
wp_tie_slot = [3.0, 1.4];
wp_tie_slots = [[-5.5, -11.6], [5.5, -11.6], [-5.5, 11.9], [5.5, 11.9]];
wp_cone = [2.4, 3.0]; // frame legs: the hole's size at the underside, for glue or solder
wp_cone_top = 0.8;    // the leg hole's straight part, under the top face
wp_font = "Liberation Sans:style=Bold";  // thin strokes print as mush at this size
wp_blue_labels = ["V", "S", "G"];    // Bl1 (green-sensor end), Bl2, Bl3
wp_green_labels = ["V", "S", "G"];   // Gr1 (blue-sensor end), Gr2, Gr3: diode mode, 2026-12-13
wp_grooves = [        // [pin, top groove end, label position, label]
    [[-8.93, -2.5], [-12, -2.5], [-14.4, -2.5], wp_blue_labels[0]],
    [[-8.93, 0],    [-12, 0],    [-14.4, 0],    wp_blue_labels[1]],
    [[-8.93, 2.5],  [-12, 2.5],  [-14.4, 2.5],  wp_blue_labels[2]],
    [[-2.5, -8.93], [-2.5, -12], [-2.5, -14.4], wp_green_labels[0]],
    [[0, -8.93],    [0, -12],    [0, -14.4],    wp_green_labels[1]],
    [[2.5, -8.93],  [2.5, -12],  [2.5, -14.4],  wp_green_labels[2]],
    // switch: about as long as the sensors' grooves, past the switch body
    [[-3.15, 5.6],  [-6.6, 7.6], [-12.0, 7.4],  "1"],  // angled clear of the frame leg
    [[-3.15, 10.4], [-7.0, 10.4], [-12.0, 10.4], "2"],
    [[3.15, 10.4],  [7.0, 10.4], [9.8, 10.4],   "3"],
    [[3.15, 5.6],   [6.6, 7.6],  [9.8, 7.4],    "4"],
];
wp_routes = [         // underside: from each pin out past the edge
    for (y = [-2.5, 0, 2.5]) [[-8.93, y], [-wp_w, y]],
    for (x = [-2.5, 0, 2.5]) [[x, -8.93], [x, -wp_h]],
    for (s = [-1, 1]) [[s * 3.15, 10.4], [s * wp_w, 10.4]],
    for (s = [-1, 1]) [[s * 3.15, 5.6], [s * 5.2, 7.6], [s * wp_w, 7.6]],
];
wp_screw_in = 3.5;    // M3 holes for the clamp: in from each edge
wp_screw_d = 3.4;

module wp_text(t, size, h = "center") {
    linear_extrude(wp_raise)
        text(t, size = size, font = wp_font, halign = h, valign = "center");
}

// the labels, raised on the top face, all reading the same way
module wp_labels() {
    translate([0, 0, wp_t - 0.01]) {
        for (g = wp_grooves) translate(g[2]) wp_text(g[3], wp_text);
        translate([-3.6, 15.6]) wp_text("A BLUE", wp_row_text, "right");
        translate([1.2, 15.6]) wp_text("SW", wp_text);
        translate([0, -17.3]) wp_text("B GREEN", wp_row_text);  // under its pin names
        translate([14.6, 1.4]) wp_text("JOYSTICK", wp_side_text);
        translate([14.6, -1.4]) wp_text("SIDE", wp_side_text);
    }
}

// a pin hole: chamfered at the top, leaning outward by wp_slant
module wp_pin_hole(p, out) {
    d = wp_pin_d + wp_hole_comp;
    dir = out / norm(out);
    top = min(d + wp_chamfer, 2.5 - 0.35);
    hull() {
        translate([p[0], p[1], wp_t - 0.01]) cylinder(d = d, h = 0.02, $fn = 24);
        translate([p[0] + dir[0] * wp_slant, p[1] + dir[1] * wp_slant, -0.01]) cylinder(d = d, h = 0.02, $fn = 24);
    }
    translate([p[0], p[1], wp_t - wp_chamfer_d]) cylinder(d1 = d, d2 = top, h = wp_chamfer_d + 0.01, $fn = 24);
}

module wp_outline() {
    translate([-wp_w / 2, wp_cy - wp_h / 2]) square([wp_w, wp_h]);
}

module wp_screw_holes() {
    for (sx = [-1, 1], sy = [-1, 1])
        translate([sx * (wp_w / 2 - wp_screw_in), wp_cy + sy * (wp_h / 2 - wp_screw_in)])
            circle(d = wp_screw_d, $fn = 24);
}

module wp_route_lines(w) {  // the underside routes, w wide, cut to the plate
    intersection() {
        wp_outline();
        for (r = wp_routes) for (i = [0 : len(r) - 2]) hull() {
            translate(r[i]) circle(d = w, $fn = 12);
            translate(r[i + 1]) circle(d = w, $fn = 12);
        }
    }
}

module wire_plate() {
    difference() {
        linear_extrude(wp_t) difference() {
            wp_outline();
            for (p = fp_legs) translate(p) square(leg_hole, center = true);
            // no peg holes: the sticks tried have no pegs (2026-12-14)
            wp_screw_holes();
            for (t = wp_tie_slots) translate(t) square(wp_tie_slot, center = true);
        }
        for (g = wp_grooves) wp_pin_hole(g[0], g[1] - g[0]);
        // underside: a cone round each frame leg, for glue or solder
        for (p = fp_legs) translate(p) hull() {
            translate([0, 0, -0.01]) linear_extrude(0.01) square(wp_cone, center = true);
            translate([0, 0, wp_t - wp_cone_top]) linear_extrude(0.01) square(leg_hole, center = true);
        }
        // underside: a groove for each wire, from the edge to its pin hole
        translate([0, 0, -0.01]) linear_extrude(wp_under_d + 0.01) wp_route_lines(wp_under_w);
        // top: a short groove from each pin hole outward, for the bent end
        translate([0, 0, wp_t - wp_groove_d]) linear_extrude(wp_groove_d + 0.01)
            for (g = wp_grooves) hull() {
                translate(g[0]) circle(d = wp_groove_w, $fn = 12);
                translate(g[1]) circle(d = wp_groove_w, $fn = 12);
            }
    }
    wp_labels();
}

// Hole gauge: rows of three pin holes at the sensors' 2.5 mm pitch, at the
// wire plate's thickness, each row drawn bigger than the last. Push a stick
// pin and a bared 24 AWG wire through each row: the smallest row they go
// through together, snugly, gives wp_hole_comp (its size minus wp_pin_d).
// Labelled with the size as drawn. Flat, labels up, no supports.
hg_sizes = [1.4, 1.6, 1.8, 2.0];
hg_labels = ["1.4", "1.6", "1.8", "2.0"];
hg_row = 5;            // row spacing
hg_w = 24;
module hole_gauge() {
    h = len(hg_sizes) * hg_row + 2;
    difference() {
        linear_extrude(wp_t) difference() {
            square([hg_w, h]);
            for (i = [0 : len(hg_sizes) - 1]) for (j = [-1 : 1])
                translate([16 + j * 2.5, 3.5 + i * hg_row]) circle(d = hg_sizes[i], $fn = 24);
        }
        for (i = [0 : len(hg_sizes) - 1])
            translate([6, 3.5 + i * hg_row, wp_t - 0.6]) linear_extrude(0.61)
                text(hg_labels[i], size = 2.8, font = wp_font, halign = "center", valign = "center");
    }
}

// Wire clamp: screws up under the wire plate (four M3 screws through both
// plates, with nuts). Ridges on its top face line up with the wire plate's
// underside grooves and press each wire into its groove, so moving the stick
// or pulling a wire doesn't disturb the contact in the pin hole. Through-
// holes clear the pin tips (about 1 mm below the wire plate), the frame legs
// (room to bend them under the plate to hold the stick down) and the pegs.
// Printed ridges up.
wc_t = 3;             // thickness, under the ridges
wc_ridge_w = 0.8;     // narrower than the groove (1.2), so it goes in
wc_ridge_h = 0.3;     // in a 1.0 mm groove, leaves 0.7 for a 0.9-1.0 mm wire
wc_pin_clear = 2.2;   // round each pin tip, and the wire turning out of the hole
wc_leg_clear = [3.5, 3.5];
wc_peg_clear = 0.6;   // added to each peg hole

module wc_holes() {
    // sensor rows as one slot each, the switch pins one by one
    for (r = sk_rows) hull() for (p = r) translate(p) circle(d = wc_pin_clear, $fn = 16);
    for (i = [6 : 9]) translate(fp_pins[i]) circle(d = wc_pin_clear, $fn = 16);
    for (p = fp_legs) translate(p) square(wc_leg_clear, center = true);
    for (p = fp_pegs) translate([p[0], p[1]]) circle(d = p[2] + wc_peg_clear, $fn = 24);
    wp_screw_holes();
}

module wire_clamp() {
    linear_extrude(wc_t) difference() { wp_outline(); wc_holes(); }
    translate([0, 0, wc_t - 0.01]) linear_extrude(wc_ridge_h + 0.01)
        difference() { wp_route_lines(wc_ridge_w); wc_holes(); }
}

if (part == "grids") grids();
else if (part == "wire-clamp") wire_clamp();
else if (part == "wire-preview") { // clamp under the wire plate, a gap between
    translate([0, 0, wc_t + wc_ridge_h + 3]) wire_plate();
    wire_clamp();
}
else if (part == "wire-plate") wire_plate();
else if (part == "hole-gauge") hole_gauge();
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

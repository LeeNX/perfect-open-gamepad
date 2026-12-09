// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: CERN-OHL-S-2.0
//
// Perfect Open Gamepad (POG): demo tray, v2.
//
// An open, gamepad-shaped tray that holds the proof-of-concept parts for
// demos and photos, and can be held in two hands: the ESP32-S3 board, the
// "JoyStick" breakout board, four buttons, and a mini breadboard for the I2C
// modules. The 12-LED ring sits on a small holder above the board. Wires run
// underneath, inside a skirt that stands the tray off the desk. The grips are
// kept clear.
//
// The board lies with its antenna end out over the back edge, and its USB
// end towards the player: the USB-C cables plug in over an opening in the
// plate and run underneath, out through the wire exit at the front.
//
// Two parts, no screws, no supports:
//   part = "tray"         the tray, printed upside down (top face on the bed);
//                         every feature on the top is a recess.
//   part = "ring-holder"  the ring's seat on two legs, printed seat down; its
//                         legs plug into two slots in the tray.
// The exports below are already turned for printing.
//
// Many dimensions below are NOT VERIFIED: values marked MEASURE are typical
// values or rough estimates from a photo. Measure your parts, set the values,
// and print part = "fit-test" first (a few small coupons) before the tray.
//
//   openscad -o pog-demo-tray.stl pog-demo-tray.scad
//   openscad -D 'part="ring-holder"' -o pog-demo-tray-ring-holder.stl pog-demo-tray.scad
//   openscad -D 'part="fit-test"' -o pog-demo-tray-fit-test.stl pog-demo-tray.scad

part = "tray"; // [tray, ring-holder, fit-test, preview]

/* [Fit] */
clear = 0.3; // clearance per side for parts dropped into pockets

/* [Tray] */
plate_t = 3;      // top plate thickness
skirt_h = 20;     // overall height, including the plate
skirt_t = 2;      // skirt wall thickness
edge_chamfer = 1; // softens the top edge where hands rest
notch_w = 22;     // wire exits in the skirt
notch_h = 9;

/* [ESP32-S3 board] */
board_size = [27.5, 63];    // MEASURE: PCB width x length, including the module's overhang
board_pocket_d = 1.2;       // the PCB sits this far into the top
board_overhang = 3;         // how far the antenna end sticks out past the back edge
pin_row_pitch = 22.86;      // MEASURE: centre-to-centre of the two header rows
pin_slot_w = 3.4;           // wide enough for Dupont housings to come up from below
pin_slot_margin = [0.5, 5]; // MEASURE: length with no pins at the [USB end, antenna end]
usb_plug_gap = 1.5;         // plate left between the pin slots' ends and the USB opening
usb_opening = [32, 14];     // MEASURE: room for the two USB-C plugs, width x length

/* [Joystick breakout] */
// The "JoyStick" board: a thumbstick on a square PCB, with three right-angle
// 3-pin headers (S-K, S-X, S-Y) along one edge. It goes in from below, headers
// towards the back of the tray, and the stick comes up through the plate.
stick_pos = [-50, 12];      // stick centre on the tray
stick_pcb = [33, 30.5];     // MEASURE: PCB size, along the headers x across them (photo estimate)
stick_pcb_t = 1.6;
// MEASURE: stick centre from PCB centre, seen from above with the headers at
// the back (+y): towards the S-Y end (+x) and away from the headers (-y). Photo estimate.
stick_offset = [5.9, -3.9];
stick_drop = 3;             // PCB top this far below the plate: clears the header plastic
stick_hole_d = 28;          // MEASURE: opening for the stick and the parts beside it
cage_wall = 2;
cage_rail = 1.5;            // ledges along the PCB's sides that it pushes up against

/* [LED ring] */
// The ring sits on a holder over the board's USB end, round the board's own
// RGB LED: a flat seat on two legs that stand either side of the board and
// plug into slots in the tray.
ring_from_usb = 17.5; // ring centre from the board's USB end
ring_id = 35;        // MEASURE: inner diameter (about 35, by the maintainer)
ring_od = 50;        // MEASURE: outer diameter (50, by the maintainer)
ring_clear = 0.5;    // extra room inside the seat's lip; rings vary
ring_lift = 9;       // MEASURE: seat underside above the tray: clears the board's parts and the USB plugs
seat_t = 2;
seat_ledge = 2;      // how far the seat reaches inside the ring
seat_lip = [1.2, 1.2]; // lip round the ring: wall, height
leg_size = [3, 12];  // each leg, x by y
leg_x = 19;          // legs' distance from the ring centre: clear of the board
leg_peg = 2.5;       // how far the legs go into the tray
ring_wire_angle = 210; // where the ring's wires go down (turn the ring so its pads sit here)
ring_wire = [6, 6];

/* [Buttons] */
buttons_pos = [52, 12];
button_spacing = 17;     // centre to each button
button_size = 12;        // MEASURE: 12x12 tactile switch body
button_pocket_d = 2;
button_leg_pitch = 12.5; // MEASURE: leg rows, across the pins

/* [Breadboard] */
bb_pos = [0, -44.5];
bb_size = [47, 35]; // MEASURE: 170-point mini breadboard
bb_pocket_d = 1.5;

/* [Text] */
label_font = "Liberation Sans:style=Bold";
text_d = 0.6;

$fn = 72;
e = 0.01;

// ---------------------------------------------------------------- outline

body_top = 50; // back edge, y

module outline() {
  // Fill the inside corners where the grips meet the body.
  offset(r = -10) offset(r = 10) union() {
    hull() {
      // body
      for (s = [-1, 1]) {
        translate([s * 66, body_top - 14]) circle(14);
        translate([s * 66, -14]) circle(14);
      }
      // chin, round the breadboard
      for (s = [-1, 1]) translate([s * 18, -54]) circle(12);
    }
    // grips, angled down and inwards
    for (s = [-1, 1]) hull() {
      translate([s * 60, -8]) circle(24);
      translate([s * 50, -62]) circle(18);
    }
  }
}

// ---------------------------------------------------------------- tray

// Top (z = 0) down; cutters run from just above the top to depth d.
module pocket(d) {
  translate([0, 0, -d]) linear_extrude(d + 1) children();
}

board_antenna_y = body_top + board_overhang;
board_usb_y = board_antenna_y - board_size[1];
usb_opening_y = board_usb_y - pin_slot_margin[0] - usb_plug_gap; // near edge of the opening
ring_pos = [0, board_usb_y + ring_from_usb];

module board_cuts() {
  translate([0, board_usb_y + board_size[1] / 2]) {
    pocket(board_pocket_d)
      square([board_size[0] + 2 * clear, board_size[1] + 2 * clear], center = true);
    len = board_size[1] - pin_slot_margin[0] - pin_slot_margin[1];
    off = (pin_slot_margin[0] - pin_slot_margin[1]) / 2;
    for (s = [-1, 1])
      translate([s * pin_row_pitch / 2, off]) pocket(plate_t + 1) square([pin_slot_w, len], center = true);
  }
  // USB-C plugs, and their cables down through the plate
  translate([0, usb_opening_y - usb_opening[1] / 2])
    pocket(plate_t + 1) offset(2) square(usb_opening - [4, 4], center = true);
}

// The strip of plate between the pin slots is long and thin: stiffen it with
// a rib down its middle, joined to the back skirt.
board_rib_h = 6;
module board_rib() {
  y0 = usb_opening_y;
  len = body_top - skirt_t / 2 - y0;
  translate([0, y0 + len / 2, -plate_t - board_rib_h / 2 + e])
    cube([2.4, len, board_rib_h], center = true);
}

stick_pcb_centre = stick_pos - stick_offset;

module stick_cuts() {
  // clipped to the PCB inside the rails, so the cage has plate above it all round
  translate(stick_pos) pocket(plate_t + 1) intersection() {
    circle(d = stick_hole_d);
    translate(-stick_offset) square(stick_pcb - [2, 0] * cage_rail, center = true);
  }
}

// Cage under the plate for the breakout PCB, open at the back (+y) for the
// headers and their jumpers. The PCB goes in from below, pushes up against
// two side rails, and a cable tie through the side slots holds it there.
module stick_cage() {
  inner = stick_pcb + [2, 2] * clear;
  h = stick_drop + stick_pcb_t + 4;
  translate([stick_pcb_centre[0], stick_pcb_centre[1], -plate_t]) {
    difference() {
      translate([0, 0, -h]) linear_extrude(h + e) square(inner + [2, 2] * cage_wall, center = true);
      // inside, and the open back wall
      translate([0, cage_wall, -h - 1]) linear_extrude(h + 2) square(inner + [0, 2 * cage_wall + e], center = true);
      // cable tie slots, below the PCB
      translate([0, 0, -h + 1.5]) cube([inner[0] + 2 * cage_wall + 2, 5, 2.5], center = true);
    }
    for (s = [-1, 1])
      translate([s * (inner[0] - cage_rail) / 2, 0, -stick_drop / 2])
        cube([cage_rail, inner[1], stick_drop + e], center = true);
  }
}

ring_wire_pos = ring_pos + (ring_id + ring_od) / 4 * [cos(ring_wire_angle), sin(ring_wire_angle)];

module ring_cuts() {
  // slots for the holder's legs
  for (s = [-1, 1])
    translate(ring_pos + [s * leg_x, 0]) pocket(plate_t + 1) square(leg_size + [2, 2] * clear, center = true);
  // the ring's wires, down beside the board
  translate(ring_wire_pos) pocket(plate_t + 1) offset(1) square(ring_wire - [2, 2], center = true);
}

function button_positions() =
  [for (a = [0, 90, 180, 270]) buttons_pos + button_spacing * [cos(a), sin(a)]];

module button_cuts() {
  for (p = button_positions()) translate(p) {
    pocket(button_pocket_d) square(button_size + 2 * clear, center = true);
    for (s = [-1, 1])
      translate([s * button_leg_pitch / 2, 0])
        pocket(plate_t + 1) square([2, button_size - 2], center = true);
  }
}

module breadboard_cuts() {
  translate(bb_pos) pocket(bb_pocket_d) square(bb_size + [2, 2] * clear, center = true);
  // wire pass-throughs either side
  for (s = [-1, 1])
    translate([bb_pos[0] + s * (bb_size[0] / 2 + 7), bb_pos[1]])
      pocket(plate_t + 1) offset(2.4) square([0.2, 19.2], center = true);
}

module labels() {
  pocket(text_d) {
    translate([-52, -36]) text("POG", size = 12, font = label_font, halign = "center", valign = "center");
    translate([-52, -48]) text("Perfect Open", size = 3.5, font = label_font, halign = "center", valign = "center");
    translate([-52, -53.5]) text("Gamepad", size = 3.5, font = label_font, halign = "center", valign = "center");
    translate([52, -40]) text("demo tray v2", size = 4.2, font = label_font, halign = "center", valign = "center");
  }
}

module plate() {
  // Chamfered top edge, in steps (the outline isn't convex).
  steps = 4;
  for (i = [0 : steps - 1]) {
    z0 = -edge_chamfer * (i + 1) / steps;
    translate([0, 0, z0]) linear_extrude(edge_chamfer / steps + e)
      offset(delta = -edge_chamfer * (steps - 1 - i) / steps) outline();
  }
  translate([0, 0, -plate_t]) linear_extrude(plate_t - edge_chamfer + e) outline();
}

module skirt() {
  translate([0, 0, -skirt_h]) difference() {
    linear_extrude(skirt_h - plate_t + e) difference() {
      outline();
      offset(delta = -skirt_t) outline();
    }
    // wire exits: the chin (USB cables), behind the stick (its headers face
    // that way) and behind the buttons
    translate([0, -66, 0]) notch(0);
    translate([stick_pos[0], body_top, 0]) notch(0);
    translate([buttons_pos[0], body_top, 0]) notch(0);
  }
}

module notch(rot) {
  rotate([0, 0, rot]) rotate([90, 0, 0]) linear_extrude(4 * skirt_t, center = true)
    hull() {
      translate([-notch_w / 2, -1]) square([notch_w, 1]);
      for (s = [-1, 1]) translate([s * (notch_w / 2 - notch_h / 2), notch_h / 2]) circle(d = notch_h);
    }
}

// The tray in use position: top face at z = 0.
module tray() {
  difference() {
    union() {
      plate();
      skirt();
      stick_cage();
      board_rib();
    }
    board_cuts();
    stick_cuts();
    ring_cuts();
    button_cuts();
    breadboard_cuts();
    labels();
  }
}

// ---------------------------------------------------------------- ring holder

// In use position: legs stand on the tray's top (z = 0), pegs in its slots.
module ring_holder() {
  seat_od = ring_od + 2 * ring_clear + 2 * seat_lip[0];
  translate(ring_pos) {
    difference() {
      union() {
        // seat
        translate([0, 0, ring_lift]) linear_extrude(seat_t) circle(d = seat_od);
        // lip round the ring
        translate([0, 0, ring_lift + seat_t - e]) linear_extrude(seat_lip[1] + e) difference() {
          circle(d = seat_od);
          circle(d = ring_od + 2 * ring_clear);
        }
        // legs, and their pegs into the tray
        for (s = [-1, 1]) translate([s * leg_x, 0]) {
          translate([0, 0, 0]) linear_extrude(ring_lift + e) square(leg_size, center = true);
          translate([0, 0, -leg_peg]) linear_extrude(leg_peg + e) square(leg_size - [0.2, 0.2], center = true);
        }
      }
      translate([0, 0, -leg_peg - 1]) linear_extrude(ring_lift + leg_peg + seat_t + seat_lip[1] + 2) {
        circle(d = ring_id - 2 * seat_ledge);
        // the ring's wires
        translate(ring_wire_pos - ring_pos) offset(1) square(ring_wire - [2, 2], center = true);
      }
    }
  }
}

// ---------------------------------------------------------------- fit test

// Small coupons cut from the tray: the stick opening and cage, one button,
// the board's USB end with the header slots and the USB opening, and the
// ring holder's leg slots. Print with the ring holder. About an hour.
module fit_test() {
  intersection() {
    tray();
    union() {
      translate([stick_pcb_centre[0], stick_pcb_centre[1], -30]) linear_extrude(31)
        square(stick_pcb + [10, 10], center = true);
      translate([buttons_pos[0], buttons_pos[1] + button_spacing, -plate_t - 1])
        linear_extrude(plate_t + 2) square(button_size + 8, center = true);
      translate([0, board_usb_y - 4, -plate_t - 1]) linear_extrude(plate_t + 2)
        square([max(board_size[0], usb_opening[0]) + 8, 26], center = true);
      translate([ring_pos[0], ring_pos[1], -plate_t - 1]) linear_extrude(plate_t + 2)
        square([2 * leg_x + leg_size[0] + 8, leg_size[1] + 8], center = true);
    }
  }
}

// ---------------------------------------------------------------- output

if (part == "tray") rotate([180, 0, 0]) tray();
else if (part == "ring-holder")
  // seat down on the bed
  translate([0, 0, ring_lift + seat_t + seat_lip[1]]) rotate([180, 0, 0])
    translate([-ring_pos[0], -ring_pos[1], 0]) ring_holder();
else if (part == "fit-test") rotate([180, 0, 0]) fit_test();
else {
  color("SteelBlue") tray();
  color("DarkOrange") ring_holder();
}

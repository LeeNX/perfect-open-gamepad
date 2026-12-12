// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: CERN-OHL-S-2.0
//
// Perfect Open Gamepad (POG): demo tray, v5.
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
//   part = "ring-holder"  the ring's seat and its two legs, three flat pieces
//                         in one file; the legs plug into slots in the tray
//                         and in the seat.
// The exports below are already turned for printing.
//
// Many dimensions below are NOT VERIFIED: values marked MEASURE are typical
// values or rough estimates from a photo. Measure your parts, set the values,
// and print part = "fit-test" first (a few small coupons) before the tray.
//
//   openscad -o pog-demo-tray.stl pog-demo-tray.scad
//   openscad -D 'part="ring-holder"' -o pog-demo-tray-ring-holder.stl pog-demo-tray.scad
//   openscad -D 'part="fit-test"' -o pog-demo-tray-fit-test.stl pog-demo-tray.scad
//   openscad -D 'part="logo-test"' -o pog-demo-tray-logo-test.stl pog-demo-tray.scad

use <../logo/pog-mark.scad>

part = "tray"; // [tray, ring-holder, fit-test, label-test, logo-test, preview]

/* [Fit] */
clear = 0.3; // clearance per side for parts dropped into pockets

/* [Tray] */
plate_t = 3;      // top plate thickness
// skirt_h, the overall height, follows from the board's well: see below.
skirt_t = 2;      // skirt wall thickness
edge_chamfer = 1; // softens the top edge where hands rest
notch_w = 22;     // wire exits in the skirt
notch_h = 9;

/* [ESP32-S3 board] */
board_size = [27.5, 63];    // MEASURE: PCB width x length, including the module's overhang
// The board sits in a well, deep enough that straight USB-C plugs fit under
// the plate: they go in from below, at the board's USB end, and the cables
// run under the tray to the wire exit at the chin. No adapters. The board
// shows through its opening in the top. A tub under the plate carries the
// well's floor.
board_parts_h = 3.5;        // MEASURE: tallest parts above the PCB's top face (USB-C sockets, module)
board_pcb_t = 1.6;
well_floor_t = 2;
well_wall = 2;
jumper_reach = 17;          // MEASURE: header spacer plus Dupont housing, below the PCB
jumper_bend = 3;            // room for the jumpers' wires to turn before the desk
board_overhang = 3;         // how far the antenna end sticks out past the back edge
pin_row_pitch = 22.86;      // MEASURE: centre-to-centre of the two header rows
pin_slot_w = 4.2;           // Dupont plugs (2.54 mm) pushed on from below, with room for printing
pin_slot_margin = [0, 5];   // MEASURE: length with no pins at the [USB end, antenna end]
usb_plug = [32, 7.5];       // MEASURE: both straight plugs side by side: width, and a plug body's height
usb_plug_clear = 0.5;       // between a plug's body and the plate's underside
usb_socket_z = 1.6;         // MEASURE: socket centre line above the PCB's top face
// Cable ties hold the board down: each goes over the board, down through a
// slot beside each long edge of the well (top to bottom, through the tub's
// side wall), and back across under the well's floor. Kept behind the LED
// ring holder's legs and wire hole; the maintainer tied a v2 tray this way
// through drilled holes (2026-12-12).
board_tie_y = [17, 36];     // slot centres, from the tray's centre (the board's USB end is at -10)
board_tie_slot = [2.5, 4.5]; // across x along the board: room for a 3.6 mm tie

/* [Pin labels] */
// The board's own labels can't be seen once it's in the tray, so its pin
// names are engraved under the well's floor, beside each pin, mirrored to
// read from below where the jumpers plug in. Rows run from the USB end;
// "left" and "right" are as seen from above, USB end towards the player.
// Read from the board's silkscreen in a photo (2026-12-10); the first two on
// the left confirmed by the maintainer. Not checked with a meter.
mcu_pins_left = ["GND", "VCC", "14", "13", "12", "11", "10", "9", "46", "3", "8",
                 "18", "17", "16", "15", "7", "6", "5", "4", "RST", "3V3", "3V3"];
mcu_pins_right = ["GND", "GND", "19", "20", "21", "47", "48", "45", "0", "35", "36",
                  "37", "38", "39", "40", "41", "42", "2", "1", "RX", "TX", "GND"];
pin_pitch = 2.54;
pin1_from_usb = 2.0;  // MEASURE: first pin's centre from the PCB's USB end
pin_label_size = 2.2; // the 2.54 mm pitch leaves no room for bigger
label_d = 0.6;        // engraving depth for all labels

/* [Joystick breakout] */
// The "JoyStick" board: a thumbstick on a square PCB, with three right-angle
// 3-pin headers (S-K, S-X, S-Y) along one edge. It goes in from below, headers
// towards the front, and the stick comes up through the plate.
//
// The breakout's own sizes below are in its frame: x along the header edge,
// towards the S-Y end, and y towards the headers. stick_rot turns that frame
// onto the tray: 180 puts the headers towards the front (-y), so the jumpers
// leave towards the player, and the S-Y end outwards (-x), S-K nearest the
// board. That is how the maintainer turned it in a printed v2 tray
// (2026-12-12), for the wires' sake.
stick_pos = [-50, 12];      // stick centre on the tray, where the v2 tray had it
stick_rot = 180;
stick_pcb = [33, 30.5];     // MEASURE: PCB size, along the headers x across them (photo estimate)
stick_pcb_t = 1.6;
// MEASURE: stick centre from PCB centre, towards the S-Y end and towards the
// headers. From a photo of the breakout in the tray: nearly centred.
stick_offset = [0.9, -1.5];
stick_drop = 3;             // PCB top this far below the plate: clears the header plastic
stick_hole_d = 28;          // MEASURE: opening for the stick and the parts beside it
cage_wall = 2;
cage_rail = 1.5;            // ledges along the PCB's sides that it pushes up against
// The three 3-pin headers along the header edge, from the breakout's
// silkscreen in a photo: from the S-Y end, S-Y, S-X and S-K, each with the
// signal pin (the square pad) nearest the S-Y end, then VCC, then GND.
// Labelled on the plate's underside, past the ends of the jumper plugs,
// under the wires, to read from below.
stick_headers = ["S-Y", "S-X", "S-K"];
stick_pin_names = ["SIG", "VCC", "GND"]; // each header's pins, signal first
stick_label_gap = 13; // from the PCB's header edge to the pin names: past the plugs (about 12 mm)
stick_header_from_sy = [7, 16.5, 26]; // MEASURE: each header's middle pin from the S-Y end (photo estimate)

/* [LED ring] */
// The ring sits on a holder over the board's USB end, round the board's own
// RGB LED: a flat seat on two legs that stand either side of the board and
// plug into slots in the tray.
ring_from_usb = 17.5; // ring centre from the board's USB end
ring_id = 34.8;      // inner diameter, measured with a caliper (2026-12-10)
ring_od = 49.5;      // outer diameter, measured with a caliper (2026-12-10)
ring_clear = 0.75;   // room inside the seat's lip: 0.75 printed snug (2026-12-10)
// Seat underside above the tray. With the board and its plugs sunk below the
// top, nothing under the seat stands above the top, so this is now a matter
// of looks: it could come down to about 2. 9 cleared the plugs on the old,
// raised board, and a holder printed for that still fits.
ring_lift = 9;
seat_t = 2;
seat_ledge = 2;      // how far the seat reaches inside the ring
seat_lip = [1.2, 1.2]; // lip round the ring: wall, height
leg_size = [3, 12];  // each leg, x by y
leg_x = 19;          // legs' distance from the ring centre: clear of the board
leg_peg = 2.5;       // how far the legs go into the tray
// The ring (marked WCMCU-2812B-12) has four solder pads on its back: DI,
// 5V, GND and DO. The seat has a curved slot under the ring's band for them
// and their wires; turn the ring so its pads sit over it.
ring_pad_angle = 225;  // middle of the slot, round the ring centre
ring_pad_arc = 45;     // MEASURE: the slot's length in degrees; the pads span less
// Where the wires go down through the tray: under the slot, clear of the
// board's tub and of the holder's left leg.
ring_wire_angle = 215;
ring_wire_r = 24;
ring_wire = [6, 6];

/* [Buttons] */
buttons_pos = [52, 12];
button_spacing = 17;     // centre to each button
button_size = 12;        // MEASURE: 12x12 tactile switch body
button_pocket_d = 2;
button_leg_pitch = 12.5; // MEASURE: leg rows, across the pins

/* [Breadboard] */
bb_pos = [0, -45.5];
bb_size = [47, 35]; // MEASURE: 170-point mini breadboard
bb_pocket_d = 1.5;

/* [Text] */
label_font = "Liberation Sans:style=Bold";

// the POG mark (hardware/logo/pog-mark.scad), engraved in the right grip
logo = true;
logo_pos = [52, -25];
logo_w = 24; // its lines come out about 0.9 to 1.4 mm wide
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

// The plugs' bodies, centred on the socket centre line, fit under the plate.
usb_socket_top_z = -(plate_t + usb_plug_clear + usb_plug[1] / 2); // socket centre line, from the top
board_top_z = usb_socket_top_z - usb_socket_z;                    // the PCB's top face
well_d = -board_top_z + board_pcb_t; // top of the tray to the PCB's underside
// High enough that the jumpers under the board clear the desk.
skirt_h = max(20, ceil(well_d + jumper_reach + jumper_bend));
board_antenna_y = body_top + board_overhang;
board_usb_y = board_antenna_y - board_size[1];
if (well_d - board_pcb_t - board_parts_h < 0)
  echo("WARNING: the board's parts stand above the top");
ring_pos = [0, board_usb_y + ring_from_usb];

well_size = [board_size[0], board_size[1]] + [2, 2] * clear;
well_centre_y = board_usb_y + board_size[1] / 2;

module board_cuts() {
  translate([0, well_centre_y]) {
    // the well, open through the back skirt where the antenna end overhangs
    pocket(well_d) translate([0, board_overhang + skirt_t]) square(well_size + [0, 2 * (board_overhang + skirt_t)], center = true);
    // pin slots through the floor
    len = board_size[1] - pin_slot_margin[0] - pin_slot_margin[1];
    off = (pin_slot_margin[0] - pin_slot_margin[1]) / 2;
    for (s = [-1, 1])
      translate([s * pin_row_pitch / 2, off]) pocket(well_d + well_floor_t + 1) square([pin_slot_w, len], center = true);
  }
  // cable-tie slots beside the well, from the well's edge outwards
  for (y = board_tie_y, s = [-1, 1])
    translate([s * (well_size[0] + board_tie_slot[0]) / 2, y]) pocket(well_d + well_floor_t + 1)
      square(board_tie_slot, center = true);
  // The tub has no front wall: the plugs go in from below, under the plate in
  // front of the board.
}

// Tub under the plate round the well: side walls, and the floor the PCB rests
// on. Open at the front, for the USB plugs.
module board_tub() {
  h = well_d + well_floor_t - plate_t;
  len = body_top - skirt_t / 2 - (board_usb_y - clear);
  translate([0, board_usb_y - clear + len / 2, -plate_t - h / 2 + e])
    cube([well_size[0] + 2 * well_wall, len, h + 2 * e], center = true);
}

function rot2(v, a) = [v[0] * cos(a) - v[1] * sin(a), v[0] * sin(a) + v[1] * cos(a)];
stick_pcb_centre = stick_pos - rot2(stick_offset, stick_rot);

// Children in the breakout's frame: PCB centred, headers towards +y.
module stick_frame() {
  translate(stick_pcb_centre) rotate(stick_rot) children();
}

module stick_cuts() {
  // clipped to the PCB inside the rails, so the cage has plate above it all round
  stick_frame() pocket(plate_t + 1) intersection() {
    translate(stick_offset) circle(d = stick_hole_d);
    square(stick_pcb - [2, 0] * cage_rail, center = true);
  }
}

// Cage under the plate for the breakout PCB, open on the header side for the
// jumpers. The PCB goes in from below, pushes up against two side rails, and
// two cable ties through the slots in the side walls, under the PCB, hold it.
module stick_cage() {
  inner = stick_pcb + [2, 2] * clear;
  h = stick_drop + stick_pcb_t + 4;
  stick_frame() translate([0, 0, -plate_t]) {
    difference() {
      translate([0, 0, -h]) linear_extrude(h + e) square(inner + [2, 2] * cage_wall, center = true);
      // inside, and the open back wall
      translate([0, cage_wall, -h - 1]) linear_extrude(h + 2) square(inner + [0, 2 * cage_wall + e], center = true);
      // cable tie slots, below the PCB
      for (t = [-7, 7])
        translate([0, t, -h + 1.5]) cube([inner[0] + 2 * cage_wall + 2, 5, 2.5], center = true);
    }
    for (s = [-1, 1])
      translate([s * (inner[0] - cage_rail) / 2, 0, -stick_drop / 2])
        cube([cage_rail, inner[1], stick_drop + e], center = true);
  }
}

ring_wire_pos = ring_pos + ring_wire_r * [cos(ring_wire_angle), sin(ring_wire_angle)];

module ring_cuts() {
  // slots for the holder's legs
  for (s = [-1, 1])
    translate(ring_pos + [s * leg_x, 0]) pocket(plate_t + 1) square(leg_size + [2, 2] * clear, center = true);
  // the ring's wires, down beside the board
  translate(ring_wire_pos) pocket(plate_t + 1) offset(1) square(ring_wire - [2, 2], center = true);
}

// ---------------------------------------------------------------- labels

// Text that reads correctly from below: mirrored in x.
module text_from_below(t, size, halign) {
  mirror([1, 0]) text(t, size = size, font = label_font, halign = halign, valign = "center");
}

// Board pin names, engraved up into the underside of the well's floor.
module mcu_pin_labels() {
  floor_z = -(well_d + well_floor_t);
  gap = pin_slot_w / 2 + 0.6; // from the slot's centre line to the text
  translate([0, 0, floor_z - 1]) linear_extrude(label_d + 1) {
    for (i = [0 : len(mcu_pins_left) - 1])
      translate([-pin_row_pitch / 2 + gap, board_usb_y + pin1_from_usb + i * pin_pitch])
        text_from_below(mcu_pins_left[i], pin_label_size, "right");
    for (i = [0 : len(mcu_pins_right) - 1])
      translate([pin_row_pitch / 2 - gap, board_usb_y + pin1_from_usb + i * pin_pitch])
        text_from_below(mcu_pins_right[i], pin_label_size, "left");
  }
}

// Joystick pin names on the plate's underside, past the ends of the jumper
// plugs, under the wires: the breakout's own silkscreen is hidden once it's in
// the cage. Each pin's name runs along its wire, the header's name beside them.
stick_label_len = 4.6; // length of the longest pin name, at 1.8 mm
module stick_header_labels() {
  edge_y = stick_pcb[1] / 2;
  sy_x = stick_pcb[0] / 2;
  // mirrored, to read from below
  translate([0, 0, -plate_t - 1]) linear_extrude(label_d + 1) stick_frame() mirror([1, 0])
    for (i = [0 : len(stick_headers) - 1]) {
      x = -(sy_x - stick_header_from_sy[i]);
      for (j = [0 : 2])
        translate([x - (1 - j) * pin_pitch, edge_y + stick_label_gap]) rotate(-90)
          text(stick_pin_names[j], size = 1.8, font = label_font, halign = "right", valign = "center");
      translate([x, edge_y + stick_label_gap + stick_label_len + 2.1])
        text(stick_headers[i], size = 2.2, font = label_font, halign = "center", valign = "center");
    }
}

// The strip of plate the joystick labels are on, in the breakout's frame.
stick_strip = [stick_pcb[0] + 2, stick_label_len + 6];
stick_strip_y = stick_pcb[1] / 2 + stick_label_gap - 1 + stick_strip[1] / 2;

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
    if (logo) translate(logo_pos) pog_mark(logo_w);
    translate([52, -40]) text("demo tray v5", size = 4.2, font = label_font, halign = "center", valign = "center");
    translate([stick_pos[0], stick_pos[1] + stick_hole_d / 2 + 5])
      text("JOYSTICK", size = 4, font = label_font, halign = "center", valign = "center");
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
    // wire exits: the chin (USB cables), behind the stick and behind the buttons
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
      board_tub();
    }
    board_cuts();
    stick_cuts();
    ring_cuts();
    button_cuts();
    breadboard_cuts();
    labels();
    mcu_pin_labels();
    stick_header_labels();
  }
}

// ---------------------------------------------------------------- ring holder

// Three flat pieces, so none of them needs supports: the seat, printed lip
// up, and two legs, printed lying on their sides. Each leg has shoulders, a
// peg at the bottom into the tray's slot and one at the top into the seat.
leg_body_w = leg_size[1] + 2; // shoulders, 1 mm each side, wider than the slots
leg_peg_size = leg_size - [0.2, 0.2];

module ring_seat() {
  seat_od = ring_od + 2 * ring_clear + 2 * seat_lip[0];
  difference() {
    union() {
      linear_extrude(seat_t) circle(d = seat_od);
      // lip round the ring
      translate([0, 0, seat_t - e]) linear_extrude(seat_lip[1] + e) difference() {
        circle(d = seat_od);
        circle(d = ring_od + 2 * ring_clear);
      }
    }
    translate([0, 0, -1]) linear_extrude(seat_t + seat_lip[1] + 2) {
      circle(d = ring_id - 2 * seat_ledge);
      // the ring's pads and their wires: a curved slot under the ring's band
      ring_pad_slot();
      // the legs' top pegs
      for (s = [-1, 1]) translate([s * leg_x, 0]) square(leg_size + [2, 2] * clear, center = true);
    }
  }
}

module ring_pad_slot() {
  r1 = ring_id / 2 + 0.5;
  r2 = ring_od / 2 - 0.5;
  a1 = ring_pad_angle - ring_pad_arc / 2;
  a2 = ring_pad_angle + ring_pad_arc / 2;
  n = 24;
  polygon(concat(
    [for (i = [0 : n]) r2 * [cos(a1 + (a2 - a1) * i / n), sin(a1 + (a2 - a1) * i / n)]],
    [for (i = [n : -1 : 0]) r1 * [cos(a1 + (a2 - a1) * i / n), sin(a1 + (a2 - a1) * i / n)]]));
}

// One leg's side view: y up (0 = the tray's top), x across the leg.
module ring_leg_2d() {
  translate([-leg_body_w / 2, 0]) square([leg_body_w, ring_lift]);
  translate([-leg_peg_size[1] / 2, -leg_peg]) square([leg_peg_size[1], leg_peg + e]);
  translate([-leg_peg_size[1] / 2, ring_lift - e]) square([leg_peg_size[1], seat_t + e]);
}

// In use position, on the tray (z = 0 is the tray's top).
module ring_holder() {
  translate(ring_pos) {
    translate([0, 0, ring_lift]) ring_seat();
    for (s = [-1, 1]) translate([s * leg_x, 0, 0])
      rotate([90, 0, 90]) linear_extrude(leg_size[0], center = true) ring_leg_2d();
  }
}

// All three pieces laid out flat for printing.
module ring_holder_print() {
  ring_seat();
  seat_r = (ring_od + 2 * ring_clear) / 2 + seat_lip[0];
  for (i = [0, 1])
    // turned, a leg reaches from -(ring_lift + seat_t) to +leg_peg in x
    translate([seat_r + 5 + ring_lift + seat_t + i * (ring_lift + leg_peg + seat_t + 5), 0, 0])
      rotate([0, 0, 90]) linear_extrude(leg_size[0]) ring_leg_2d();
}

// ---------------------------------------------------------------- fit test

// Small coupons cut from the tray: the stick opening and cage, one button,
// the board's USB end (the well, its floor with the pin slots, and the plate
// over the USB plugs), and the ring holder's leg slots. Print with the ring holder. About an hour.
module fit_test() {
  intersection() {
    tray();
    union() {
      translate([0, 0, -30]) linear_extrude(31) stick_frame()
        square(stick_pcb + [10, 10], center = true);
      translate([buttons_pos[0], buttons_pos[1] + button_spacing, -plate_t - 1])
        linear_extrude(plate_t + 2) square(button_size + 8, center = true);
      translate([0, board_usb_y + 1, -well_d - well_floor_t - 1]) linear_extrude(well_d + well_floor_t + 2)
        square([max(well_size[0] + 2 * well_wall, usb_plug[0]) + 8, 30], center = true);
      translate([ring_pos[0], ring_pos[1], -plate_t - 1]) linear_extrude(plate_t + 2)
        square([2 * leg_x + leg_size[0] + 8, leg_size[1] + 8], center = true);
    }
  }
}

// Pin label test: the well's floor with the board's pin names, and the strip
// of plate with the joystick header names, each laid flat, labels up (the
// way they face when the tray prints). Checks that 2.2 mm text prints
// cleanly before it goes in a tray. Quick and small.
// Built directly rather than cut from the whole tray, which is slow to render.
module label_test() {
  // the well's floor: slots and pin names, labels up
  floor_lo = -(well_d + well_floor_t);
  w = pin_row_pitch + pin_slot_w + 4;
  // turned over (not mirrored), as the tray is when it prints
  translate([0, 0, floor_lo + well_floor_t]) rotate([180, 0, 0]) translate([0, -well_centre_y, 0])
    difference() {
      translate([0, well_centre_y, floor_lo]) linear_extrude(well_floor_t)
        square([w, well_size[1]], center = true);
      board_cuts();
      mcu_pin_labels();
    }
  // the strip of plate under the joystick's wires, labels up
  c = stick_pcb_centre + rot2([0, stick_strip_y], stick_rot);
  translate([-w / 2 - stick_strip[1] / 2 - 6, 0, 0]) rotate([180, 0, 0])
    translate([-c[0], -c[1], 0]) difference() {
      translate([0, 0, -plate_t]) linear_extrude(plate_t) stick_frame()
        translate([0, stick_strip_y]) square(stick_strip, center = true);
      stick_header_labels();
    }
}

// Logo test: a small piece of plate with the mark engraved at the tray's
// size and smaller (16 mm), printed top face down like the tray, to check
// that the mark's thin lines print before it goes in a tray.
module logo_test() {
  small = 16;
  size = [logo_w + small + 12, logo_w * 0.8 + 6];
  difference() {
    translate([0, 0, -plate_t]) linear_extrude(plate_t) offset(2) square(size - [4, 4], center = true);
    pocket(text_d) {
      translate([-size[0] / 2 + 4 + logo_w / 2, 0]) pog_mark(logo_w);
      translate([size[0] / 2 - 4 - small / 2, 0]) pog_mark(small);
    }
  }
}

// ---------------------------------------------------------------- output

if (part == "tray") rotate([180, 0, 0]) tray();
else if (part == "ring-holder") ring_holder_print();
else if (part == "fit-test") rotate([180, 0, 0]) fit_test();
else if (part == "label-test") label_test();
else if (part == "logo-test") rotate([180, 0, 0]) logo_test();
else {
  color("SteelBlue") tray();
  color("DarkOrange") ring_holder();
}

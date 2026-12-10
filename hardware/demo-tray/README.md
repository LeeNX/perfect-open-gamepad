# Demo tray (v2)

A quick, open, gamepad-shaped tray that holds the proof-of-concept parts for demos and photos, and can be held in two hands:

- the ESP32-S3 board,
- the "JoyStick" breakout board,
- the 12-LED ring, on a small holder above the board,
- four buttons,
- a mini breadboard for the I²C modules (ADS1115, PCF8574, MPU6050, INA219).

Wires run underneath, inside a 31 mm skirt that keeps them off the desk and away from loose metal. Nothing is mounted in the grips, so hands don't touch the wiring.

It isn't a closed shell. It's two prints, the tray and the ring holder, with no screws or supports, and you can change it by editing the numbers in [pog-demo-tray.scad](pog-demo-tray.scad) ([OpenSCAD](https://openscad.org/), 2021.01 or later).

![The demo tray: stick on the left, board in the middle under the ring holder, four buttons on the right, breadboard bay at the front](preview.png)

| Area | What it holds |
|---|---|
| Middle | The ESP32-S3 board, sunk in a well so that its parts sit just below the top, header pins down through two slots in the well's floor, with Dupont jumpers pushed up into the slots from below. The antenna end sticks out over the back edge, away from the wiring. The USB end faces the player, and the well is open there under the plate: straight USB-C cables plug in from below, entirely under the plate, and run under the tray to the wire exit at the front. No adapters needed. |
| Over the board | The LED ring, on a holder over the board's USB end: a flat seat with a lip, on two legs that stand either side of the board and plug into slots in the tray. The board, with its own RGB LED, shows through the middle of the ring. The ring (marked WCMCU-2812B-12) has four solder pads on its back, DI, 5V, GND and DO: they sit over a curved slot in the seat, and their wires go down through a hole in the tray beside the board. |
| Left | The joystick breakout, from below, in a cage, with the stick coming up through the plate under the engraved "JOYSTICK" label. A cable tie through the two slots in the cage's sides, under the PCB, holds it in. The cage is open at the back for the board's three headers, and a wire exit in the skirt sits behind it. |
| Underneath | Pin labels, engraved to read from below, where the jumpers plug in: the ESP32-S3's pin names beside each header slot under the board's well, and the joystick's header names (S-Y, S-X, S-K, each signal, VCC, GND as "S V G") behind its headers. The board's own silkscreen can't be seen once it's in the tray. |
| Right | Four 12 × 12 mm tactile switches in pockets (buttons 2–5, GPIO11–14), legs through slots. |
| Front | A pocket for a self-adhesive 170-point mini breadboard, for the I²C modules and their wiring, with a wire slot on each side. |

## Status: dimensions not verified yet

The part sizes in the file are typical values or rough estimates from the [parts box photo](../../docs/images/parts-box-2026-12-09.jpg), scaled from the board's 2.54 mm header pitch. They're marked `MEASURE`. Before printing the whole tray:

1. Measure each part and set its value near the top of the `.scad` file:

   | Parameter | What to measure | Current value |
   |---|---|---|
   | `board_size` | ESP32-S3 PCB width and length, including the module's overhang at the far end | 27.5 × 63 mm |
   | `pin_row_pitch` | Centre-to-centre distance between the two header rows | 22.86 mm |
   | `pin_slot_margin` | Length with no pins at the USB end and at the antenna end | 0.5, 5 mm |
   | `board_parts_h` | Height of the tallest parts above the PCB's top face (USB-C sockets, chip module) | 3.5 mm |
   | `usb_plug` | Both straight USB-C plugs side by side: overall width, and one plug body's height (the plate must clear it) | 32, 7.5 mm |
   | `usb_socket_z` | Height of the USB-C sockets' centre line above the PCB's top face | 1.6 mm |
   | `jumper_reach` | How far a header pin's plastic spacer plus a Dupont housing reach below the PCB (sets the tray's height) | 17 mm |
   | `stick_pcb` | Joystick breakout PCB, along the header edge and across it | 33 × 30.5 mm (photo estimate) |
   | `stick_offset` | Stick centre from the PCB's centre, seen from above with the headers at the back: towards the S-Y end, and towards the headers (negative: away from them) | 5.9, −3.9 mm (photo estimate) |
   | `stick_drop` | Height of the header plastic above the PCB, plus a little | 3 mm |
   | `stick_hole_d` | Widest part round the stick that stands more than about 6 mm above the PCB (the stick mechanism with its two side parts) | 28 mm |
   | `ring_id`, `ring_od` | LED ring inner and outer diameter | 34.8, 49.5 mm (measured with a caliper) |
   | `ring_lift` | Not a measurement now: with the board sunk, nothing under the ring stands above the top, so it's down to looks; could be as low as 2 mm. 9 mm still fits | 9 mm |
   | `button_size`, `button_leg_pitch` | Switch body, and the distance between the leg rows | 12, 12.5 mm |
   | `bb_size` | Mini breadboard | 47 × 35 mm |
   | `pin1_from_usb` | Centre of the first header pin from the board's USB end (lines the pin labels up with the pins) | 2.0 mm |
   | `stick_header_from_sy` | Middle pin of each of the joystick's three headers, measured from the PCB's S-Y end | 3.4, 13.1, 22.8 mm (photo estimate) |

   The pin names themselves (`mcu_pins_left`, `mcu_pins_right`, `stick_headers`) were read from the boards' silkscreen in photos, not checked with a meter. If your board's labels differ, edit the lists.

   A photo of each part flat on a ruler or tape measure, taken from straight above, is enough for a first pass.
2. Print the **fit test** and the **ring holder**. The fit test is four small coupons: the stick opening and cage, one button pocket, the board's USB end (the well, its floor with the pin slots, and the plate over the plugs), and the ring holder's leg slots. Check that each part fits, and adjust `clear` (0.3 mm per side) or `ring_clear` (0.5 mm) if it's too tight or too loose.
3. Print the tray.

Record measured sizes in the [hardware inventory](../../docs/hardware-inventory.md), with how they were measured.

## Printing

```sh
openscad -o pog-demo-tray.stl pog-demo-tray.scad
openscad -D 'part="ring-holder"' -o pog-demo-tray-ring-holder.stl pog-demo-tray.scad
openscad -D 'part="fit-test"' -o pog-demo-tray-fit-test.stl pog-demo-tray.scad
openscad -D 'part="label-test"' -o pog-demo-tray-label-test.stl pog-demo-tray.scad
```

The **label test** is two small flat pieces, the well's floor with the board's pin names and the strip with the joystick's header names, labels up. It checks that 2.2 mm text prints cleanly on your printer before it goes in a tray. The labels are only 2.2 mm tall because the pins are 2.54 mm apart. Rendering takes a few minutes, because of the text.

The STLs are already turned for printing, and neither needs **supports**. The tray prints upside down, top face on the bed: every feature on the top is a recess, and the top comes out as smooth as the bed (a textured sheet looks good in photos). The ring holder is three flat pieces in one file: the seat, printed lip up, and two legs, printed lying on their sides.

- Tray: 168 × 130 mm, 31 mm tall; fits beds of 180 × 180 mm and up. Ring holder: 90 × 53 mm laid out, 3.2 mm tall; assembled, the seat sits 9 mm above the tray.
- PLA or PETG, 0.2 mm layers, 3 walls, 15–20 % infill.
- The ring groove, button pockets and text are recesses in the first layers, so a good first layer matters.

## Assembly

1. **Board:** lower it into the well, header pins down through the slots in its floor, antenna end out over the back edge. Connect jumpers from below. Plug the USB-C cables in from below, under the plate at the board's USB end, and run them under the tray to the front wire exit.
2. **Joystick breakout:** from below, headers towards the back, push it up into the cage until it rests against the two side rails, with the stick through the plate. Loop a cable tie through the slots in the cage's sides, under the PCB, to hold it; nothing else stops it dropping out. Fit the thumbstick cap from above.
3. **LED ring:** solder its wires to the DI, 5V and GND pads (DO stays free unless you chain another ring), feed them down through the curved slot in the holder's seat, and lay the ring in the seat with its pads over the slot. The ring should fit snugly inside the lip. Push the two legs into their slots either side of the board, shoulders down on the tray, then press the seat onto their top pegs, with the wires going down through the hole beside the board. Then set `POC_RING_OFFSET` to the LED that points "up" (see the [firmware README](../../firmware/poc-gamepad/README.md#optional-12-led-ring)).
4. **Buttons:** press the switches into the pockets, legs through the slots, and wire each to its GPIO and GND underneath.
5. **Breadboard:** stick it into the front pocket.

The skirt keeps the underside off the desk, but the wiring is still bare: don't stand the tray on anything conductive, and keep the LED ring's brightness low (see the firmware README).

## Ideas for later

A mount for the TMR stick modules, a second stick, the 4×4 keypad in place of the single buttons, a clear cover, and fuller grips. Changes welcome, see [contributing](../../CONTRIBUTING.md).

## Licence

CERN-OHL-S-2.0, like the project's other hardware designs; see [LICENSING.md](../../LICENSING.md).

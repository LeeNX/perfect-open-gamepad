# Build log

Photos of the Perfect Open Gamepad (POG) as it's made: for reference, and for the joy of watching it come together. Newest first. Each entry says what was going on; the details live in the docs it links to.

Photos are resized to 1600 px and have their metadata (camera details, any location) removed before they're committed.

## 2026-12-12: the stick next to a DualShock 4

A first side-by-side test of the stick on the [gamepad tester](https://hardwaretester.com/gamepad), against a Sony DualShock 4 (DS4). The DS4 gives much finer control than the POG's stick does at the moment.

It isn't clear yet why. It could be the stick itself, which may be stiffer than the DS4's and so harder to move a little, or something else. Things to check before blaming the part:

- **Calibration:** the stick was turned round in the tray today, and its centre at rest moved (to about x = 2008, y = 1978 raw, from the 1991 and 2016 saved before). A calibration from before the turn no longer fits it, and Reverse and Swap may need setting for the new way round.
- **Dead zones and curve:** a large inner dead zone, or a strong curve, makes small movements read as nothing and then jump; they need tuning for this stick. The [first stick checklist](first-stick.md) has the steps.
- **Noise:** how much the raw readings move with the stick held still. If they wander, the output can't be finer than that.
- **The stick:** how far it travels and how stiff it is, against the DS4's; the Y axis's potentiometer hasn't been measured yet.

## 2026-12-12: everything on the tray, held with hot glue and cable ties

The v2 tray with the stick, the board and the LED ring all wired up, and the ring lit. Hot glue holds the Dupont jumpers on the board's header pins and on the stick's headers (see the entry below), and round the stick's opening; cable ties hold the board and the stick's breakout.

![The underside of the v2 tray: hot glue over the Dupont jumpers on both of the board's header rows, the board and the stick's breakout held by cable ties, and the jumpers glued onto the stick's headers](images/build-log/2026-12-12-v2-underside-hot-glue.jpg)

![The underside from the other end: the ring's three wires running from the board's header across to the ring, beside the stick's wires](images/build-log/2026-12-12-v2-underside-ring-wires.jpg)

The underside: hot glue over the jumpers, and the ring's three wires.

![The top of the tray, unlit: the ring resting over the board, its jumpers plugged onto the ring's pads, and the stick glued in its opening](images/build-log/2026-12-12-v2-top-ring-over-board.jpg)

![The tray lit up: the board's LED and all 12 of the ring's LEDs on, the ring on its seat at the front right, a USB-C cable plugged into the board from above](images/build-log/2026-12-12-v2-ring-lit-side.jpg)

![The same, from a little higher](images/build-log/2026-12-12-v2-ring-lit-top.jpg)

All 12 of the ring's LEDs lit, with the board's own LED.

## 2026-12-12: Dupont jumpers that won't stay on

Cheap knock-off Dupont jumpers don't grip the header pins well. Pushed onto the board's pins from below in the tray, they hang upside down, and a light tug on the wires or a knock while testing is enough to pull one off, or loosen it so the contact comes and goes. A loose jumper can look like a software fault: a button that stops working, an axis that jumps.

For now, while testing, the jumpers are held on with hot glue ("hot snot", from a glue gun): a dab over the housings and the pins. It holds, but it isn't a fix: moving a wire means peeling the glue off, and it can leave strings and lumps on the pins.

The longer-term idea is the [Dupont gang holder](../hardware/dupont-holder/): a small two-part print that clamps a row of six housings into one block and takes the pull of the wires off the pins. It's still a test model, with its sizes not yet verified.

**Got a better idea?** If you know a cheap way to keep test wires on header pins while you're still changing things, one that holds better than loose jumpers, comes off more cleanly than hot glue, and doesn't cost an arm and a leg, please open an issue on [GitHub](https://github.com/LeeNX/perfect-open-gamepad/issues) or [GitLab](https://gitlab.com/leet/perfect-open-gamepad/-/issues) and tell us about it.

## 2026-12-12: the LED ring lights up

The 12-LED ring (marked WCMCU-2812B-12) wired to the board for the first time: `DI` to GPIO21, its `5V` pad fed from the board's 3V3 pin, and no series resistor yet, since none was to hand. With the `esp32s3-rig` build, all 12 LEDs show the link colour, matching the on-board LED. See the [hardware inventory](hardware-inventory.md#led-ring-what-is-known).

![The demo tray in the dark: the ESP32-S3 board with its on-board LED lit blue, and the 12-LED ring in its holder beside it, all 12 LEDs blue](images/build-log/2026-12-12-led-ring-first-light.jpg)

## 2026-12-12: the demo tray in use, and the stick's button

The first printed demo tray (v2) with the ESP32-S3 board and the "JoyStick" breakout wired up. Using it led to some changes, made by hand on this print and then put into the [tray's model](../hardware/demo-tray/) as v4:

- the slots under the board opened up so the Dupont plugs fit;
- the stick turned so its wires leave towards the bottom of the tray;
- the board tied down with cable ties.

Turning the stick moved its push switch to GPIO17, where it now works as button 6, over USB and Bluetooth. See [the first stick](first-stick.md) and the [hardware inventory](hardware-inventory.md#joystick-breakout-measured-2026-12-11-and-12).

![The v2 tray from above: the ESP32-S3 board sunk in its well in the middle, the joystick at the lower left, four button pockets and the breadboard bay](images/build-log/2026-12-12-v2-top-board-and-stick.jpg)

The tray from above, before the changes: the board in its well, the stick at the lower left.

![The underside of the v2 tray: the joystick breakout held by a cable tie, with jumper wires on its headers, beside the board's header rows](images/build-log/2026-12-12-v2-underside-stick-wired.jpg)

![Close-up of the jumper wires on the joystick's three headers, from below, with the board's header pins through their slots](images/build-log/2026-12-12-v2-stick-header-wires.jpg)

![From below: the board's two header rows through the slots in the well's floor, and the joystick's wires](images/build-log/2026-12-12-v2-underside-pin-rows.jpg)

The underside: the joystick's wires, and the board's header pins through the slots in the well's floor.

![Side view of the board sunk in its well, its edge just below the tray's top](images/build-log/2026-12-12-v2-board-in-well-side.jpg)

![The tray's edge, with the board's end showing in the cut-out where its antenna end sticks out](images/build-log/2026-12-12-v2-board-in-well-edge.jpg)

The board sits just below the top, so straight USB-C cables plug in under the plate.

![From above after the changes: the board held down by two cable ties through drilled holes, and the stick turned](images/build-log/2026-12-12-v2-board-tied-stick-turned.jpg)

![From below after the changes: the board's slots opened up, the stick turned with its wires leaving towards the bottom, and the wires running up to the board](images/build-log/2026-12-12-v2-underside-reworked.jpg)

After the changes: the board tied down and the stick turned.

![A gamepad tester in the browser showing "POG PoC" over USB, with buttons B0 to B31 and axes 0 to 9](images/build-log/2026-12-12-gamepad-tester-usb.png)

A gamepad tester showing the board over USB, before its USB descriptor was fixed: it listed 32 buttons and 10 axes. With the fix, it lists six buttons and two axes, the same as over Bluetooth.

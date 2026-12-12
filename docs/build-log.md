# Build log

Photos of the Perfect Open Gamepad (POG) as it's made: for reference, and for the joy of watching it come together. Newest first. Each entry says what was going on; the details live in the docs it links to.

Photos are resized to 1600 px and have their metadata (camera details, any location) removed before they're committed.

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

# First stick: wiring and checks

A checklist for wiring the first analogue stick to the test rig and trying the calibration with it, from the safety steps in the [breadboard sequence](breadboard-prototype.md) to a calibrated stick in the POG Workbench (WB). Record what you find as you go: facts about the module in the [hardware inventory](hardware-inventory.md), and results in the firmware README's [results table](../firmware/poc-gamepad/README.md#results).

## 1. Before wiring

- [ ] **Identify the module.** Which one it is (Xbox or PlayStation TMR replacement, or another), its markings, and front and back photos.
- [ ] **Find its pinout and supply voltage** from the seller's or maker's information, or by tracing the board. Write down where each fact came from. Don't treat a guessed pinout as confirmed.
- [ ] **Check the output range.** Power the module on its own from 3.3 V (a bench supply with a current limit, or the board's 3V3 pin with nothing else connected) and measure each output with a multimeter: at rest, and at both ends of its travel. Both outputs must stay between 0 and 3.3 V. If they don't, or the module needs more than 3.3 V, stop: it needs a divider or a different interface first.
- [ ] **Note the current it draws** if the meter can measure it. A few mA is normal for a stick module.

## 2. Wiring

With the board unplugged:

| Stick | Board |
|---|---|
| Supply (VCC) | 3V3 |
| Ground | GND |
| X output | GPIO1 (ADC1) |
| Y output | GPIO2 (ADC1) |

A switch in the stick (pressing it down), if it has one, goes to GPIO17 (button 6) and GND, but isn't needed for these checks. See the [wiring diagram](../firmware/poc-gamepad/README.md#wiring).

### The "JoyStick" breakout

The [breakout in the parts box](hardware-inventory.md#joystick-breakout-labels-2026-12-10) has no single 4-pin header: it has three 3-pin headers, each with VCC and GND, all joined ([measured](hardware-inventory.md#joystick-breakout-measured-2026-12-11-and-12)). By its silkscreen:

| Breakout | Board |
|---|---|
| S-X header: S-X (top pin) | GPIO1 |
| S-Y header: S-Y (top pin) | GPIO2 |
| VCC (middle pin) | 3V3 |
| GND (bottom pin) | GND |
| S-K header: S-K (top pin) | GPIO17 (button 6) |

- [x] The three VCC pins are joined, and the three GND pins: VCC and GND on one header power the whole stick (meter, 2026-12-11).
- [x] Pressing the stick connects S-K to GND, and the board has its own 10 kΩ pull-up to VCC, so S-K goes straight to a button input (meter, 2026-12-11; works as button 6 on the rig, 2026-12-12).
- [ ] The X and Y labels are only printed: which header really moves `x` and which `y` is not checked yet. Fix the directions in step 4 with Reverse X, Reverse Y or Swap X and Y.

## 3. Firmware

The default build reads no stick. The `esp32s3-rig` build turns on the stick and the LED ring (GPIO21); it is otherwise the same firmware, so it installs as a normal update and keeps settings and pairings:

```sh
cd firmware/poc-gamepad
pio run -e esp32s3-rig
python3 tools/fw_update.py --port /dev/cu.usbserial-XXXX .pio/build/esp32s3-rig/firmware.bin
```

or choose `.pio/build/esp32s3-rig/firmware.bin` in the WB's Firmware card. An image with the same version as the one running is refused; set `POG_FW_VERSION` (for example `POG_FW_VERSION=rig-1`) to build a test image with its own version.

Leave the stick at rest while the board starts: with no saved calibration, it takes the centre then.

## 4. Raw readings

On the console ("COM" or the WB's console):

- [ ] `RAW?` with the stick at rest, several times: `src=adc`, and `x` and `y` steady within a few counts. Note the values and how much they move (noise at rest).
- [ ] Push to each end of each axis and read `RAW?`: the values should go most of the way towards 0 and 4095, without reaching them (readings stuck at 0 or 4095 suggest the signal goes outside the ADC's range).
- [ ] Move only X, then only Y: the other axis should barely change. If X and Y are swapped, or an axis is reversed, fix it with Reverse X, Reverse Y or Swap X and Y in the WB's calibration panel (`SET invx 1`, `invy`, `swapxy`), then Save. These act after calibration, so the captures don't need repeating.
- [ ] Let go from each direction and read `RAW?`: how close does it come back to the centre each time? This is what the inner dead zone has to cover.

## 5. Calibration in the WB

- [ ] **Centre:** stick at rest, press the centre button (`CAL CENTRE`).
- [ ] **Range:** start the range capture, move the stick slowly round its full travel a few times, then stop (`CAL RANGE START` … `STOP`).
- [ ] At rest the output (`STATE?`, or the WB's live view) reads 0, 0; at each end it reads ±32767. In radial mode the diagonals stay inside the circle.
- [ ] Set the inner dead zone just large enough that the output stays at 0 after letting go from every direction. Try the curve, and `axial` against `radial`.
- [ ] **Save** on the board, restart it (`REBOOT`), and check that `CAL?` still shows `valid=1` with the same values.
- [ ] Check it on a host: the gamepad over "USB" and over Bluetooth, for example in a gamepad tester web page.
- [ ] **Download settings** in the WB, to keep this stick's calibration.

## 6. Record

- The module's facts and how they were checked, in the [hardware inventory](hardware-inventory.md).
- Raw centre, ranges, noise at rest and return-to-centre spread, the dead zone chosen, and the result of each step, in the [results table](../firmware/poc-gamepad/README.md#results).
- Anything that didn't work, or that needs a new setting, as a note for the next step.

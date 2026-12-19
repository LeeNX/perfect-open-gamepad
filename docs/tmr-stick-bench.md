# TMR stick on the bench: method and log

A step-by-step method for working out the K-SILVER TMR stick for Xbox controllers without a datasheet, and without damaging it. It is written so that someone else with the same stick can repeat each step and **confirm what we found, or show otherwise**. What's known so far, and where it came from, is in [joystick-options.md](joystick-options.md#findings-k-silver-tmr-stick-for-xbox-controllers).

The plan, in stages:

1. Attach wires to the stick's pins, so it can be measured again and again without touching the pins.
2. Measure it unpowered: identify every pin.
3. Power it at 1.8 V and measure its outputs.
4. Read it with an ESP32-C3.
5. Compare it with the DIY potentiometer module on the same rig.

## Ground rules

- **Don't break anything.** Nothing more than 1.9 V on a sensor until a datasheet or a measurement says it's safe. Supplies go through a current-limiting resistor. Stop and write it down if anything gets warm, smells, or reads differently from last time.
- **Record how, not only what.** Each result gives the date, the meter or tool, its range or mode, and the probe connections (which lead on which pin). A reading without its method can't be checked.
- **Each claim has a status.** In the [claims table](#claims-and-their-status): _reported_ (from a video, a listing or another stick), _measured_ (once, here), _confirmed_ (measured again by someone else, or by a second method), or _contradicted_. A contradiction is a result too: record it, don't overwrite the old one.
- **Photos:** one of each wired stick, with the wire colours visible. Strip location data before adding them to the repo, and leave out anything that identifies a person.
- **Name your stick.** If there's more than one, give each a short name (stick A, stick B) and use it in every result.

## Naming the pins

Seen from above, with the stick's axis at 0,0 (the footprint in [joystick-options.md](joystick-options.md#footprint-from-a-model-of-the-original-checked-on-this-stick)):

| Group                                     | Pins                           | Named                                                                                                                                  |
| ----------------------------------------- | ------------------------------ | -------------------------------------------------------------------------------------------------------------------------------------- |
| Blue sensor (row to the left of the axis) | 3, 2.5 mm apart                | **Bl1** at the green-sensor end, **Bl2** middle, **Bl3** at the push-switch end                                                        |
| Green sensor (row in front of the axis)   | 3, 2.5 mm apart                | **Gr1** at the blue-sensor end, **Gr2** middle, **Gr3** at the far end                                                                 |
| Push switch (behind the axis)             | 4, in a 6.3 × 4.8 mm rectangle | **SW1–SW4**, clockwise from above: SW1 at the front on the blue sensor's side, SW2 behind it, SW3 across from SW2, SW4 in front of SW3 |
| Frame legs                                | 4                              | not wired; check them for continuity only                                                                                              |

These name positions, not functions. joystick-options.md calls the blue pins G, M and S (Bl1, Bl2, Bl3). Check that this naming matches your stick, and take a photo with the names marked. The [wire plate](../hardware/stick-holder/) has the blue pins labelled by their likely function from the diode readings: **V** (supply) at Bl1, **S** (signal) at Bl2, **G** (ground) at Bl3. The green pins likewise, **V** at Gr1, **S** at Gr2, **G** at Gr3, since their diode readings (2026-12-13); plates printed before then say 1, 2, 3. The switch pins are labelled 1–4.

## Stage 1: wires on the pins

Goal: a lead on each of the 10 signal pins (6 sensor, 4 switch), labelled, with the strain taken off the pins, and nothing that can't be undone.

**Options, least risky first.** Write down which you used and how it went.

- **Wire through the pin hole (tried, 2026-12-13).** Bring each wire up from under the plate through its pin hole, bend the bared end over on top, and press the stick in: its pin squeezes against the wire in the hole, with no heat and no solder on the stick. First done by hand on the footprint plate, with the three blue-sensor pins. The [wire plate](../hardware/stick-holder/) adds a groove on top for each bent end and the pin names beside them. Check each contact (below): a pressure contact can be intermittent, so wiggle the wire while watching the meter. To measure while moving the stick, screw the **wire clamp** up under the plate: it pinches each wire between the plates, so a pulled wire doesn't pull on its contact. Bending the frame legs gently under the plate keeps the stick from lifting out as it's moved.

- **Wire-wrap.** 30 AWG wire-wrap (Kynar) wire, wrapped round each blade with a wire-wrap tool. No heat, and it comes off again. Wire-wrap is made for square posts with corners; flat blades should grip as well, but that's untested.
- **Solder on the footprint plate.** Push the stick into the 1.6 mm [footprint plate](../hardware/stick-holder/), which leaves about 2 mm of each pin below it. Tin 30 AWG wire and touch it to the pin tip with a fine tip, briefly; the plate keeps neighbouring joints apart. The plate is PLA: keep the iron off it.
- **Test clips** (IC test hooks or micro grabbers): fine for a single measurement, but too easy to knock off for repeated runs.

**Afterwards, for each wire:**

- [ ] Label it with its pin name (tape flag or colour code), and fill in the wire table below.

**Suggested colours, with Ethernet cable** (4 pairs: the 6 sensor wires and 2 for the switch). Each sensor's signal is its own colour, and twisted with its ground:

| Pair   | Solid                 | White-striped         |
| ------ | --------------------- | --------------------- |
| Blue   | Bl2, blue signal (S)  | Bl3, blue ground (G)  |
| Green  | Gr2, green signal (S) | Gr3, green ground (G) |
| Orange | Bl1, blue supply (V)  | Gr1, green supply (V) |
| Brown  | switch                | switch                |

The rule: orange (or white-orange) is supply, the solid colour is signal, the white-striped sensor colour is ground. (The first build used a separate black twisted pair for the switch instead of brown.)

Supply is still only likely from diode readings until stage 3: check the colours against the labels before powering.

- [ ] Check continuity from the wire's free end to its own pin (meter on continuity or 200 Ω).
- [ ] Check there's no continuity to the pins next to it (no solder bridges or crossed wraps).
- [ ] Fix the wires down (the wire clamp, or tape) so that pulling them doesn't pull the pins.
- [ ] With the clamp on, move the stick through its full travel while watching one contact on the meter: the reading shouldn't change.

| Pin | Wire colour | Method | Continuity to its pin | No short to neighbours |
| --- | ----------- | ------ | --------------------- | ---------------------- |
| Bl1 |             |        |                       |                        |
| Bl2 |             |        |                       |                        |
| Bl3 |             |        |                       |                        |
| Gr1 |             |        |                       |                        |
| Gr2 |             |        |                       |                        |
| Gr3 |             |        |                       |                        |
| SW1 |             |        |                       |                        |
| SW2 |             |        |                       |                        |
| SW3 |             |        |                       |                        |
| SW4 |             |        |                       |                        |

## Stage 2: unpowered measurements

Do these before ever powering the stick. Readings in mV in diode mode, Ω in resistance mode; "OL" if the meter goes over range. Note the meter's model, since diode-mode readings depend on its test current.

### Diode mode: every ordered pair, each sensor

Red lead on the first pin, black on the second. A reading that climbs and then goes to OL is a capacitor charging: write "rises to OL".

| Blue: red (+) → black (−) | Blue, 2026-12-10, on the pins | Blue, 2026-12-13, through the wires                     | Green: red (+) → black (−) | Green                               |
| ------------------------- | ----------------------------- | ------------------------------------------------------- | -------------------------- | ----------------------------------- |
| Bl3 → Bl2                 | 400                           | 457                                                     | Gr3 → Gr2                  | 472 (2026-12-13, through the wires) |
| Bl3 → Bl1                 | 600                           | 437                                                     | Gr3 → Gr1                  | 439                                 |
| Bl2 → Bl1                 | 600                           | 685                                                     | Gr2 → Gr1                  | 672                                 |
| Bl1 → Bl3                 | 1200                          | 1215                                                    | Gr1 → Gr3                  | 1175                                |
| Bl2 → Bl3                 | 1400                          | 1500                                                    | Gr2 → Gr3                  | 1460                                |
| Bl1 → Bl2                 | rises to OL                   | rises to OL: 1515 at first, over range within about 1 s | Gr1 → Gr2                  | rises to OL: 1400 at first          |

(The green pairs are listed in the same order with Gr3 in Bl3's place, a guess at how the green sensor is laid out. Measure every pair anyway.)

How to read it: the **ground** pin conducts to both others at the lowest readings; the **supply** pin receives current from both others; the **output** is left over, with a capacitor's slow charge in one direction.

### Resistance, power off

- [ ] Each sensor pin to each other pin, both ways round (Ω).
- [ ] Each sensor pin to the metal frame: expect open, unless the frame is grounded. Record either way.
- [ ] Between the two sensors: are their grounds joined? Their supplies? (Expect not; on the controller the board joins them.)

### Push switch

- [ ] Which pairs of SW1–SW4 are always connected (expect two pairs, like a tactile switch).
- [ ] Which pairs connect only while the stick is pressed down.

**What this stage should give:** a pinout for both sensors, marked _measured_, and the switch pairs.

## Stage 3: powered at 1.8 V

Power **one sensor at a time**, using the supply and ground pins found in stage 2.

### The supply

No 1.8 V supply on the bench, so divide the C3's 3V3 down with two low-value resistors:

```
3V3 ──[ 100 Ω ]──┬──── sensor supply (V)
                 │
             [ 120 Ω ]
                 │
GND ─────────────┴──── sensor ground (G)
```

- 3.3 × 120 / 220 = 1.80 V. About 15 mA flows through the pair (about 50 mW: ¼ W resistors are fine), so the sensors' fraction of a milliamp only pulls it down by tens of millivolts. Any pair in the ratio 1 : 1.2 from about 50 Ω on top works (150 Ω and 180 Ω, for example). Don't use high values such as 10k and 12k: they read 1.8 V unloaded and sag once the sensors draw current. 1 kΩ and 1.2 kΩ is already too high: the divider then looks like about 545 Ω to the sensors, so two sensors at about 0.45 mA together pull it down by about 0.25 V, to about 1.55 V.
- **From common values.** If there's no 120 Ω, build it from smaller ones. In series, values add; two equal ones in parallel give half. Readings are unloaded, and assume the 3V3 pin is at 3.30 V. "Sag" is the drop with both sensors connected (about 0.45 mA together, reported).

  | Top (3V3 to the 1.8 V point) | Bottom (the 1.8 V point to GND) | Unloaded | Current | Sag    | Parts                  |
  | ---------------------------- | ------------------------------- | -------- | ------- | ------ | ---------------------- |
  | 100 Ω                        | 100 + 10 + 10 Ω in series       | 1.80 V   | 15 mA   | ~25 mV | 2 × 100 Ω, 2 × 10 Ω    |
  | 100 + 100 Ω in series        | 220 + 10 + 10 Ω in series       | 1.80 V   | 7.5 mA  | ~50 mV | 2 × 100, 220, 2 × 10 Ω |
  | 100 Ω                        | 100 + 10 Ω in series            | 1.73 V   | 16 mA   | ~25 mV | 2 × 100 Ω, 1 × 10 Ω    |
  | 100 Ω                        | 220 Ω and 220 Ω in parallel     | 1.73 V   | 16 mA   | ~25 mV | 1 × 100 Ω, 2 × 220 Ω   |
  | 100 + 100 Ω in series        | 220 Ω                           | 1.73 V   | 7.9 mA  | ~50 mV | 2 × 100 Ω, 1 × 220 Ω   |

  The first row is the plan's 100 Ω and 120 Ω, so prefer it. The 1.73 V rows are below the 1.75–1.85 V window but fail safe (low, not high); fine for a first test if the sensors work at that voltage, and the rail check below divides it out. Don't swap top and bottom: 100 Ω on top and 220 Ω alone at the bottom gives 2.27 V, too high. Check each resistor with the meter before fitting it, and measure the result.

- **Optional, if to hand:** 10 µF (electrolytic, stripe to GND) and 100 nF from the 1.8 V point to GND, to steady it against noise and quick changes in load.
- Take the 3V3 from the C3's 3V3 pin, so the sensors, the divider and the ADC share one supply and one ground.
- The way it fails: if the 120 Ω is missing, open or the wrong value, the output rises towards 3.3 V. Check both resistors with the meter before fitting them.
- [ ] **Before connecting the sensor,** measure the divider's output. Record it. It should be 1.75–1.85 V.
- **Simplest first test: one AAA cell.** A single alkaline cell gives 1.5–1.6 V and can't go higher, so the sensor never sees 3.3 V. Feed it through 100 Ω (AAA + → 100 Ω → V; AAA − → G): it drops only about 20 mV at the expected current, limits a fault to about 15 mA, and the voltage across it in mV ÷ 100 is the current in mA. The outputs scale with the supply, so expect about 0.44–0.58 × the cell's voltage at centre (0.67–0.90 V), near 0 at one end of travel and near the cell's voltage at the other. Whether the sensors work at 1.5 V isn't known: no output, a stuck one or one that stops short of the ends is a result too. Not a NiMH cell (1.2–1.3 V).
- Safer, if one is to hand: a fixed 1.8 V regulator (MCP1700-1.8, XC6206 marked 182, ME6211-1.8), which can't put out more than 1.8 V. Not an AMS1117-1.8: it needs a few mA of load to regulate.
- Also works: a red LED as a clamp, 3V3 → 1 kΩ → sensor supply, with the LED (anode up) from there to GND. Measure it first; it should be 1.7–1.9 V. The 1 kΩ limits the current to about 1.5 mA, even if the sensor is wired the wrong way round, but the voltage depends on the LED.

### Measure

| Measurement                                                 | How                                                   | Expect (reported)         | Result |
| ----------------------------------------------------------- | ----------------------------------------------------- | ------------------------- | ------ |
| Supply voltage with the sensor connected                    | V to G at the sensor                                  | 1.7–1.9 V                 |        |
| Sensor current                                              | meter on mA/µA in series with the sensor's supply pin | about 0.2 mA              |        |
| Output at centre                                            | output to ground                                      | about 0.8–1.05 V          |        |
| Output at one end of travel                                 | push the stick fully                                  | near 0 or near the supply |        |
| Output at the other end                                     |                                                       | the other one             |        |
| Output with the stick pressed down                          |                                                       | unchanged?                |        |
| Does the output stop short of 0 V or the supply (clipping)? | sweep slowly, watch the meter                         | some Hall sticks clip     |        |

- [ ] Repeat for the other sensor.
- [ ] Which sensor reads which direction (left/right, up/down), and which way the output rises.
- [ ] **Stop conditions:** current above 1 mA, a supply that sags below 1.6 V, or an output that doesn't move: disconnect and record it.

**Optional, if an oscilloscope is available:** the output at rest for noise and any switching ripple (some sensors are sampled, not continuous).

## Stage 4: ESP32-C3

The POG firmware has no C3 build yet (planned), so start with the standalone [test firmware](../firmware/tmr-bench-c3/) (under [First rig](#first-rig-one-stick-xy-and-the-rail-check)), then move to the POG firmware once it builds for the C3.

- Supply both sensors from the same 1.8 V divider (expect about 0.4–0.5 mA together; recheck its voltage with both connected).
- Outputs to two ADC1 pins (GPIO0–GPIO4 on the C3); record which.
- Attenuation: the stick's output tops out at about 1.8 V, so the ADC needs a range at least that high. Look up the C3's ranges for each attenuation in Espressif's documentation for your framework version, write down the range used and where it came from, and check that the ends of travel don't saturate.
- Record: raw counts at centre (and their spread over 10 s at rest), at each end of travel, and after returning to centre from each direction (does it come back to the same count?).

### First rig: one stick, X/Y and the rail check

The smallest useful setup, and the first one to build: the C3, the 1.8 V divider, the stick's two sensors (X and Y) and the rail check: three analog inputs, the 1.8 V rail, X and Y, and the stick's push button, with the pins of the [bench rig](#the-bench-rig-planned-not-built-yet) below so nothing moves when the INA219s and the ring are added. No INA219s, no ring, no external supply.

| C3 pin | Connects to                            | Why                                                 |
| ------ | -------------------------------------- | --------------------------------------------------- |
| 3V3    | top of the divider                     | the sensors' supply, through the divider            |
| GND    | bottom of the divider, both sensors' G | one ground for everything                           |
| GPIO0  | blue sensor S                          | X or Y (record which)                               |
| GPIO1  | green sensor S                         | the other axis                                      |
| GPIO4  | the 1.8 V point, through 1 kΩ          | the rail check                                      |
| GPIO5  | one side of the push switch            | the button; the other side to GND, internal pull-up |

**Why the rail check.** The sensors' outputs scale with their supply, and a divider isn't a regulator: its output moves a little with load and with the 3V3. Reading the 1.8 V point on its own pin and dividing each axis by it (ratiometric reading) cancels that drift. The 1 kΩ in series protects GPIO4 if the point is shorted to 3V3 or the pin is misconfigured; the ADC draws so little current that it barely changes the reading. Keep the rail check even after a 1.8 V regulator replaces the divider.

**Before the divider: the AAA-powered stick, read by the C3.** The stick stays on its AAA cell and 100 Ω (stage 3), and the C3, on USB, only reads it, so nothing on the C3 side can put more than the cell's voltage on the stick:

- AAA − to the C3's GND, and to both sensors' G. One shared ground, or the readings mean nothing.
- The 1 kΩ from the cell's side of the sensors' V (after the 100 Ω) to GPIO4, as the rail check.
- Blue S to GPIO0, green S to GPIO1; the switch to GPIO5 and GND, as below.
- Nothing from the C3's 3V3 goes to the stick. Expect `rail` about 1500 mV and `nx`, `ny` about 0.5 at centre: the same ratios as with the divider later, if the sensors work by ratio. Disconnect the cell when done, and before unplugging the C3's USB.

**Breadboard:**

![The first rig as built, on an upright breadboard: the stick's plate at the top, the ESP32-C3 at the bottom. Left rails − and +. Row 6 (both halves, joined by a yellow jumper) is the 1.8 V row: R1 100 Ω from the + rail, C1 10 µF and C2 100 nF up to the GND row 3, R2 down through rows 9 and 11 to the GND row 13 (100, 10 and 10 Ω), the stick's orange and white-orange V wires, and a 1 kΩ to row 9, which a purple jumper takes to GPIO4. Grey jumpers join rows 3 and 13 to the − rail. The stick's ground wires go to the − rail; blue S to row 15 and on to GPIO0, green S to row 17 and on to GPIO1; the black switch pair to the − rail and to row 19, then a pink jumper to GPIO5.](images/tmr-first-rig-breadboard-real.svg)

As built, on an upright breadboard, with each used row labelled. The drawing below is the same circuit laid out sideways, with numbered parts; its strip numbers differ from the row numbers here.

![Breadboard layout of the first rig. The C3's 3V3 and GND go to the top + and − rails. A red jumper takes 3V3 to strip 3; R1, 100 Ω, runs from strip 3 to strip 7. Strips 7 and 9 are joined by a yellow jumper and together are the 1.8 V point. From strip 9 the bottom resistor, 120 Ω built as 100 Ω, 10 Ω and 10 Ω in series through strips 13 and 16, goes to the − rail. C1, 10 µF, and C2, 100 nF, go from strips 7 and 9 to the − rail. A 1 kΩ crosses the centre gap from strip 9 to the bottom strip 9, and a purple jumper takes that to GPIO4. The stick's orange and white-orange wires go to strips 7 and 9, white-blue and white-green to the − rail, blue to bottom strip 20 and on to GPIO0, green to bottom strip 23 and on to GPIO1. The black switch pair goes to the − rail and to bottom strip 26, and on to GPIO5.](images/tmr-first-rig-breadboard.svg)

The numbered markers are the parts in build order, and the panel groups them by the bring-up steps below: fit markers 1–6 (the divider) and meter it (step 3) before fitting anything else. On a breadboard, the five holes a–e of each numbered strip are joined, as are f–j; the two halves aren't joined across the centre gap. The C3 is drawn off the board, with its pins by name only: its pin order isn't checked here, so find each pin on its silkscreen.

- The red + rail is 3V3 and the blue − rail is GND; the bottom rails aren't used.
- **The 1.8 V point is strips 7 and 9 (top half), joined by the yellow jumper, never a rail.** A sensor's V must never touch the + rail. The 1.8 V point needs more than five holes (R1, R2, C1, C2, the 1 kΩ and both sensors' V), hence two strips.
- The resistor colour codes in the drawing are for 4-band resistors. On 5-band (metal film, often blue), 100 Ω is brown-black-black-black, 10 Ω brown-black-black-gold and 1 kΩ brown-black-black-brown, each then a tolerance band. Check each with the meter anyway.
- If you build the 120 Ω another way (the table in stage 3), it still goes from strip 9 to the − rail; keep R1 from strip 3 to strip 7.
- The black switch pair can go either way round: the switch only joins its two sides, and it's isolated from the sensors and the frame (claims table).

**Bring-up, wired with USB unplugged.** The rail comes first: confirm it with the meter, then read it on GPIO4 and check the ADC against the meter, all before the stick is connected. From then on the test firmware reads three analog voltages, the rail, X and Y, and each step is recorded with both the meter and the firmware.

1. [ ] **Unpowered,** continuity: 3V3 to GND not shorted; the 1.8 V row not shorted to the + rail.
2. [ ] **Flash the test firmware** (below), with nothing else connected the first time.
3. [ ] **Rail, meter only:** the divider on the breadboard, the 1 kΩ to GPIO4 not yet connected, no stick. Power by USB and measure the 1.8 V row to GND (and the 3V3 pin, to compare with the table's 3.30 V). It should match the table above for the resistors used. **Stop if it's above 1.9 V.**
4. [ ] **Rail on the ADC:** USB unplugged, connect the 1 kΩ from the 1.8 V row to GPIO4. Power again: the firmware's `rail` should agree with the meter to within a few tens of mV. A known voltage near 1.8 V also checks the ADC's calibration and attenuation at the top of the stick's range. Until step 6, ignore `x` and `y`: their pins are unconnected and read noise.
5. [ ] **Stick power:** USB unplugged, connect both sensors' V and G. Power again: the rail should drop by no more than about 50 mV, on the meter and on `rail`.
6. [ ] **Signals:** USB unplugged, connect blue S to GPIO0 and green S to GPIO1. At rest each axis should read about 0.5 of the rail (reported centre: 0.8–1.05 V). Check X and Y with the meter too, at centre and at each end of travel.
7. [ ] **Push button:** USB unplugged, connect one switch wire to the − rail and the other to GPIO5. The firmware's `btn` should read 0 at rest and 1 while the stick is pressed down, including while it's tilted. Watch X and Y while pressing: the claims table expects them unchanged.

| Step           | 3V3 (meter) | Rail (meter) | `rail` (GPIO4) | X (meter) | `x` (GPIO0) | Y (meter) | `y` (GPIO1) | Notes |
| -------------- | ----------- | ------------ | -------------- | --------- | ----------- | --------- | ----------- | ----- |
| 3              |             |              | —              | —         | —           | —         | —           |       |
| 4              |             |              |                | —         | —           | —         | —           |       |
| 5              |             |              |                | —         | —           | —         | —           |       |
| 6, centre      |             |              |                |           |             |           |             |       |
| 6, X one end   |             |              |                |           |             |           |             |       |
| 6, X other end |             |              |                |           |             |           |             |       |
| 6, Y one end   |             |              |                |           |             |           |             |       |
| 6, Y other end |             |              |                |           |             |           |             |       |

Record the resistors used, the meter and its range, and the date, as for every result.

If anything gets warm or the rail jumps: unplug, and check the sensors' V wire first.

**Test firmware:** [firmware/tmr-bench-c3](../firmware/tmr-bench-c3/), a standalone PlatformIO project (not the POG firmware). Flash it over the C3's USB port:

```sh
cd firmware/tmr-bench-c3
pio run -t upload --upload-port /dev/cu.usbmodemXXXX
pio device monitor --port /dev/cu.usbmodemXXXX
```

It prints one line every 200 ms in fixed-width columns, under a header repeated every 20 lines, and lines starting with `#` as notes:

```
    rail      x      y      nx      ny  btn
    1617    659    681   0.408   0.421    0
    1617    661    680   0.409   0.421    0
# last 2 s  mean/spread mV   rail 1617/3     x  660/6     y  679/4
# travel     min..max mV      x    5..1527  (nx 0.003..0.889)  y    0..1329  (ny 0.000..0.817)
# button pressed
```

- `rail`, `x` and `y` are in mV (16 reads each, interleaved and averaged); `nx` and `ny` are each axis divided by the rail, so about 0.5 at centre whatever the supply.
- **Every 2 s:** the mean and spread (max − min) over those 2 s, which at rest is the noise; and the travel since the last reset, for the ends of travel. **Hold the button 2 s** to reset the travel.
- **Warnings** on each line: `!! RAIL HIGH` above 1900 mV (unplug), `rail low` below 1400 mV, and `no rail` below 1000 mV, where `nx` and `ny` aren't worked out (an unconnected pin floats at a few hundred mV).
- It has no console commands. Its pins are only ever inputs (the button's with its pull-up), so it's safe to flash with the rig connected.

- `analogReadMilliVolts()` applies the chip's factory calibration (the C3's ADC isn't linear); raw counts are still worth recording alongside.
- Use ADC1 pins only (GPIO0–GPIO4); ADC2 on the C3 isn't reliable for this. GPIO2 is a strapping pin, so it stays free.
- Watch `rail` while moving the stick: if it barely moves, the divider is good enough; if it swings, the ratio still corrects it, but move to a 1.8 V regulator.
- Later, in firmware: take the rest values at boot as centre and add a small dead zone (about ±0.02 to start; stage 5 measures what's needed).

### The bench rig (planned, not built yet)

![Wiring: the C3's 3V3 through 100 Ω and 120 Ω to GND makes the 1.8 V point, which feeds both sensors' V and, through 1 kΩ, GPIO4; blue S to GPIO0, green S to GPIO1, both G to GND](images/tmr-bench-stick-wiring.svg)

An ESP32-C3 Super Mini on USB for programming and the serial console, the stick on its 1.8 V divider, and optionally the LED ring on a separate supply, with two INA219 current monitors.

| C3 pin      | Connects to                    | Why                                                                                                                                                            |
| ----------- | ------------------------------ | -------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| GPIO0       | blue sensor S                  | ADC1                                                                                                                                                           |
| GPIO1       | green sensor S                 | ADC1                                                                                                                                                           |
| GPIO4       | 1.8 V rail, through 1 kΩ       | diagnostic: the test firmware warns above 1.9 V, and dividing each signal by it cancels supply drift (the Xbox measures its sticks against its own 1.8 V rail) |
| GPIO5       | push switch, other side to GND | the stick's button, internal pull-up                                                                                                                           |
| GPIO6       | I²C SDA                        | the INA219s                                                                                                                                                    |
| GPIO7       | I²C SCL                        |                                                                                                                                                                |
| GPIO10      | LED ring DI, through 330 Ω     |                                                                                                                                                                |
| GPIO2, 8, 9 | nothing                        | read at boot (8 also drives the on-board LED, 9 is the BOOT button)                                                                                            |

GPIO3 is left free for a second stick. With two sticks, ADC1 runs out: the rail check would move elsewhere or stay a bench-only extra.

- **INA219 #1** on the ring's 5 V feed: voltage and current, and whether brightness changes pull the supply down.
- **INA219 #2** on the stick's 1.8 V feed, after the divider: a second measurement of the rail, to cross-check GPIO4, and the sensors' current (reported about 0.2 mA each). With the module's 0.1 Ω shunt it reads in steps of about 0.1 mA, coarse for this; average the readings, or swap in a 1–10 Ω shunt (10 Ω gives steps of about 1 µA and drops about 5 mV).
- Wire each INA219 high side: supply → VIN+ → shunt → VIN− → load. Power both from the C3's 3V3, so their I²C pull-ups hold the lines at 3.3 V. Bridge A0 on one, so they sit at 0x40 and 0x41.

### Power and safety with an external supply

![Wiring of the add-ons: GPIO10 through 330 Ω to the ring's DI; INA219 #1 on the C3's 3V3, GND, GPIO6 SDA and GPIO7 SCL, with the power board's 5 V through VIN+ and VIN−, a 1 A fuse and a 1N5819 to the ring's 5V, a 470–1000 µF capacitor at the ring; the ring's GND straight to the power board's GND, and one thin wire from the C3's GND to the power board's GND](images/tmr-bench-addons-wiring.svg)

The LED ring runs from a separate power board (12 V in, 5 V and 3.3 V out) while the C3 stays on the computer's USB. Only ground and the data line should join the two sides.

**Always, even for a quick PoC:**

- [ ] **Never join the two supplies.** The power board's 5 V does not go to the C3's 5V pin (on the Super Mini it is the USB 5 V, so it would feed back into the computer's port or the other way). Don't use the power board's 3.3 V on the C3 side either.
- [ ] **One shared ground, with the ring's current kept off USB:** the ring's GND goes straight to the power board's GND, and one thin wire joins the C3's GND to it. Connect the grounds before the data wire.
- [ ] **The 330–470 Ω resistor on the data line,** next to the C3's pin: it limits the current if the ring is unpowered while the C3 sends data.
- [ ] **Power the INA219 modules from the C3's 3V3,** not 5 V.
- [ ] **12 V off while wiring;** don't plug it in live.
- [ ] Keep the ring's brightness low until its supply current has been measured.

**Good practice, fine to skip for a quick PoC:**

- [ ] Measure DC and AC volts between the two grounds before joining them; expect close to 0 V. A wall adapter's output can float at tens of volts AC through its filter capacitor: harmless to touch, but it can damage a pin if the data wire meets first.
- [ ] A 470–1000 µF capacitor across the ring's 5 V and GND, at the ring.
- [ ] A diode (1N5819 or 1N4001) in series with the ring's 5 V, so it runs at about 4.3 V and reads 3.3 V data reliably. Without it, the ring may flicker or show wrong colours; a 74AHCT125 level shifter is the proper fix.
- [ ] A 1 A fuse or self-resetting fuse in the ring's 5 V line.
- [ ] A USB isolator (ADuM3160-based) between the computer and the C3: nothing on the bench can then reach the computer. It supports the C3's full-speed USB, so flashing and the console work as normal.

## Stage 5: compare with the DIY module

The same rig, the same C3, the same test firmware and sampling rate, and the method in [joystick-options.md](joystick-options.md#suggested-comparison-method). The potentiometer module runs at 3.3 V, so its attenuation will differ: record both.

| Measure                                               | DIY potentiometer module | K-SILVER TMR |
| ----------------------------------------------------- | ------------------------ | ------------ |
| Supply and current                                    |                          |              |
| ADC attenuation used                                  |                          |              |
| Raw range (counts, end to end)                        |                          |              |
| Noise at rest (spread of counts over 10 s)            |                          |              |
| Return to centre (spread over 10 returns)             |                          |              |
| Dead zone needed for no drift                         |                          |              |
| Linearity (output against stick angle, if measurable) |                          |              |
| Feel, size, ease of mounting                          |                          |              |

## Cross-check on a controller

To confirm the supply voltage and the pinout by a second method: measure an original stick in a working Xbox controller, from the solder joints on the back of the board. Name the sensor joints by the corner where the two rows meet, the middle, and the far end, which reads the same from either side of the board.

1. **Ground reference** (unpowered, continuity): a grounded metal part (such as the RF shield can) to the USB connector's shell or the battery's negative contact.
2. **Ground joints** (unpowered, continuity): the ground reference to each of the 6 sensor joints.
3. **Voltages** (powered by USB or batteries, DC volts, black lead on the ground reference): each sensor joint; for the signal joints, at centre and at each end of travel.

Controller: Xbox One S, model 1708 (2026-12-13).

Rows are named as on the wire plate, by position with the push switch behind the stick: **row A** to the left of the stick (where the K-SILVER stick's blue sensor is), **row B** in front (its green sensor). On this controller, the stick by the A/B/X/Y buttons has a blue and a teal sensor, and the stick by the D-pad two teal ones; one of the two has been replaced.

| Stick        | Row | Corner joint | Middle joint | Far-end joint |
| ------------ | --- | ------------ | ------------ | ------------- |
| by A/B/X/Y   | A   |              |              |               |
| by A/B/X/Y   | B   |              |              |               |
| by the D-pad | A   |              |              |               |
| by the D-pad | B   |              |              |               |

### What the board's underside shows (photo, 2026-12-14)

From a photo of the 1708's board from behind, both sticks' joints in view. Not measured, so treat sizes as rough:

- **No holes for locating pegs** under either stick: only vias between the joints. This agrees with the K-SILVER stick having no pegs, and suggests the pegs in arcsiz's model aren't on the real part.
- **The frame legs are soldered** on four large rectangular pads, one at each corner of the stick.
- **The spacing agrees with the footprint.** Scaled from the 2.5 mm pin pitch, the legs are about 12.6 mm apart across and 9.9 mm along (footprint: 12.5 and 9.9), and the switch's pins about 6.4 mm apart (footprint: 6.3). The sensor rows' distance from the axis doesn't scale reliably from the photo.
- **A SOT-23 part marked "304" (U11), with C37,** sits beside one stick. It isn't identified. If a stick's supply joint is connected to one of its pins, it may be the 1.8 V regulator (iFixit names U8).
- **Test points** near the sticks: TP63, TP64, TP68, TP69 and TP103 by one stick, and TP22 and TP5 by the other. Their nets aren't known.

### Test points (unpowered, continuity)

If a test point connects to a stick joint, the powered measurements can be taken on the test point, away from the stick's pins. For each test point near a stick, check continuity to each of that stick's sensor joints (corner, middle, far end), and to U11's three pins.

| Test point | Stick | Connects to |
| ---------- | ----- | ----------- |
|            |       |             |

## Claims and their status

| Claim                                                                                     | Status                                                            | Evidence                                                                                                                                          | Confirmed by |
| ----------------------------------------------------------------------------------------- | ----------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------- | ------------ |
| Same footprint as the original Xbox stick                                                 | measured                                                          | all 14 pins through the test plate, 2026-12-10                                                                                                    |              |
| Blue sensor: Bl1 supply, Bl2 output, Bl3 ground                                           | measured twice (diode mode); ground position matches a controller | table in stage 2: on the pins 2026-12-10, through the wires 2026-12-13; same pattern both times, including the capacitor charging from Bl1 to Bl2 |              |
| Pin-hole wires make contact (blue sensor)                                                 | measured                                                          | all six pairs read through the wires, none near 0 mV (no shorts), 2026-12-13                                                                      |              |
| Green sensor: Gr1 supply, Gr2 output, Gr3 ground                                          | measured (diode mode); ground position matches a controller       | all six pairs, 2026-12-13: the blue sensor's pattern, including the capacitor charging from Gr1 to Gr2                                            |              |
| Supply about 1.8 V                                                                        | reported                                                          | Xbox One teardown (original potentiometer sticks on 1.8 V); readings in a video of the PS5 version                                                |              |
| About 0.2 mA per sensor                                                                   | reported                                                          | video of the PS5 version; a seller's listing                                                                                                      |              |
| Output about 0 to 1.8 V, about 0.8–1.05 V at centre                                       | reported                                                          | video of the PS5 version                                                                                                                          |              |
| Push switch: SW1+SW4 one side, SW2+SW3 the other; pressing joins them                     | measured                                                          | continuity, 2026-12-13: SW1–SW2 open at rest, closed pressed; SW2–SW3 and SW1–SW4 joined (taken to be at rest)                                    |              |
| The two sensors share no supply or ground; grounds and switch are isolated from the frame | measured                                                          | continuity, 2026-12-13: Bl1–Gr1, Bl3–Gr3, each ground to the frame, SW1 to the frame: all open                                                    |              |
| Ground at each row's far end (controller)                                                 | measured                                                          | Xbox One S (1708): continuity to ground on both sticks, 2026-12-13                                                                                |              |
| Signal in the middle of each row (controller)                                             | measured, one row                                                 | original stick, resistance changes with the stick at the middle joint only, 2026-12-13                                                            |              |
| Tolerates 3.3 V                                                                           | unknown: don't test                                               |                                                                                                                                                   |              |

## Log

Dated entries, newest last: what was done, with what, and what came out (no names needed: git records who committed). Link photos from here.

- **2026-12-10:** footprint plate printed; all 14 pins go through. Diode-mode readings on the blue sensor (stage 2 table).
- **2026-12-13:** this method written. Stage 1 started: wires threaded through the footprint plate's pin holes for the blue sensor, held by the stick's own pins. A wire plate with grooves and pin names designed from that, and a clamp plate that screws under it to hold the wires while the stick is moved. Both printed and assembled the same day with four M3 screws: the stick sits flat, and all 8 wires are in (Ethernet pairs on the sensors, a separate black twisted pair on the switch). Which colour went on which green and switch pin: to be recorded in the wire table. Diode mode through the three wires (stage 2 table): the same pattern as on 10 Dec, Bl3 lowest to both other pins (457 and 437 mV), so the wires make contact and the likely pinout holds. Of the other readings, most are 1–15 % higher than on 10 Dec (Bl3 → Bl1 is lower); whether the same meter took both sets wasn't recorded. Bl1 → Bl2 starts at 1515 mV and goes over range within about 1 s (the meter shows a lone "1" for over range), as on 10 Dec: a capacitor between supply and output, or across the supply, charging through the meter.
- **2026-12-13:** green sensor, diode mode through the wires, first three pairs: Gr3 → Gr2 472, Gr3 → Gr1 439, Gr2 → Gr1 672 mV. The same pattern as the blue sensor (457, 437, 685), so likely Gr1 supply, Gr2 signal, Gr3 ground: both supplies at the corner where the sensors meet, both grounds at the far ends. The reverse three: Gr1 → Gr3 1175, Gr2 → Gr3 1460, Gr1 → Gr2 1400 rising to over range, again as on the blue sensor (1215, 1500, 1515 rising). Likely pinout for both sensors: supply at the shared corner, signal in the middle, ground at the far end. The wire plate's green row relabelled V, S, G to match.
- **2026-12-13:** wire colours: orange Bl1, blue Bl2, white-blue Bl3; **white-green Gr1** (supply), green Gr2, **white-orange Gr3** (ground); a black pair on the switch. The green sensor's two white wires are the other way round from the suggested table (first reported as matching it, corrected after the moving-stick check below). Check the colours against the pins before powering.
- **2026-12-13:** push switch, continuity through the black pair on SW1 and SW2: open at rest, closed when pressed. Also SW2–SW3 joined and SW1–SW4 joined (taken to be at rest, as on a usual 4-pin tactile switch): so SW1+SW4 (front) and SW2+SW3 (back) are the two sides, and any front pin with any back pin makes the button. Still to check: that it stays closed when pressed while tilted.
- **2026-12-13:** continuity: Bl1–Gr1 (supplies) open, Bl3–Gr3 (grounds) open, each ground to the metal frame open, SW1 to the frame open. Each sensor needs its own supply and ground wire; on a board they can be joined.
- **2026-12-13:** moving-stick contact check, unpowered, diode mode across the blue pair (red on white-blue, black on blue): 457 mV, steady through the stick's full travel. The clamp holds the blue sensor's contacts.
- **2026-12-13:** moving-stick check across the green signal and the wire thought to be ground: 1444 mV (red on white-green, black on green, so Gr1 → Gr2) and 672 mV with the leads swapped (Gr2 → Gr1), both matching the morning's readings once the colours were corrected (above). Steady while moving.
- **2026-12-13:** green ground → signal through the wires (red on white-orange, Gr3; black on green, Gr2): 471 mV, against 472 in the morning. Confirms the corrected colours.
- **2026-12-13:** opened an Xbox One S controller (model 1708, from the battery-compartment label) with its original sticks, to measure the supply and pinout on a real board: see [Cross-check on a controller](#cross-check-on-a-controller). It shows an earlier repair (a bodge wire under Kapton tape near the middle of the board).
- **2026-12-13:** controller, unpowered continuity to ground: the stick's frame legs are grounded on the board, and so is each sensor row's far-end joint (away from the corner where the rows meet), on both sticks. Matches the K-SILVER stick's ground at Bl3 and Gr3.
- **2026-12-13:** controller, original (unmodified) stick, unpowered, resistance from a middle joint to an end joint while moving the stick: about 4.5 kΩ at centre, 1.0 kΩ at one end of travel, 7 kΩ at the other. The middle joint is the wiper (signal), as on the K-SILVER stick. Still to note: which row and which end joint, the end-to-end resistance, and whether the two rows' corner joints are joined (a shared supply).
- **2026-12-13:** the green sensor's two white wires swapped at the plate to match the suggested table: white-orange now on Gr1 (supply), white-green on Gr3 (ground). Both sensors now follow one rule: orange or white-orange is supply, the solid colour is signal, the white-striped sensor colour is ground. Rechecked after the move, diode mode by colour: white-green → green 472, white-green → white-orange 439, green → white-orange 672 mV, exactly the morning's values for Gr3 → Gr2, Gr3 → Gr1 and Gr2 → Gr1.
- **2026-12-18:** a separate divider write-up (1 kΩ and 1.2 kΩ, rail check on GPIO3) merged into this method. Its values were too high for the sensors' current, and GPIO3 is kept for a second stick, so stage 3 keeps 100 Ω and 120 Ω and the rail check stays on GPIO4 through 1 kΩ. Added from it: the capacitors, the breadboard layout and bring-up, and the test sketch, now under [First rig](#first-rig-one-stick-xy-and-the-rail-check). Also added: dividers built from 100, 220 and 10 Ω, for when there's no 120 Ω. A breadboard drawing of the first rig added, with the capacitors and the stick's push button (GPIO5, internal pull-up).
- **2026-12-18:** test firmware for the C3 (`firmware/tmr-bench-c3`) in place of the inline sketch: rail, X, Y and the button every 200 ms, 2 s noise and travel summaries, and warnings. Built and flashed to the bench C3 (esptool: ESP32-C3 QFN32, revision v0.4, 4 MB embedded flash); with nothing connected, the pins read 100–450 mV of noise, so a rail below 1000 mV counts as unconnected. Added: the AAA-cell supply for a first powered test, and reading the AAA-powered stick with the C3.
- **2026-12-19:** wire plate v2 printed in PETG and PLA: its 1.4 mm pin holes closed to pinholes in both. A hole gauge (`hole-gauge` part) and wire plate v3 followed: 1.6 mm pin holes chamfered at the top and leaning outward, raised labels, no peg holes, slots for cable ties. v3 printed in PLA (0.15 mm layers): pins and wires go through together. Cable ties over the stick's frame hit the thumbstick cap's skirt when it tilts, so they can't stay there.
- **2026-12-19:** the second replacement stick (grey frame, orange and black sensors; sold as an "Xbox 3rd-generation Hall stick") is stamped **GINFULL** on the frame, with a "G" logo on the orange sensor (seen in photos; the maker not looked up). It fits wire plate v3, so it has the same footprint as the K-SILVER stick; all eight wires in (both sensors and the switch). Its pinout is not measured yet: repeat the stage 2 diode readings before powering it. Held down by bending the frame legs' tabs out into the plate, with hot glue to go in the leg pockets.

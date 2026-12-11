# Joystick module evaluation

The objective is not simply to find the highest nominal ADC resolution. The complete human interface matters: mechanical feel, repeatability, electrical stability and usable range.

## Candidate classes

- Conventional potentiometer joystick modules.
- TMR replacement modules for Xbox controllers.
- TMR replacement modules for PlayStation controllers.
- Hall-effect modules.
- Other repair/replacement or DIY mechanisms.

Do not assume that modules marketed for different controller generations have compatible pinouts, supply requirements or transfer functions.

## Electrical tests

- Supply current and voltage.
- Output voltage range on both axes.
- Centre voltage and centre drift.
- Noise at rest.
- Repeatability after returning to centre.
- Monotonicity and linearity.
- Hysteresis between outward and return sweeps.
- Cross-axis coupling.
- Effective resolution after noise and filtering.
- Behaviour at the mechanical limits.

## Mechanical / human-interface tests

- Force required to leave centre.
- Force/displacement curve across travel.
- Return-to-centre feel and consistency.
- Stick height, cap shape and grip.
- Range of motion and mechanical stops.
- Perceived smoothness, friction, looseness and fatigue.
- Suitability for the intended robot-control task.

## Suggested comparison method

Use the same fixture, supply, ADC backend, sampling rate and calibration procedure for each candidate. Repeat tests across several units where possible. Keep raw data so later filtering or calibration changes can be evaluated without repeating every physical test.

## Findings: K-SILVER TMR stick for Xbox controllers

The first TMR candidate on the bench, a replacement stick for Xbox controllers with "K-SILVER" stamped on its metal frame. Each fact below says how it was found. Nothing here was taken from a datasheet: none has been found.

### Construction (seen on the part)

- It's built like the original potentiometer stick, with through-hole pins, so it is meant as a drop-in replacement. There's no ribbon cable and no separate controller board.
- Each axis is a separate sensor in its own housing, with 3 pins, where the original has a potentiometer: one green, one blue. The green sensor is at the opposite end from the push switch.
- The push switch has 4 pins. The metal frame has 4 legs that solder through the board.

### Size (calipers)

| Across | This stick | Original, from the model below |
|---|---|---|
| Blue sensor's outer face to the opposite side | 18.1 mm | about 17.7 mm |
| Green sensor's outer face to the push-switch side | 20.4 mm | about 20.6–21.2 mm |

### Footprint (from a model of the original; checked on this stick)

Taken from a measured model of an original Xbox stick, ["Joystick" by arcsiz](https://www.thingiverse.com/thing:3372106) (CC BY), with the stick's axis at 0,0, seen from above:

- Two rows of 3 sensor pins at 2.5 mm pitch: one 8.93 mm to the left of the axis, one 8.93 mm in front of it.
- The switch's 4 pins in a 6.3 × 4.8 mm rectangle behind the stick, and the 4 frame legs at ±6.25 / ±4.95 mm.
- Plastic locating pegs under the body; the pins stand about 3.5 mm below it.

The groups aren't on a common 2.54 mm grid, so the stick doesn't fit perfboard. **This stick has the same footprint as the original:** all 14 pins (6 sensor, 4 switch, 4 frame legs) went through a printed test plate with holes at these positions, and the body sat on the plate (the footprint test in [hardware/stick-holder/](../hardware/stick-holder/), printed 2026-12-10).

### Pinout (multimeter readings; not yet confirmed by powering it)

Diode-mode readings on the blue sensor, with its pins named by what they're next to: **G** at the green-sensor end, **M** in the middle, **S** at the push-switch end. Readings are in mV; "OL" means the meter went over range.

| Red (+) | Black (−) | Reading |
|---|---|---|
| S | M | 400 |
| S | G | 600 |
| M | G | 600 |
| G | S | 1200 |
| M | S | 1400 |
| G | M | rises to OL (a capacitor charging) |

S conducts to both other pins at the lowest readings, the usual sign of a ground pin. G receives current from both of the others, the usual sign of a supply pin. That gives this **likely pinout**:

| Pin | Likely function |
|---|---|
| G (green-sensor end) | supply |
| M (middle) | output |
| S (push-switch end) | ground |

That matches a potentiometer's layout, with the output (wiper) in the middle and the two outer pins as the ends. The green sensor hasn't been measured yet. Confirm it there, then by powering a sensor, before relying on this pinout.

### Supply and output (reported for the PlayStation version; not yet measured here)

From the video [A Budget TMR Joystick K-Silver Delivers the Goods](https://www.youtube.com/watch?v=UG9aZgA79vU), Metal Plastic Electronics, 2024. It tests the DualSense (PlayStation) version, which has similar 3-pin sensor housings:

- Inside a sensor: a small board carrying the 3 pins, one chip with 6 pads marked "5E" / "WM", and small capacitors.
- Current: **about 207–234 µA per sensor**, as shown on the meter. GuliKit quotes 0.1–0.3 mA for its TMR sensors ([iFixit](https://www.ifixit.com/News/115707/tmi-about-tmr)).
- Output at centre: **about 0.83–1.05 V**, and about 0 V with the magnet away. The response test shows an output swing of about 0 to 1.8 V.
- The supply voltage is never shown. The readings point to about **1.8 V**, the supply the controllers are believed to use. Don't apply 3.3 V until a datasheet or a measurement shows the chip tolerates it.

### Consequences for POG

- **Bench supply without a 1.8 V source:** feed 3V3 through a 1 kΩ resistor to a red LED, and connect the sensor across the LED. The LED holds about 1.7–1.9 V (measure it first), and the resistor limits the current to about 1.5 mA, even with the sensor wired backwards.
- **On a board:** one 1.8 V regulator can supply both sticks.
- **ADC:** an output of 0–1.8 V suits the ESP32-S3's 6 dB attenuation, which reads up to about 1.75 V and is the most linear part of its range. Check whether the output clips at the ends of travel, as reported for some Hall sticks ([Arduino forum](https://forum.arduino.cc/t/gulikit-hall-sensor-based-joysticks-wtih-arduino/1061401)).
- **Controller firmware:** iFixit notes that aftermarket Hall/TMR sticks misbehave in some Xbox controller firmware unless resistors are added ([iFixit](https://www.ifixit.com/Wiki/Technical_Information_%28Series_Controller_1914%29)). That may mean the outputs need a load; check this when the stick is powered.
- **Cost:** see the comparison below.

### Cost against a potentiometer module

Prices checked on 2026-12-10, in South African rand, VAT included:

| Option | Stick | Extra parts | Mounting |
|---|---|---|---|
| Potentiometer module ("XY Joystick Module", [DIY Electronics](https://www.diyelectronics.co.za/store/input/220-xy-joystick-module.html)): two 5 kΩ potentiometers, a push switch and a 5-pin 2.54 mm header, as listed | R12 | none: runs from 3.3 V | plugs into a breadboard or jumper wires |
| TMR replacement stick for Xbox or PlayStation controllers | R75 or more (from a survey of shop listings; no single listing recorded here) | a 1.8 V regulator and two capacitors, shared by both sticks: a few rand | through-hole and not on a 2.54 mm grid: a custom board, or a printed holder and hand wiring |

The TMR stick costs at least 6 times as much, about R150 or more for a pad with two sticks against R24. The extra parts add little to that; mounting adds more, in parts and in time. In return it has no wiper wearing a track (the usual cause of drift and noise as a potentiometer stick ages), and draws about 0.23 mA per sensor against about 0.66 mA through a 5 kΩ potentiometer at 3.3 V.

**Proposal (not yet agreed):** support both rather than choose one.

- **Reference build:** the potentiometer module, at 3.3 V with the ADC at 12 dB attenuation. The cheapest and easiest to wire.
- **Upgrade:** the TMR stick, at 1.8 V with the ADC at 6 dB, in the [stick holder](../hardware/stick-holder/) or, later, on a small adapter board with the same 5-pin header as the potentiometer module.
- **Firmware:** a setting for each stick's ADC range, so both work with the same firmware. The calibration already measures each stick's centre and range.
- **Evidence:** measure both on the same rig, using the method above, to see whether the upgrade is worth the difference.

### Holder: where it stands (parked, 2026-12-11)

Test prints in [hardware/stick-holder/](../hardware/stick-holder/), and what they showed:

- **Footprint plate:** fits (see above).
- **Shell:** the stick comes up through it as intended, but sits loose; the deck is 1 mm above the stick's frame and could clamp it instead.
- **Solder-test plate with grooves:** the grooves are too narrow for a soldering iron's tip, and only about 0.5 mm of pin comes through the 3 mm plate.
- **Pin sleeves (Mill-Max style, as in the CYD keypad case), so the stick plugs in:** a 1.8 mm bore holds the sleeves even at the sensors' 2.5 mm pitch, but the stick's flat blade pins are loose in them (the sleeves are made for pins 0.64–0.9 mm across). The stick falls out when held upside down, and contact can't be trusted.

Not pursued for now: every route needs either fiddly hand soldering to small pins or a custom board, which adds to the cost difference above. If it's picked up again, the next steps would be soldering to the 1.6 mm footprint plate (about 2 mm of pin exposed) or a small adapter board.

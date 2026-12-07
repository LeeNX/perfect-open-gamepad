# The journey: why build when you can buy?

A good commercial gamepad costs less than many hobby electronics kits, and a "pro" controller from a major brand has had years of engineering behind it. This project is not expected to beat either on price or polish.

The point of this project is the journey. By building a controller from a development board and loose modules, we expect to learn:

- what each part of a gamepad actually does, and what it costs;
- where commercial controllers spend their engineering effort and money;
- which "pro" features make a real difference, and which are mostly marketing;
- where an open, repairable and configurable design is genuinely better.

This page is a living document. Update it as measurements, costs and lessons come in.

## How this project works

In the DIY spirit, this project follows three rules:

- **Parts on hand first.** Progress is made with the parts already in the [hardware inventory](hardware-inventory.md). A new part is bought only when the existing ones have been tried and a specific gap is documented. Its cost and the reason for buying it go in the cost-tracking table below.
- **Low cost, open research.** Measurements, raw data, mistakes, abandoned approaches and spending are all published, not only the results that worked. Showing how a decision was reached is as important as the decision itself.
- **Open to feedback.** Suggestions, corrections and better approaches are welcome at any stage, including "you don't need that part" and "another project already solved this". See [contributing](../CONTRIBUTING.md).

These rules will sometimes make progress slower than buying the ideal part straight away. That trade-off is intentional: working within constraints is part of learning what a controller really needs.

## What commercial controllers get right

Much of what a commercial controller provides only becomes visible when you try to build one yourself.

### Economies of scale
- Custom chips, moulded shells and assembled PCBs are cheap per unit only at volume. Injection-mould tooling alone typically costs tens of thousands of US dollars, which is affordable only when spread over very large production runs.
- Components are bought at volume pricing, often well below hobby or single-unit pricing.
- A single integrated PCB replaces the development boards, breakout modules and wiring a prototype needs.

### Ergonomics and mechanical design
- Shell shape, weight balance, button travel, trigger feel and stick tension are refined over many product generations and user studies.
- Buttons, D-pads and sticks are tuned for consistent feel across millions of units.
- This is one of the hardest things for an open project to match, and the easiest to underestimate.

### Certification and compliance
- Radio and electromagnetic compliance for each market (for example FCC and CE).
- Bluetooth SIG qualification, which costs several thousand US dollars per product.
- USB-IF membership for an official USB vendor ID.
- Battery safety and transport certification.
- Console licensing and authentication, which open projects generally cannot obtain.

### Firmware, testing and support
- Low, consistent latency; reliable pairing and reconnection; tuned power management and battery life.
- Production test fixtures, quality control, firmware updates, warranty and customer support.

### Feel features
- Rumble tuned to the shell, and in newer controllers voice-coil haptics and adaptive triggers. These need dedicated drivers, mechanical integration and a lot of tuning.

## What "pro" controllers add

Pro and enthusiast controllers generally add some combination of:

- back paddles or extra remappable buttons;
- trigger stops or hair-trigger modes;
- swappable sticks, caps, D-pads and faceplates;
- adjustable stick tension;
- Hall-effect or TMR sticks to reduce drift;
- higher wired and wireless polling rates and lower latency;
- onboard profiles and companion configuration software;
- longer-lasting or replaceable batteries.

Part of this project's purpose is to measure some of these claims rather than accept them. For example: how much real difference does a TMR stick make compared with a potentiometer stick, once noise, centre drift and calibration are taken into account? See [joystick options](joystick-options.md).

## Where an open DIY controller can win

- **Repairability:** standard parts, documented wiring and no glued shells.
- **Transparency:** calibration, dead zones, response curves and HID reports are all visible and adjustable.
- **Adaptability:** odd layouts, one-handed or accessibility designs, robot control profiles, and extra axes or sensors.
- **Longevity:** firmware that can be maintained after a manufacturer stops supporting a product.
- **Learning:** every compromise is visible and documented.

## Cost tracking

Record what this project actually costs, so the comparison with commercial controllers is based on real numbers. Include parts that were bought and later abandoned, because they are part of the real cost of the journey.

| Date | Item | Qty | Unit cost | Source | Already on hand? | Why needed | Used in final design? |
|---|---|---|---|---|---|---|---|
| | | | | | | | |

Also note, roughly, time spent per phase. Engineering time is the largest hidden cost of any controller, commercial or not.

## Comparison references

Pick one or two commercial controllers as reference points, and measure them with the same methods used for this project where possible:

| Controller | Price paid | Stick type | Latency (measured) | Battery life | Repairability notes |
|---|---|---|---|---|---|
| | | | | | |

## Lessons learned

Add dated entries as the project progresses: what surprised us, what turned out harder or easier than expected, and what we now understand about why commercial controllers are built the way they are.

- **2026-12-07: first PoC flashed.** A BLE + USB gamepad ran within a day, using only the dev board and its on-board LED and BOOT button; nothing was wired. Open libraries (ESP32-BLE-Gamepad, TinyUSB, NimBLE) and the HIL project's command style did most of the work. The time went into tooling quirks: the core's USB library missing a dependency, unreliable reads over the CH340 serial port, and the board staying in the bootloader after flashing. Commercial controllers hide all of this behind a production line and a single integrated board.

## Related

- [Acknowledgements, credits and inspiration](acknowledgements.md): the open projects this journey builds on.
- [Project plan](project-plan.md)

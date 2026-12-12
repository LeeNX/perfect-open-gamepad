# Perfect Open Gamepad (POG)

<img src="docs/logo/pog-mark.svg" width="156" alt="The POG mark: a gamepad outline open at the top, radar arcs above the opening, and an orbit ring behind">

A breadboard-first, open DIY gamepad/controller project centred on an ESP32-S3 development board. The initial goal is a reliable, configurable BLE HID controller, with USB HID treated as a planned extension rather than a blocker.

This is as much a learning journey as a build: a way to understand what goes into a gamepad, and what commercial and "pro" controllers actually give you for their price. See [the journey](docs/journey.md).

**[POG Workbench](docs/workbench-tour.md):** set up and test the gamepad from a web page, over USB or Bluetooth, with nothing to install: calibrate the stick, line up the LED ring, chart the Bluetooth signal, change settings and update the firmware. It has a demo mode, so you can try it without a board.

[![The POG Workbench's Bluetooth signal card: a chart of signal strength over five minutes in green, amber and red bands](docs/images/wb/wb-card-signal.png)](docs/workbench-tour.md)

This repository is a **planning and prototyping starter**, not a verified hardware design. Board pinouts, joystick module wiring, motor specifications and USB connector routing must be confirmed before building.

## Where to find it

| Where | What's there |
|---|---|
| [GitHub](https://github.com/LeeNX/perfect-open-gamepad) | `main` and the release tags. |
| [GitLab](https://gitlab.com/leet/perfect-open-gamepad) | `main` and the release tags. |
| [POG Workbench on GitHub Pages](https://leenx.github.io/perfect-open-gamepad/) | The WB from `main`, ready to use, with its demo board. |
| [POG Workbench on GitLab Pages](https://perfect-open-gamepad-176e4e.gitlab.io/) | The same. |

To take part, see [CONTRIBUTING.md](CONTRIBUTING.md).

## Project principles

- Work with parts already on hand first. Buy new parts only when a real gap is found, and record why.
- Keep costs low, and keep the research transparent: publish measurements, dead ends and costs along with the successes.
- Stay open to feedback and suggestions. See [contributing](CONTRIBUTING.md).
- Prove the input and BLE HID path on a breadboard before designing a PCB.
- Keep hardware backends interchangeable where practical.
- Reuse the existing [ESP32 BLE Gamepad HIL](https://github.com/LeeNX/ESP32-BLE-Gamepad-HIL) for host-side HID observation and testing rather than duplicating it.
- Make measurements and calibration repeatable.
- Do not assume all Xbox/PlayStation TMR replacement modules share a pinout or electrical characteristics.
- Defer battery power, adaptive triggers and haptics until the basic controller is stable.

## Initial hardware inventory

Known to be available or under consideration:

- ESP32-S3 N16R8 development board with two USB-C connectors (exact board schematic still needs checking).
- ADS1115 external ADC.
- PCF8574 GPIO expander.
- MPU6050 IMU.
- TMR replacement joystick modules intended for Xbox and PlayStation controllers; exact models and pinouts not yet confirmed.
- Unidentified motors, potentially reusable for later haptics.
- Other GPIO-expander and joystick options may be available.

See [hardware inventory](docs/hardware-inventory.md).

## First milestone: progress

1. **Done:** identify the ESP32-S3 board and map its USB connectors ([hardware inventory](docs/hardware-inventory.md#esp32-s3-board-verified-details)).
2. **Done for the "JoyStick" breakout:** its pinout, supply and output range, measured ([hardware inventory](docs/hardware-inventory.md)). The TMR replacement sticks are still to identify.
3. **Half done:** two axes read with the ESP32's own ADC; the ADS1115 is still to try.
4. **To do:** record noise, centre stability, range and sample rate in a repeatable way.
5. **Done:** calibrated axes and buttons over BLE HID, and over USB HID too ([firmware](firmware/poc-gamepad/README.md)).
6. **To do:** exercise the gamepad with the [ESP32 BLE Gamepad HIL](https://github.com/LeeNX/ESP32-BLE-Gamepad-HIL) project.

## Credits and inspiration

This project builds on the work of many open gamepad, firmware and library projects, including GP2040-CE, Alpakka, PhobGCC, Hand Held Legend, ESP32-BLE-Gamepad, Bluepad32 and TinyUSB. See [acknowledgements](docs/acknowledgements.md) for the full list and what each one taught us. If you need a finished open controller today, one of those projects is likely a better fit.

## At a glance

![The two ports: "COM" for the console, logs, flashing and updates; "USB" for the gamepad](docs/images/board-ports.svg)

![Wiring: buttons 2–5 to GPIO11–14 and GND, optional stick and LED ring](docs/images/poc-wiring.svg)

More detail: [firmware README](firmware/poc-gamepad/README.md) (wiring, flashing, console) and [how firmware updates work](docs/firmware-updates.md#standard-update). The drawings show pins by name; the board's physical layout isn't confirmed yet.

## Repository layout

- `firmware/poc-gamepad/` — BLE + USB HID gamepad proof of concept (PlatformIO)
- `hardware/demo-tray/` — a printable, gamepad-shaped demo tray that holds the parts (OpenSCAD; sizes not yet verified)
- `LICENSE`, `LICENSING.md`, `LICENSES/` — licences and how they apply
- `CHANGELOG.md`, `RELEASE.md`, `VERSION` — what changed in each release, and how releases are made
- `docs/development-setup.md` — tools and setup on Windows, Linux and macOS
- `docs/firmware-updates.md` — firmware updates (Bluetooth, USB), slots, rollback and board recovery
- `docs/firmware-update-research.md` — research notes on updates: what was tried and measured, and open questions
- `docs/planned-features.md` — host slots (quick reconnect), LED ring displays, power measurement, secondary buttons
- `workbench/` — POG Workbench (WB), the browser tool for setting up and testing the gamepad (Web Serial / Web Bluetooth): live state, test controls, calibration, settings
- `docs/images/` — drawings (SVG): wiring, ports, update flow
- `docs/command-set.md` — console commands and HIL protocol compatibility
- `docs/journey.md` — why build when you can buy; costs and lessons learned
- `docs/build-log.md` — photos of the build as it's made
- `docs/acknowledgements.md` — open projects credited as inspiration
- `docs/project-plan.md` — phases and deliverables
- `docs/architecture.md` — modular firmware architecture
- `docs/breadboard-prototype.md` — safe proof-of-concept sequence
- `docs/first-stick.md` — checklist for wiring the first stick to the test rig and calibrating it
- `docs/hardware-inventory.md` — known parts and information gaps
- `docs/joystick-options.md` — joystick evaluation criteria
- `docs/related-projects.md` — HIL and robot project integration
- `docs/decisions/README.md` — decision log template

## Licence

Software (firmware, POG Workbench, tools) is under GPL-3.0-or-later, documentation and drawings under CC-BY-SA-4.0, and future hardware designs under CERN-OHL-S-2.0. Credit it as "Perfect Open Gamepad (POG) by C.Lee Taylor and contributors". Commercial licences are available on request. See [LICENSING.md](LICENSING.md) for the details, the third-party components and the project name.

## Status

Planning and early prototyping. A BLE + USB HID proof-of-concept firmware runs on the ESP32-S3 board and passes end-to-end checks over USB and BLE on macOS, driven from a serial debug console. No production pinout, BOM or PCB layout is included yet.

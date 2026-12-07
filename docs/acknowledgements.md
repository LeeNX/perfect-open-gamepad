# Acknowledgements, credits and inspiration

This project is very young and very much a work in progress. It exists because many people have already built open controllers, firmware and libraries, and published what they learned. Most of what we know about building a good gamepad comes from reading their code, schematics, issues and write-ups.

This page credits those projects. It also points newcomers to them, because for many needs one of them is already a better answer than this repository.

> **Status of reuse:** as of this writing, no code, schematics or CAD from the projects below has been copied into this repository. The PoC firmware depends on some of them as libraries (marked **Used** below); they are fetched at build time, not stored here. Where that changes, the specific files, upstream commit and licence will be recorded here and in [LICENSING.md](../LICENSING.md). Check each project's own licence before reusing anything from it; several use copyleft licences (GPL/LGPL), and some hardware repositories have no clearly stated licence.

## Complete open controllers

These are full, working controllers. They show what "finished" looks like: ergonomics, enclosures, calibration, configuration tools, documentation and community support.

| Project | What it is | What we take from it |
|---|---|---|
| [Alpakka](https://github.com/inputlabs/alpakka_firmware) by Input Labs ([PCB](https://github.com/inputlabs/pcb)) | Open-source RP2040 controller with gyro aiming, 3D-printable shell and a configuration app | A complete open hardware, firmware and enclosure stack is achievable, and gyro input deserves first-class treatment |
| [PhobGCC](https://github.com/PhobGCC/PhobGCC-SW) ([hardware](https://github.com/PhobGCC/PhobGCC-HW)) | Replacement GameCube controller board using Hall-effect stick sensing | Careful stick calibration, linearisation and measurement-led design matter more than raw ADC resolution |
| [Hand Held Legend](https://github.com/HandHeldLegend) ([HOJA firmware](https://github.com/HandHeldLegend/HOJA-LIB-RP2040)) | Open firmware and hardware behind several retro-style and modern controllers | Shared firmware across many controller designs, and how to handle multiple host protocols |
| [Flatbox](https://github.com/jfedor2/flatbox) by jfedor2 | Low-profile, hitbox-layout fightstick | A small, focused, well-documented open hardware design is very valuable |

## Gamepad firmware

| Project | What it is | What we take from it |
|---|---|---|
| [GP2040-CE](https://github.com/OpenStickCommunity/GP2040-CE) | Multi-platform gamepad firmware for RP2040 boards | Low-latency input handling, many host modes, a web-based configurator and a strong community process |
| [Santroller](https://github.com/Santroller/Santroller) | Firmware for using various microcontrollers as game controllers | Supporting many microcontrollers and controller types from one codebase |
| [HID Remapper](https://github.com/jfedor2/hid-remapper) by jfedor2 | Programmable adapter for USB input devices | Configurable mapping between physical inputs and HID reports, useful for our logical-control layer |

## Libraries and stacks we expect to use or learn from

| Project | Relevance |
|---|---|
| [ESP32-BLE-Gamepad](https://github.com/lemmingDev/ESP32-BLE-Gamepad) by lemmingDev | BLE HID gamepad library for the ESP32. **Used** by the PoC firmware (0.8.x); its NuS examples and wire contract shaped our BLE console |
| [NuS-NimBLE-Serial](https://github.com/afpineda/NuS-NimBLE-Serial) by Ángel Fernández Pineda | Nordic UART Service over NimBLE. **Used** by the PoC firmware for the BLE debug console. Licensed CC BY 4.0 |
| [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) by h2zero | Lightweight BLE stack used by many ESP32 HID projects |
| [TinyUSB](https://github.com/hathach/tinyusb) | Open USB stack; the likely route to native USB HID on the ESP32-S3 |
| [Bluepad32](https://github.com/ricardoquesada/bluepad32) by Ricardo Quesada | Host-side Bluetooth gamepad support for ESP32 and Pico W; useful for understanding how commercial pads behave as BLE/Classic devices |
| [BlueRetro](https://github.com/darthcloud/BlueRetro) by darthcloud (archived) | Bluetooth controller adapter for retro consoles; a deep reference on controller protocols |
| [Arduino Joystick Library](https://github.com/MHeironimus/ArduinoJoystickLibrary) | Early, widely used USB HID joystick library for ATmega32U4 boards; many DIY controllers started here |

## Later-phase inspiration

| Project | Relevance |
|---|---|
| [OpenFFBoard](https://github.com/Ultrawipf/OpenFFBoard) | Open force-feedback interface for DIY simulation devices; a reference for later haptics and motor-control experiments |

## The wider community

Beyond the repositories listed here, much of the practical knowledge comes from controller repair and modding communities, fightstick builders, stick-drift investigations, and people who publish teardowns and measurements of commercial controllers. Their work is a large part of how we learn what the commercial products get right.

## Missing a project?

If you know of an open gamepad, controller or input project that should be credited here, please open an issue or pull request. Include a link, a one-line description and what makes it relevant. Credit is welcome even for projects that only influenced an idea.

# Licensing

Copyright © 2026 C.Lee Taylor and contributors.

The Perfect Open Gamepad (POG) is open: you may use, study, change, share and build it, **including commercially**, as long as you **give credit** and **share your changes under the same terms** when you pass them on. Each kind of material has the standard copyleft licence for that kind of work.

| Material | Licence | Full text |
|---|---|---|
| Software: the firmware (`firmware/`), the POG Workbench (`workbench/`), tools and scripts | GNU General Public License v3.0 or later (`GPL-3.0-or-later`) | [LICENSES/GPL-3.0-or-later.txt](LICENSES/GPL-3.0-or-later.txt) |
| Documentation, drawings and images, research notes, test data | Creative Commons Attribution-ShareAlike 4.0 International (`CC-BY-SA-4.0`) | [LICENSES/CC-BY-SA-4.0.txt](LICENSES/CC-BY-SA-4.0.txt) |
| Hardware designs, when there are some: schematics, PCB layouts, enclosures and other CAD | CERN Open Hardware Licence v2, Strongly Reciprocal (`CERN-OHL-S-2.0`) | [LICENSES/CERN-OHL-S-2.0.txt](LICENSES/CERN-OHL-S-2.0.txt) |

If a file doesn't fit clearly into one row, or carries its own licence header, the header takes precedence. New source files should carry an SPDX header where the format allows, for example:

```
SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
SPDX-License-Identifier: GPL-3.0-or-later
```

### What the copyleft means in practice

- **Sharing changes back.** If you distribute the firmware, the WB or the tools (or a product containing them), changed or not, you must offer the corresponding source code under the GPL, with your changes. The same goes for changed documentation under CC BY-SA and for hardware made from changed designs under CERN-OHL-S. Changes you keep to yourself and don't distribute stay yours.
- **Selling.** You may sell boards, kits or services built on POG under these terms. Credit the project, pass the same freedoms on to your customers, and don't use the project's name as your product's name (see [The name](#the-name)).

## Credit

When you share, publish or build on this work, credit it as:

> Perfect Open Gamepad (POG) by C.Lee Taylor and contributors

and link to the source repository. For hardware built from these designs, CERN-OHL-S also asks you to keep the licence notice and to mark the product with the source location where practical.

## Commercial licences

The open licences above stay available to everyone. If they don't suit you, for example because you want to ship changed firmware in a product without publishing your changes, a separate commercial licence can be arranged with the copyright holder. Open an issue on the project, or contact the maintainer, to discuss it. Contributions are accepted on terms that allow this (see [CONTRIBUTING.md](CONTRIBUTING.md#licensing-your-contribution)).

A commercial licence covers this project's own material only. Third-party parts keep their own terms (below), which a commercial licensee must still meet.

## The name

"Perfect Open Gamepad", "POG" and "POG Workbench" name this project. The licences above cover the work, not the name. You may say truthfully that your product is "based on", "compatible with" or "a fork of" the Perfect Open Gamepad. Please don't use the name, or one easily confused with it, as the name of your own product, fork or business, or in a way that suggests the project endorses you, without permission from the maintainer. Unchanged builds of a release may keep the name.

## Third-party material

Third-party software keeps its own licence. The PoC firmware is built with these libraries, fetched by PlatformIO at build time ([`platformio.ini`](firmware/poc-gamepad/platformio.ini)) and contained in the firmware images that releases distribute:

| Component | Licence | Notes |
|---|---|---|
| [ESP32-BLE-Gamepad](https://github.com/lemmingDev/ESP32-BLE-Gamepad) | MIT | |
| [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) | Apache-2.0 | |
| [NuS-NimBLE-Serial](https://github.com/afpineda/NuS-NimBLE-Serial) by Ángel Fernández Pineda | CC BY 4.0 | Used unchanged for the Bluetooth console (Nordic UART Service). CC BY requires this credit. |
| [Adafruit NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel) | LGPL-3.0 | Anyone distributing firmware, under any licence, must let users replace this library, for example by providing the object files or source to relink. |
| [Arduino core for ESP32](https://github.com/espressif/arduino-esp32) and ESP-IDF | LGPL-2.1-or-later and Apache-2.0 | |
| Espressif Bluetooth and radio libraries | Espressif's own terms, closed source | Part of every ESP32 firmware. They are treated as system libraries for the GPL, as is usual for ESP32 projects; this hasn't been tested in court. |

Development tools (PlatformIO, Prettier, ESLint, ruff and the others in [`package.json`](package.json) and [`scripts/check.sh`](scripts/check.sh)) are used to build and check the project but aren't part of what it distributes.

Record the source and licence of any new third-party material next to it, and check that it is compatible with the licence of the part of the project it goes into.

## Notes

- Some of this project was written with AI coding assistants ([AGENTS.md](AGENTS.md)). In some countries, material made largely by AI may not be protected by copyright at all; the licences apply to the extent that it is.
- This file is a summary, not legal advice; the licence texts govern.

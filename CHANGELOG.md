# Changelog

All notable changes to the Perfect Open Gamepad (POG) project are recorded here: the PoC firmware, the POG Workbench (WB), the tools and the docs. The format is [Keep a Changelog](https://keepachangelog.com/en/1.1.0/); versions are [SemVer](https://semver.org/). A release is a `vX.Y.Z` tag, made with `scripts/release.sh` (see [RELEASE.md](RELEASE.md)); the firmware built from it reports that version.

This is still a proof of concept: while the version is 0.x, anything can change between releases, including console commands, reply formats and the settings stored on the board; changes like that are called out here. The promise below starts with a later release, which will say so. The WB has its own version too (`workbench/version.js`), shown on its page.

What a bump will mean, once that promise starts:

- **major:** a change that breaks something people rely on: a console command's meaning or reply format, the settings stored on the board, or the firmware update format.
- **minor:** new features (commands, settings, WB panels) that keep the above working.
- **patch:** fixes and documentation.

Add a line under `[Unreleased]` with each change that matters to someone using the project; `scripts/release.sh` moves them into the new version.

## [Unreleased]

### Added

- **SInput over Bluetooth:** `blemode sinput` makes the Bluetooth gamepad an [SInput](https://github.com/HandHeldLegend/SInput-HID) one, which SDL3 games and Steam recognise without a driver; the player number the host sends shows on the LED ring's player mode. Switching takes a restart and a fresh pairing; the board asks each host to pair as it connects, without which a Mac stalls at "Connecting" (checked: macOS pairs, and SDL3 sets the player number and RGB). In the WB's Settings card as "Bluetooth gamepad type" (WB 0.13.0). `RGB?` shows the colour the host sent, in the HIL's format; `poc_check.py --link sinput` checks the reports.
- **Bluetooth connection log:** `# ble: ...` console lines for connect, pairing, encryption, report subscriptions and disconnect reasons.
- **Bluetooth hosts: names, allow and ban lists:** `HOSTS?` lists every host the board knows (paired, connected, on a list or named) with its signal; `HOST LABEL` names one, stored on the board; `HOST FORGET` deletes one host's pairing. `ALLOW`, `BAN`, `UNBAN`, `BAN?` and `IDENT?` work as on the HIL: only allowed hosts may connect, banned ones are disconnected and their pairing dropped. All in the WB's new **Bluetooth hosts** card (WB 0.14.0).
- **WB:** settings the board's firmware doesn't have are greyed out and never sent, so a newer WB works with older firmware.
- **TMR stick:** first findings on a K-SILVER TMR stick for Xbox controllers (`docs/joystick-options.md`): construction, size, footprint, a likely pinout from multimeter readings, and the reported 1.8 V supply and about 0.23 mA per sensor, none of it yet confirmed by powering the stick; a price comparison with a potentiometer module (R12 against R75 or more) and a proposal to support both; and test prints towards a holder for it (`hardware/stick-holder/`): footprint (fits), pin grids, a solder-test plate, a pin-sleeve socket plate and a shell. The holder is parked: the stick's flat pins don't grip the sleeves, and soldering to them is fiddly. A research update: the Xbox One controller's sticks run on a 1.8 V rail (iFixit teardown), the stick is probably a K-Silver JS13 Pro/Pro+, and open breakout boards exist for PS5-footprint sticks. A bench method and log (`docs/tmr-stick-bench.md`) so others can repeat each measurement and confirm or contradict it: wires on the pins (new `wire-plate` and `wire-clamp` prints hold each wire against its pin, with no soldering to the stick; the plate's second version has clearer labels, grooves for the switch wires' ends and pockets to glue or solder the frame legs; a third version, after the second printed with its pin holes closed, has raised labels that all read one way, chamfered and slightly slanted pin holes, slots for cable ties to hold the stick down, and a smaller outline, with a hole gauge to print first to set the pin-hole size), unpowered and 1.8 V measurements (1.8 V from a resistor divider), an ESP32-C3 test with wiring diagrams and a safety checklist for powering an LED ring from a separate supply, notes from a photo of the controller board's underside (no peg holes, leg and switch spacing, nearby test points) with a table for test-point continuity, a first rig (one stick's X and Y, a check of the 1.8 V rail on its own ADC pin, and the push button) with two breadboard drawings (as built, and numbered), step-by-step bring-up and test firmware for an ESP32-C3 (`firmware/tmr-bench-c3`: rail, X, Y and button readings with noise and travel summaries), a first powered test on one AAA cell, 1.8 V dividers built from common resistor values, and a comparison with the potentiometer module.

### Fixed

- **`CLEARBONDS` and `FACTORYRESET` really remove pairings:** they failed silently while the board was advertising (always), because the Bluetooth controller won't change its address list then; they now stop advertising while they delete. A stale pairing could stop a host that had forgotten the board from pairing again. `SAVE` no longer logs a core error about a missing old key.

### Changed

- **Updates on the LED ring:** the progress arc is green for an update over the COM serial port and blue over Bluetooth. Its last LED lights only when the last byte is in, and then the white LED makes one last lap instead of circling while the image is checked, which looked stuck.

## [0.1.0] - 2026-12-12

**AI help:** 32 commits since v0.0.1 record AI tokens: input 3,192, cache-write 3,833,887, cache-read 223,709,717, output 1,049,502 (claude-haiku-5-5, claude-opus-5-5). Tokens, not money: see AGENTS.md.

The first release since the proof of concept first ran: a sixth button and stick direction settings, a cleaner USB descriptor, an LED ring you can set up and test from the WB (status, Bluetooth signal, player number, and firmware updates shown as they happen), Bluetooth signal strength (RSSI), and a WB with a demo board you can try in the browser without hardware, now on GitHub and GitLab Pages. On the hardware side, a printable demo tray holds the parts. Console commands, settings and formats can still change in later 0.x releases.

### Added

#### The gamepad

- **Stick button:** a sixth button on GPIO17, for the stick's push switch, over USB and Bluetooth; the WB shows and presses six buttons (WB 0.7.0). A host paired over Bluetooth before this change may need to forget and pair the board again to see the sixth button.
- **Stick direction:** settings to reverse the X or Y axis and to swap them (`invx`, `invy`, `swapxy`), with tick boxes in the WB's calibration panel, whose plot then follows the output's direction; the panel also shows the live output and labels the dead zones on the plot; they are kept in downloaded settings files.
- **USB descriptor:** over USB the board now declares only what it has, six buttons and X/Y, with the stick as 16-bit values instead of 8-bit; gamepad testers no longer show 32 buttons and 10 axes. `tools/poc_check.py` reads the new report.
- **Device identity:** Bluetooth's device information now gives the model ("POG PoC"), the firmware version as firmware and software revision, the hardware profile (`pog/poc esp32s3`) and the board's MAC address as serial number, in place of the library's placeholders; over USB, the device version is the last release (0.0.1). A host paired over Bluetooth before this change may show the old values until the board is forgotten and paired again.
- **Bluetooth:** the board remembers up to 8 paired hosts instead of 3.

#### LED ring

- **LED ring setup without rebuilding:** the ring is now turned on and lined up with settings instead of build flags: `ring` (fitted or not), `ringoff` (the LED at 12 o'clock) and `ringrev` (the chain runs anticlockwise), kept in downloaded settings files. `RING?` reports the ring, and `RING <index> [<r> <g> <b>]` / `RING OFF` light one LED for 15 s to test it. A new LED ring card in the WB shows the ring as a clock face: click an LED to light it, step through them, chase clockwise, and set which LED is at the top (WB 0.9.0). The console now accepts five words per command (was four).
- **LED ring modes:** a `ringmode` setting chooses what the ring shows: `status` (as before), `signal` (an arc from 12 o'clock, longer for a stronger Bluetooth signal, green, amber or red), `player` (the player number, 1–4 LEDs at 12, 3, 6 and 9 o'clock) or `off`. `PLED <0-4>` sets a player number for testing until a host sends one, and `PLED?` reads it in the HIL's format. Chosen in the WB's LED ring card (WB 0.10.0).
- **Updates on the LED ring:** while a firmware update arrives, the ring fills with a blue arc as it progresses, with a white LED running round; it turns green when the image is checked, blinks red if the update fails or is aborted, shows the 15 s trial after the restart in amber, then green when the new firmware is kept, or alternate red LEDs if it rolled back. In every ring mode.
- **Bluetooth signal (RSSI):** `STATS?` now has the HIL's `rssi=` field, and `RSSI?` lists the signal of every Bluetooth link and the smoothed weakest one. A new Bluetooth signal card in the WB charts it over the last 5 minutes, with the ring's colour bands, and downloads it as CSV, for range tests (WB 0.10.0).

#### Console

- **Console:** `LED ON|OFF` and `LED <r> <g> <b>` override the on-board LED and the ring until the next other command, and `TASKS?` lists each FreeRTOS task's CPU share and stack headroom; both as on the ESP32 BLE Gamepad HIL.

#### POG Workbench

- The WB links back to the project (GitHub, GitLab, releases and the WB tour) at the top and bottom of the page, so people opening a shared Pages link can find the rest.
- **WB demo mode and tour:** **Try the demo (no board)**, or `?demo` in the address, connects the WB to a simulated board in the page, so it can be tried without hardware. A [tour of the WB](docs/workbench-tour.md) with screenshots of every card, linked from the README; `workbench/tools/screenshots.sh` retakes them from the demo with headless Chrome (WB 0.11.0).
- **WB on the web:** the WB is published from `main` on [GitHub Pages](https://leenx.github.io/perfect-open-gamepad/) and [GitLab Pages](https://perfect-open-gamepad-176e4e.gitlab.io/), so it can be opened, or its demo tried, without running a server (`scripts/build-pages.sh`, `.github/workflows/pages.yml`, GitLab's `pages` job).

#### Hardware and build

- **First stick:** a checklist for wiring and calibrating the first stick (`docs/first-stick.md`), and an `esp32s3-rig` build with the stick and LED ring turned on.
- **Demo tray:** a quick-to-print, gamepad-shaped open tray (OpenSCAD, `hardware/demo-tray/`) that holds the board (sunk in a well, antenna out of the back, straight USB-C cables under the plate, held by two cable ties), the joystick breakout (headers towards the front), four buttons and a mini breadboard, with a three-piece, support-free holder for the LED ring above the board; pin names engraved underside for the board and the joystick wires, a "JOYSTICK" label; most part sizes not yet verified, with fit-test and label-test prints.
- **Dupont gang holder:** a test model (OpenSCAD, `hardware/dupont-holder/`) that holds a row of six Dupont jumper housings as one block on a 2.54 mm header and clamps their wires, with a screwed lid on M3 heat-set inserts; sizes not yet verified, with a fit-test print for the row clearance and the insert hole. The build log notes why: cheap jumpers work loose from the pins, and are held on with hot glue while testing for now.
- **Logo:** the POG mark, an open gamepad outline with radar arcs above its opening and an orbit behind it (a nod to LeeNX), as SVG files in `docs/logo/` and at the top of the README; the WB uses it as its favicon and beside its title (WB 0.8.0); the demo tray (v5) has it engraved in the right grip, drawn in OpenSCAD (`hardware/logo/pog-mark.scad`), with a `logo-test` print to check that its lines print cleanly.
- **Build log:** a dated photo log of the build (`docs/build-log.md`), starting with the demo tray in use and the stick's button.

#### Project

- **Licence headers:** every source file carries an SPDX licence header, and `scripts/check.sh` checks for them.
- **AI help in the release notes:** `scripts/release.sh` adds the AI tokens recorded in the commits since the last release (`scripts/ai_tokens_total.py`) under the version's heading.
- **Checked console replies:** the firmware's console replies go through `printTo()`, which the compiler checks against its format string; with `-Werror=format`, a reply whose values don't match its format fails the build instead of crashing the board, as `SETTINGS?` once did.

### Changed

- **Console, for scripts:** commands take up to five words (was four), so a command with an extra word, such as `LED 1 2 3 4`, is now `ERR args` rather than having the word dropped. `STATS?` ends with `rssi=`, and `SETTINGS?` has the new `ring`, `ringoff`, `ringrev` and `ringmode` keys.
- **README:** where to find the project (`main` and the release tags on GitHub and GitLab, and the hosted WB), and the first milestone's progress.
- **Hardware inventory:** a photo of the parts box, and entries for the joystick breakout, a loose stick, the 4×4 keypad and an expansion board, from their labels; close-ups of the joystick breakout with its header pin order and potentiometer marking.
- **First stick:** wiring for the joystick breakout's three 3-pin headers, the switch on GPIO17, and the meter readings: VCC and GND joined across the headers, the X potentiometer about 8.6 kΩ, the switch to GND with its own 10 kΩ pull-up.
- **WB docs:** the testing notes now record the WB's use with the real board over both links (WB 0.6.4).
- **WB docs:** browsers on macOS: Opera works over "COM" and Bluetooth, Firefox over "COM" only; no others tested yet (WB 0.7.1).

### Fixed

- **WB console:** with "Show polling" unticked, replies to the newer polled commands (`RING?`, `RSSI?`, `PLED?`) no longer fill the log (WB 0.11.0).

## [0.0.1] - 2026-12-08

### Added

- **PoC firmware** for an ESP32-S3 N16R8 dual USB-C board: a gamepad over USB and Bluetooth LE at once (5 buttons, one analogue stick), with the on-board RGB LED showing the link, and an optional 12-LED ring.
- **Console** over USB serial ("COM") and Bluetooth (NUS), following the ESP32 BLE Gamepad HIL's serial protocol, with access levels and PINs for Bluetooth.
- **Settings** stored on the board: Bluetooth name, output mode, LED, PINs and more, with `SET`/`GET`/`SAVE`/`DEFAULTS`.
- **Stick calibration:** centre and range capture, dead zones, response curve, and `CAL SET` to restore a saved calibration.
- **Firmware updates** over "COM" and Bluetooth, keeping settings: two firmware slots, a 15-second trial, and automatic rollback if new firmware crashes or hangs. `SLOTS?`, `BOOT`, `FW?` and the `OTA …` commands; `tools/fw_update.py` from the command line.
- **POG Workbench (WB) 0.6.3**, a browser page for setting up and testing the gamepad over Web Serial or Web Bluetooth: device and firmware details, firmware slots and installing updates (with time taken and time left, and clear notice of the restart and reconnect; a warning when unsaved settings such as PINs would be lost in the restart), live state, stick calibration, test controls, a pattern simulator, settings with download, compare and restore, and the console with log download.
- **Docs:** development setup for Windows, Linux and macOS; firmware updates and research notes; the command set and HIL compatibility; planned features; wiring, ports and update-flow drawings.
- **Licensing:** GPL-3.0-or-later for the firmware, WB and tools; CC-BY-SA-4.0 for documentation and drawings; CERN-OHL-S-2.0 for future hardware designs. Commercial licences are available from the copyright holder; see `LICENSING.md`.
- **Name:** the project is now the Perfect Open Gamepad (POG), and the browser tool the POG Workbench (WB). The board is "POG PoC" over Bluetooth and USB (manufacturer "Perfect Open Gamepad"); the firmware profile is `pog/poc` with marker `POGFW1:`; settings are stored under `pog`; downloaded files and release files are named `pog-…`. Boards running earlier test builds can't update to this over the air and start with default settings: flash the factory image over "COM", remove the old Bluetooth pairing, then restore settings from a downloaded file (the WB still reads the old `open-gamepad-settings` files).
- **CI** on GitHub, Gitea and GitLab: formatting, lint and unit tests on every push, firmware builds on request, and releases from version tags.

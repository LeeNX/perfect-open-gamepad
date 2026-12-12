# POG Workbench (WB)

A browser page for setting up and testing the PoC gamepad; see the [tour with screenshots](../docs/workbench-tour.md). It talks to the firmware's console ([command set](../docs/command-set.md)), over USB or Bluetooth, with nothing to install.

- **Device:** name, firmware, active link, uptime, temperature, memory, reports sent, access level.
- **Firmware:** running version and its status (on trial, kept, or flashed directly), a warning after a rollback, and both firmware slots with their versions and states; admins can start the other slot (`BOOT`). **Install firmware** (admin): choose a `firmware.bin`; the page checks it is this project's firmware for this board (its identity marker), sends it to the spare slot, checks the board's copy (`OTA SUM`), installs it, reconnects after the restart (the connection drops while the board restarts; the page says so and reconnects by itself) (over Bluetooth by itself, unlocking again with the PIN used this session, held in memory only) and follows the 15 s trial to "kept" or "rolled back". Under the progress bar: the time so far and, while sending, about how long is left; at the end, the total time. Over Bluetooth it uses the board's update data service (writes without response), over "COM" the console. Same steps as `tools/fw_update.py`; see [firmware updates](../docs/firmware-updates.md).
- **Live state:** buttons and stick position, as being sent to the host.
- **Stick calibration:** capture centre and range, tune the dead zones, shape and curve with sliders, and see the raw readings, calibrated range, dead zones and response curve. A "simulate a stick" section injects raw readings, so all of this works before a stick is wired.
- **LED ring:** the ring as a clock face, each LED labelled with its place on the chain (0 = first after DI). Click an LED to light it for 15 s, or step through them with Previous and Next; **Chase clockwise** lights 12 o'clock in green, then each position in turn, to check the direction. **Lit LED is 12 o'clock** and **Chain runs anticlockwise** line up a mounted ring; **Ring fitted** turns it on or off. **Shows** chooses what the ring displays (status, Bluetooth signal, player number, or nothing), and **Test player** sets a player number to try the player display. Testing needs control level; the settings need admin, and **Save** keeps them.
- **Bluetooth signal:** the signal strength (RSSI) of each Bluetooth link as the board receives it, and a chart of the weakest link over the last 5 minutes, shaded in the same green, amber and red bands as the ring's signal display, with its lowest, highest and average. **Download CSV** saves the samples (`pog-rssi-<time>.csv`), for range tests. Connect over "COM" for a range test, so the page's own Bluetooth link isn't one of those measured.
- **Test controls:** press buttons and move the stick from the page, without wired inputs.
- **Simulator:** moves the stick (circle, figure of eight, square, sweeps, spiral, wander, snap to directions) and presses buttons (chase, bounce, binary count, pairs, random, quick taps, blink) by itself, at an adjustable speed. Either list can be set to change every 10 seconds, on its own or both together. A plot shows where the simulator is steering (dot and trail) and what the board reports it is sending (ring), and lights show the buttons it presses. Needs control level. Its commands are hidden from the console log unless "Show polling" is ticked.
- **Settings:** edit, apply, save, reset to defaults, reboot, factory reset; set the Bluetooth console PINs. A yellow note shows while there are applied changes not yet saved: they, PINs included, are lost when the board restarts, also after a firmware update. **Download settings** saves a JSON file (`pog-settings-<time>.json`) read fresh from the board: settings, calibration, firmware and slots, device ID, and the board's raw replies. PINs are never included; the board only reports whether each one is set. **Compare or restore from a file…** opens one of these files and lists each setting on the board next to the file's value, differences first; tick the ones to restore (admin level), then **Save on the board** to keep them. The stick calibration can be restored too (`CAL SET`), but it belongs to one stick, so only restore it to the same board. PINs are compared (set or not) but never restored.
- **Access:** unlock control or admin level over Bluetooth with a PIN.
- **Console:** the raw command log, and a box for typing commands. **Download log** saves everything shown this session (up to 20,000 lines) with a timestamp per line, as `pog-log-<time>.txt`; tick "Show polling" first to include the polling traffic.

## Run it

The WB from `main` is hosted on [GitHub Pages](https://leenx.github.io/perfect-open-gamepad/) and [GitLab Pages](https://perfect-open-gamepad-176e4e.gitlab.io/): open either one, with nothing to install. To run your own copy instead (for example a branch):

Web Serial and Web Bluetooth need a desktop browser that has them: **Chrome, Edge or Opera** (both links), or **Firefox** for "COM" only (it has no Web Bluetooth); and only on `localhost` or `https://` pages. See the testing notes below for what has been tried.

```sh
cd workbench
python3 -m http.server 8000
```

Open <http://localhost:8000>, then:

- **Connect over USB serial (COM):** pick the board's "COM" port (CH340, e.g. `cu.usbserial-…`). Opening the port restarts the board; the page waits for it. You have full (admin) access.
- **Try the demo (no board):** connects to a simulated board inside the page (`demo-board.js`), which answers the same commands with a stick moving by itself and a Bluetooth signal that wanders, so every card can be tried without hardware. Opening the page with `?demo` at the end of the address starts it straight away. Firmware installs, restarts and factory resets aren't simulated.
- **Connect over Bluetooth (NUS):** pick "POG PoC". Access starts at the `nusdefault` level (read-only by default); enter the control or admin PIN under **Access** to do more. The PIN is accepted only once the board is paired with this computer, so the link is encrypted.

## Files

- `index.html`, `styles.css`, `app.js`: the page.
- `stick-cal.js`: a JavaScript copy of the firmware's calibration maths (`lib/stick_cal`), for drawing the response curve. Keep the two in step.
- `ota-client.js`: firmware update steps (marker check, send over the console or the Bluetooth data service, verify, install), with no DOM use, so it can be tested in Node against a simulated board.
- `settings-file.js`: reads a downloaded settings file, compares it with the board, and gives the commands to restore it (testable in Node).
- `version.js`: the WB's version (`WB_VERSION`), shown next to the title and written into downloaded logs and settings files. Bump it with every WB change: minor for features, patch for fixes.
- `ring.js`: a JavaScript copy of the firmware's LED ring layout maths (`lib/ring_map`): clock positions, the signal display, and parsing `RING?` and `RSSI?`. Keep the two in step.
- `hosts.js`: parsing `HOSTS?` for the Bluetooth hosts card, and the label rules the firmware uses.
- `demo-board.js`: the demo's simulated board: the console commands the page uses, answered in the firmware's reply formats (testable in Node). Keep it in step with the firmware's console.
- `tools/screenshots.sh`: takes the screenshots in [`docs/images/wb/`](../docs/images/wb/) for the [tour](../docs/workbench-tour.md), using the demo board and headless Chrome. `?shot=<card id>` shows just that card, set up to show something. Run it after changing a card.
- `simulator.js`: the simulator's stick and button patterns, as plain functions of time (testable in Node).
- `console-client.js`: the protocol client (line framing, one command at a time, reply matching, parsing) and the Web Serial and Web Bluetooth transports. It has no browser dependencies apart from the transports, so it can be tested in Node.

## Testing status

- `console-client.js` was tested in Node against a simulated firmware (split replies, interleaved logs and greetings, timeouts, parsing), and against the real board over "COM" (all commands the page uses).
- The page was smoke-tested in headless Chrome against a simulated serial port: connect, live state, button press and stick slider, and the calibration panel (centre and range capture, sliders, simulated stick).
- `stick-cal.js` gives the same output as the board for injected readings, with calibration, dead zone and curve set.
- Used in Chrome on macOS with the real board, over Web Serial ("COM") and Web Bluetooth (NUS): connecting and reconnecting, the PINs, settings, and firmware updates over both links, including the restart and reconnect at the end of an update (December 2026, WB 0.6.x).
- Other browsers on macOS, as reported by the maintainer (December 2026, WB 0.7.0): **Opera** connects over both links, "COM" and Bluetooth (NUS); **Firefox** connects over "COM" but not over Bluetooth (NUS). No other browsers tested yet.
- **Not yet tested with a real stick** (the calibration panel) or on other operating systems.

## Planned

- **WebHID:** a vendor-defined HID interface on the "USB" port, carrying the same commands, so the page can work without the "COM" port (for a future PCB without the CH340).
- **Calibration with a real stick:** the panel is ready; it needs testing once a stick is wired.
- **Firmware recovery:** a "Recover a board" section using Espressif's esptool-js, which works on a blank or broken board but erases settings. See [firmware updates and recovery](../docs/firmware-updates.md).

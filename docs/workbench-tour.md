# A tour of the POG Workbench

The POG Workbench (WB) is the Perfect Open Gamepad's set-up and test tool: one web page, with nothing to install, that talks to the gamepad over USB serial or Bluetooth. Everything the gamepad can be asked or told goes through the same console commands the firmware documents ([command set](command-set.md)), so the page is also a live view of what the firmware does.

The screenshots below are taken on the WB's **demo board**, a simulated gamepad inside the page, so they can be redone whenever the WB changes (`workbench/tools/screenshots.sh`). You can try the demo yourself without hardware: open the [WB on GitHub Pages](https://leenx.github.io/perfect-open-gamepad/?demo), or run it yourself (see [its README](../workbench/README.md#run-it)), and press **Try the demo (no board)**, or open it with `?demo` at the end of the address.

![The whole WB page, scaled down: device and firmware cards at the top, then stick calibration, test controls, the LED ring, Bluetooth signal, settings, the simulator and the console](images/wb/wb-page.png)

## Device and firmware

![The Device card: name, firmware, active link, uptime, temperature, free memory, reports sent and access level](images/wb/wb-card-device.png)

**Device** sums up the board: its Bluetooth name, firmware, which link a host is using (USB or Bluetooth), how long it has been running, its temperature and free memory, how many reports it has sent, and your access level.

![The Firmware card: version and status, the two firmware slots with their versions and states, and the install section](images/wb/wb-card-fw.png)

**Firmware** shows the two firmware slots: the board runs from one and keeps the other as a fallback. Choose a `firmware.bin` and **Install** sends it to the spare slot, checks the board's copy, restarts into it and follows its 15-second trial. If the new firmware crashes or hangs, the board goes back to the old one by itself. Settings and pairings are kept. See [firmware updates](firmware-updates.md).

## The stick

![Live state: the stick position with a short trail, and six button lights](images/wb/wb-card-live.png)

**Live state** is what the gamepad is sending to the host right now: the stick position, with a short trail, and the six buttons.

![Stick calibration: the raw readings plot with the calibrated range and dead zones, the response curve, readings, capture buttons and tuning sliders](images/wb/wb-card-cal.png)

**Stick calibration** turns raw readings into a clean output. Capture the centre with the stick at rest, then capture its range by moving it round its full travel. The left plot shows the raw readings, the calibrated range and the dead zones; the right one the response curve. Sliders set the inner dead zone (drift at rest reads 0), the outer dead zone (the edge reads full scale) and the curve (finer control near the centre); tick boxes reverse or swap the axes. "Simulate a stick" feeds in raw readings, so all of this can be tried before a stick is wired.

![Test controls: button presses, stick sliders, and buttons to centre the stick, release everything and go back to wired inputs](images/wb/wb-card-control.png)

**Test controls** drive the gamepad from the page instead of its wired inputs: press buttons and move the stick, and the host sees it as if you had.

![The simulator: a stick pattern plot, the buttons it is pressing, pattern choices and speed](images/wb/wb-card-sim.png)

**Simulator** does the same by itself, in patterns: circles, figures of eight, sweeps and more for the stick; chases, counts and taps for the buttons. Useful for testing a host, a game or the Bluetooth link without touching anything.

## LED ring and Bluetooth signal

![The LED ring card: the ring as a clock face with LED 2 lit, facts about the ring, and buttons to step, chase, line it up and choose what it shows](images/wb/wb-card-ring.png)

**LED ring** sets up the optional 12-LED ring. The ring is drawn as a clock face, each LED labelled with its place on the data chain. Click an LED to light it on the real ring, step through them, or chase round from 12 o'clock, to find which LED is at the top once the ring is mounted and which way the chain runs; then save it, with no rebuilding. **Shows** chooses what the ring displays: link status and a stick pointer, Bluetooth signal strength, the player number, or nothing. Firmware updates show on the ring too: a progress arc while the update arrives, then the trial and its result.

![The Bluetooth signal card: a chart of signal strength over five minutes in green, amber and red bands, the current value and the range seen](images/wb/wb-card-signal.png)

**Bluetooth signal** charts how strongly the board receives each Bluetooth host (RSSI), over the last five minutes, in the same green, amber and red bands the ring uses. Walk away with the host, or move the board into an enclosure, and watch the line; **Download CSV** keeps the samples. This demo board's host walks away and back every two minutes.

![The Bluetooth hosts card: two named hosts with their addresses and state, buttons to name, allow, ban or forget each, and who may connect](images/wb/wb-card-hosts.png)

**Bluetooth hosts** lists the computers, phones and consoles the board knows: paired, connected, on a list or named. Give each a name (kept on the board, so every computer shows it), choose which may connect (once the allow list has any hosts, only they can), ban one (disconnected and its pairing deleted whenever it connects), or forget a pairing so the host can pair again cleanly.

## Settings and console

![The Settings card: Bluetooth name, output, LED pin and brightness, Bluetooth console access and PINs, with apply, save and file buttons](images/wb/wb-card-settings.png)

**Settings** edits the board's settings: its Bluetooth name, which output to use, the status LED, and who may use the Bluetooth console (with PINs for control and admin access). Changes apply straight away and **Save** keeps them. **Download settings** saves them to a file, and **Compare or restore from a file…** shows the differences between a file and the board and restores the ones you tick.

![The console: the commands the page sent and the board's replies, a command box, and buttons to download or clear the log](images/wb/wb-card-console.png)

**Console** shows the commands the page sends and the board's replies, and takes commands typed by hand (`HELP` lists them). The polling the page does every fraction of a second is hidden unless **Show polling** is ticked. **Download log** saves the session, for a bug report.

## Where it runs

The WB needs a browser with Web Serial or Web Bluetooth: Chrome, Edge or Opera on a desktop for both, and Firefox for USB serial only (as tested on macOS). Chrome on Android has Web Bluetooth, but the WB hasn't been tried there yet. Browsers allow these only on `https://` pages or `localhost`, so open the hosted copy on [GitHub Pages](https://leenx.github.io/perfect-open-gamepad/) or [GitLab Pages](https://perfect-open-gamepad-176e4e.gitlab.io/), or run it locally (`python3 -m http.server` in `workbench/`). The page has no build step and no dependencies. More in the [WB README](../workbench/README.md).

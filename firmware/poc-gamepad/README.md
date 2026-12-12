# BLE + USB gamepad proof of concept

Minimal firmware for the ESP32-S3 N16R8 dual USB-C board. It reads a few buttons (and optionally one analogue stick) into a shared logical state, and sends that state as a HID gamepad over USB or BLE.

This is a proof of concept for Phase 1–3 of the [project plan](../../docs/project-plan.md), built with parts already on hand. It is not tuned for latency, power or calibration quality.

## What it does

- **USB HID** on the board's native **"USB"** port (TinyUSB), with its own report descriptor: six buttons, and X and Y as signed 16-bit values (−32767 to 32767), the same as over Bluetooth. (Before `stick-btn-6`, the Arduino core's `USBHIDGamepad` declared 32 buttons, six 8-bit axes and a hat, and hosts showed them all.)
- **BLE HID** advertised as **"POG PoC"** ([ESP32-BLE-Gamepad](https://github.com/lemmingDev/ESP32-BLE-Gamepad) 0.8.x on NimBLE-Arduino), as a generic HID gamepad or, with `blemode sinput`, as an [SInput](#sinput-over-bluetooth) gamepad.
- **Device identity:** over Bluetooth, the Device Information Service gives model number "POG PoC", firmware and software revision as the firmware version (the same as `FW?`), hardware revision `pog/poc esp32s3`, and the board's MAC address as serial number. Over USB, the device version (`bcdDevice`) is the last release, e.g. 0.0.1 for v0.0.1 (builds between releases carry the last release's number), and the serial number is the same MAC address. USB has no field for a hardware revision.
- **Output policy:** if the "USB" port is connected to a host, reports go over USB; otherwise over BLE. BLE keeps advertising either way.
- **Serial logs** on the **"COM"** port (CH340) at 115200 baud: output changes and every input change.
- **Debug console** on "COM", and over BLE through the Nordic UART Service (NUS): serial commands can press buttons and move the stick, so USB and BLE can be tested before anything is wired.
- **Status LED:** the on-board RGB LED shows link status and button presses; an optional 12-LED ring can be added (see below).

## Status LED

| On-board LED | Meaning |
|---|---|
| Dim white | Booting |
| Blue, blinking | Waiting for a host (BLE advertising, USB not connected) |
| Blue, steady | Connected over BLE |
| Green, steady | Connected over USB |
| White | A button is held (works without a host, for testing wiring) |

The on-board LED is a WS2812-type LED on GPIO48 on most DevKitC-1 clones. If it stays dark, try `SET ledpin 38` on the console (used on some v1.1 boards), then `SAVE`. Brightness is the `ledbright` setting.

### Optional 12-LED ring

Off by default (on in the `esp32s3-rig` build). When on, the whole ring shows the link colour dimly, brightens while a button is held, and the LED nearest the stick direction lights white.

1. Wire ring **DI** (DIN) to GPIO21, **GND** to GND and **5V/VCC** to the board's 5V pin. Confirm the ring's supply voltage first, and put a 300–500 Ω resistor in series with DI. The tested ring (WCMCU-2812B-12) is in the [hardware inventory](../../docs/hardware-inventory.md#led-ring-what-is-known).
2. Turn it on: `SET ring 1`, or tick "Ring fitted" in the WB's LED ring card.
3. Line it up once it's mounted, in the WB's LED ring card or on the console: `RING <n>` lights LED `n` on the chain (0 = first after DI) for 15 s; `SET ringoff <n>` makes the LED at the top 12 o'clock, and `SET ringrev 1` if the stick pointer then moves the wrong way round. `SAVE` keeps it.

What the ring shows is the `ringmode` setting (the WB's LED ring card has a menu):

| Mode | Shows |
|---|---|
| `status` | The link colour dimly on every LED, brighter while a button is held, and the LED nearest the stick direction in white |
| `signal` | Bluetooth signal strength: an arc from 12 o'clock, 1 LED at −90 dBm or weaker up to all 12 at −40 dBm or stronger; green from −65 dBm, amber from −78, red below. With several links, the weakest. With no Bluetooth link, 12 o'clock blinks red |
| `player` | The player number: 1–4 white LEDs at 12, 3, 6 and 9 o'clock. With none, 12 o'clock only, dimly. Sent by the host in SInput mode (`blemode sinput`), or set with `PLED <n>` to test; whichever came last. 5 and up light all four |
| `off` | Nothing (the `LED` override and `RING` test still show) |

Firmware updates show on the ring in every mode, `off` included:

| Update phase | Ring |
|---|---|
| Receiving | An arc filling clockwise from 12 o'clock with progress, green over the COM serial port and blue over Bluetooth, and a white LED running round. The last LED lights with the last byte |
| All received, being checked | The full arc, and the white LED makes one last lap |
| Checked, restarting into it | All green |
| Failed or aborted | Red, blinking, for 3 s |
| On trial after the restart (15 s) | An amber arc filling as the trial runs, and a slower amber LED running round |
| Kept | Green for 2 s |
| Rolled back | Alternate LEDs red for 5 s |

The pin (GPIO21) and LED count (12) are build flags; `POC_RING_ENABLED` and `POC_RING_OFFSET` only set the defaults for `ring` and `ringoff`.

Brightness is deliberately low: a 12-LED ring at full white can draw over 0.5 A, which is more than a USB port or the board's regulator should be asked to supply. WS2812 LEDs powered at 5 V sometimes miss a 3.3 V data signal; if the ring flickers or shows the wrong colours, try powering it from 3.3 V (dimmer, but usually reliable for a few LEDs at low brightness).

## SInput over Bluetooth

[SInput](https://github.com/HandHeldLegend/SInput-HID) is an open gamepad protocol that SDL3 (3.4 and later) and Steam recognise without a driver of their own: a fixed report layout under the IDs `2E8A:10C6`. With `SET blemode sinput`, `SAVE` and `REBOOT`, the board's Bluetooth gamepad uses it (the library's SInput mode, as in the HIL's `sinput` profile):

- **Inputs:** buttons 1–4 are South, East, West and North (A, B, X, Y on an Xbox layout), 5 and 6 the left and right shoulders; the stick is the left stick, in the same signed range as USB.
- **What the host is told:** a left stick, the player LED and an RGB LED; no rumble motor, touchpad or motion sensors.
- **From the host:** the player number goes to the LED ring's `player` mode (and `PLED?`); the RGB colour is kept for `RGB?`, and not shown yet.
- **Pairing:** the IDs and report layout change, so the host must forget the board and pair it again after switching, either way. Until then it keeps the old layout and nothing works properly (macOS reports a missing report; SDL sees no gamepad). In SInput mode the board asks each host to pair as soon as it connects: the library leaves SInput's reports readable without encryption (for Windows' generic HID driver), so otherwise nothing prompts a Mac to pair, and macOS stalls at "Connecting".
- **USB** stays a generic gamepad for now; with both connected the board sends over USB, so unplug it (or `SET outmode ble`) to use SInput.

## Wiring

![Wiring: buttons 2–5 from GPIO11–14 to GND; optional stick on GPIO1/GPIO2, 3V3 and GND; optional LED ring on GPIO21 through a resistor, 5V and GND](../../docs/images/poc-wiring.svg)

Buttons are active-low with internal pull-ups: wire a button, or just touch a jumper wire, between the pin and GND.

| Logical input | Pin | Notes |
|---|---|---|
| Button 1 | GPIO0 | On-board BOOT button; no wiring needed |
| Button 2 | GPIO11 | |
| Button 3 | GPIO12 | |
| Button 4 | GPIO13 | |
| Button 5 | GPIO14 | |
| Button 6 | GPIO17 | The stick's push switch (pressing the stick down), if it has one |
| Left stick X | GPIO1 (ADC1) | Only with `POC_STICK_ENABLED=1` |
| Left stick Y | GPIO2 (ADC1) | Only with `POC_STICK_ENABLED=1` |
| On-board RGB LED | GPIO48 | Already on the board |
| LED ring DIN | GPIO21 | Only with `POC_RING_ENABLED=1` |

The stick is disabled by default, because floating ADC pins produce noise. Before enabling it, confirm the module's supply voltage and pinout, and make sure its outputs stay within 0–3.3 V. Keep the stick at rest during boot: its centre is captured then.

## Build, flash and monitor

Connect both cables. Logs and the debug console use "COM"; the gamepad appears on "USB".

![The two ports: "COM" for the console, logs, flashing and updates; "USB" for the gamepad; and how to enter download mode with BOOT and RST](../../docs/images/board-ports.svg)

```sh
cd firmware/poc-gamepad
pio run                      # build
pio run -t upload --upload-port /dev/cu.usbserial-XXXX    # flash over COM
pio device monitor --port /dev/cu.usbserial-XXXX           # logs and debug console over COM
```

If flashing over "COM" is unreliable (see the known quirks in the [hardware inventory](../../docs/hardware-inventory.md)), flash over the native "USB" port instead:

1. Hold BOOT, press and release RST, release BOOT. A "USB JTAG_serial debug unit" port appears.
2. `pio run -t upload --upload-port /dev/cu.usbmodemXXXX` (that port's name).
3. Press RST to start the new firmware.

Opening "COM" resets the board on macOS, so expect a reboot each time a monitor connects.

### Updating without a cable to the bootloader

Once this firmware is on a board, later versions can be installed through the firmware itself, over "COM" or Bluetooth, keeping settings and pairings. A new version runs on trial and the board goes back to the previous one by itself if it crashes or hangs:

```sh
uv run --with pyserial tools/fw_update.py --port /dev/cu.usbserial-XXXX .pio/build/esp32s3/firmware.bin
uv run --with bleak tools/fw_update.py --ble --pin <admin PIN> .pio/build/esp32s3/firmware.bin
```

`pio run -e esp32s3-crashtest` and `-e esp32s3-hangtest` build images that crash or hang 8 s after start, to check the rollback. See [firmware updates](../../docs/firmware-updates.md) for how it works, measured speeds and the commands, and the [research notes](../../docs/firmware-update-research.md) for what was tried along the way.

The platform is pinned to the same pioarduino commit as the ESP32 BLE Gamepad HIL project (Arduino core 3.3.12).

## Debug console

For a graphical way to use it, see the [Workbench](../../workbench/README.md).


The "COM" port takes one command per line, in the same style as the [ESP32 BLE Gamepad HIL](https://github.com/LeeNX/ESP32-BLE-Gamepad-HIL) runner. Replies are one line: `OK`, `ERR <reason>`, or a `<NAME> ...` line for queries ending in `?`. Log lines start with `# `, so scripts can skip them. Commands are case-insensitive.

| Command | Reply / effect |
|---|---|
| `PING` | `PONG` |
| `HELP` | Command list |
| `ID?` | Firmware identity and capabilities |
| `CONN?` | `CONN 0/1` (HIL format); `LINK?` gives `LINK usb=0/1 ble=0/1 active=USB/BLE/none` |
| `STATE?` | The state being sent, from either source: `STATE src=gpio/serial buttons=0x.. x=.. y=..` |
| `DEBUG?` / `DEBUG ON` / `DEBUG OFF` | Query or choose the input source: serial (on) or GPIO (off) |
| `PRESS <1-5>` / `RELEASE <1-5>` | Press or release a button; switches to serial input |
| `AXIS <x/y> <-32767..32767>` | Set a left-stick axis; switches to serial input |
| `RESET` | Release all buttons and centre the stick |
| `PROTO?` | `proto pog/poc 1` (identity for companion apps) |
| `SETTINGS?`, `GET`, `SET`, `SAVE`, `DEFAULTS`, `REBOOT` | Device settings; see [Settings](#settings) |
| `CAL?`, `CAL …`, `RAW?`, `RAW …` | Stick calibration and raw readings; see [Stick calibration](#stick-calibration) |

In debug mode, the serial state replaces the GPIO inputs entirely. To start in debug mode, `SET dbgdefault 1`, `SAVE` and `REBOOT`.

Example session in `pio device monitor`:

```
PING
PONG
PRESS 2
# input source: serial
OK
AXIS x 32767
OK
CONN?
CONN 1
RESET
OK
DEBUG OFF
# input source: gpio
OK
```

### Settings

Settings are stored in flash (NVS) and survive reboots and reflashing; build flags only provide the defaults. `SET` changes a setting in memory and applies it immediately where possible. `SAVE` makes the change persist, `DEFAULTS` resets every setting (then `SAVE` to persist), and `REBOOT` restarts the device.

| Key | Default | Values | Takes effect |
|---|---|---|---|
| `ledpin` | 48 | GPIO 0–48, except USB (19, 20) and PSRAM (35–37) | Immediately |
| `ledbright` | 32 | 1–255 (dim level is a quarter) | Immediately |
| `ring` | 0 (1 in `esp32s3-rig`) | 0 or 1: LED ring fitted and shown | Immediately |
| `ringoff` | 0 | 0–11: the ring LED (by its place on the chain) at 12 o'clock | Immediately |
| `ringrev` | 0 | 0 or 1: the ring's chain runs anticlockwise | Immediately |
| `ringmode` | `status` | What the ring shows: `status`, `signal`, `player` or `off` (see [the ring](#optional-12-led-ring)) | Immediately |
| `outmode` | `auto` | `auto` (USB if connected, else BLE), `usb`, `ble` | Immediately |
| `blemode` | `generic` | `generic` (HID gamepad), `sinput` ([SInput](#sinput-over-bluetooth), for SDL3 and Steam; the player number comes from the host). The host must forget the board and pair again after a change | After a reboot |
| `dzinner` | 40 | 0–500 per mille of stick travel: inner dead zone, reads as centred | Immediately |
| `dzouter` | 20 | 0–500 per mille: outer edge where the output is already full | Immediately |
| `dzmode` | `radial` | `radial` (round dead zone, on stick distance) or `axial` (per axis) | Immediately |
| `curve` | 0 | 0–100: response curve, 0 linear, 100 fully cubic (finer near centre) | Immediately |
| `invx`, `invy` | 0 | 1 reverses the X or Y output, for a stick whose axis runs the other way | Immediately |
| `swapxy` | 0 | 1 swaps the axes (the X reading drives Y and the other way round), for a stick mounted turned by 90°; `invx`/`invy` then act on the swapped axes | Immediately |
| `dbgdefault` | 0 | 0/1: start with serial as the input source | After `REBOOT` |
| `nus` | 1 | 0/1: offer the console over BLE NUS | After `REBOOT` |
| `blename` | `POG PoC` | 1–29 printable characters, spaces allowed, no `"` | After `REBOOT` |
| `nusdefault` | 1 | 0–2: access level for new NUS sessions | Immediately (new sessions) |
| `pinctrl` | unset | 4–16 letters/digits, `-` clears; reported only as `set`/`unset` | Immediately |
| `pinadmin` | unset | 4–16 letters/digits, `-` clears; reported only as `set`/`unset` | Immediately |

```
SETTINGS?
SETTINGS ledpin=48 ledbright=32 ring=0 ringoff=0 ringrev=0 ringmode=status outmode=auto blemode=generic dzinner=40 dzouter=20 dzmode=radial curve=0 invx=0 invy=0 swapxy=0 dbgdefault=0 nus=1 dirty=0 blename="POG PoC"
SET ledbright 8
OK
SET blename Test Pad
OK reboot
SAVE
OK
REBOOT
OK
```

`dirty=1` means there are changes not yet saved. Errors are `ERR key` (unknown key), `ERR value` (out of range) and `ERR reserved` (a pin that must not be driven). After changing `blename`, remove the device on the host and pair again, since hosts cache the name.

### Over BLE (NUS)

The same console is available over BLE through the Nordic UART Service, using [NuS-NimBLE-Serial](https://github.com/afpineda/NuS-NimBLE-Serial). Connect with any BLE UART terminal, for example nRF Connect or "Serial Bluetooth Terminal". The board advertises NUS alongside the gamepad, with "POG PoC" as the short name in scan results.

- On subscribe, the device sends `hello pog/poc 1`; `PROTO?` returns `proto pog/poc 1`. This follows the NuS wire contract in ESP32-BLE-Gamepad's `examples/NuS/README.md`, so companion apps can identify the firmware.
- Connection events are logged on both channels as `# ble: ...` lines: connect, the security request (SInput), encryption, the host subscribing to reports, connection parameter updates and disconnect reasons, to see where a pairing stops.
- Replies go to the channel that sent the command. Log lines such as output and input-source changes go to both channels; per-input logs stay on "COM" to avoid flooding the BLE link.
- Turn off with `SET nus 0`, `SAVE`, `REBOOT`; remove from the build entirely with `-DPOC_NUS_ENABLED=0`.

### Access levels

"COM" requires physical access, so it is always admin. NUS sessions start at the `nusdefault` level (default 1, read-only) and use `AUTH <pin>` to go higher:

| Level | Allows | How |
|---|---|---|
| 0 | `PING`, `HELP`, `PROTO?`, `AUTH`, `LEVEL?`, `LOGOUT` | Always |
| 1, read | Queries (`STATE?`, `SETTINGS?`, `STATS?`, …) and log lines | `nusdefault` ≥ 1 |
| 2, control | `PRESS`, `RELEASE`, `AXIS`, `RESET`, `DEBUG`, `RAW`, `LED` | `AUTH <pinctrl>` or `nusdefault 2` |
| 3, admin | `SET`, `SAVE`, `DEFAULTS`, `REBOOT`, `NAME`, `FACTORYRESET`, `CLEARBONDS`, `ALLOW`, `BAN`, `UNBAN`, `HOST` | `AUTH <pinadmin>` only |

- Set PINs from "COM": `SET pinctrl <pin>`, `SET pinadmin <pin>` (4–16 letters or digits; `-` clears), then `SAVE`. With no PIN set, that level can't be reached over NUS. PINs are never displayed; queries show only `set` or `unset`.
- `AUTH` is refused with `ERR insecure` unless every BLE connection is encrypted (paired), so a PIN never travels over an unencrypted link.
- After 3 wrong PINs, `AUTH` is locked for 30 seconds (`ERR locked`).
- A raised level drops back to `nusdefault` on `LOGOUT`, when a new NUS client subscribes, or after 5 minutes without commands.
- Limitation: NUS can't tell which connected host sent a command, so the level applies to the NUS channel as a whole. On macOS, a second app on a host that is already connected may not appear as a new client; the idle timeout bounds how long a level lasts.

### Bluetooth hosts: names, allow and ban lists

The board remembers the hosts it has paired with, and can name them, limit who connects, or keep one off. As console commands (the WB's **Bluetooth hosts** card does the same):

| Command | What it does |
|---|---|
| `HOSTS?` | Every host the board knows, with its flags (`b` paired, `c` connected, `a` allowed, `x` banned), signal and name |
| `HOST LABEL <addr> <name>` | Name a host (up to 20 characters); `-` removes the name |
| `ALLOW <addr>[,<addr>…]` / `ALLOW -` | Only these hosts may connect (up to 4); `-` lets any host connect again. Applied once no host is connected; until then the board stops advertising, and a connected host the list leaves out is disconnected |
| `BAN <addr>` / `BAN CURRENT` / `UNBAN <addr>` / `BAN -` | Keep a host off (up to 4): it is disconnected whenever it connects, and its pairing deleted |
| `HOST FORGET <addr>` | Delete one host's pairing (and its name), disconnecting it. The host must forget the board too before pairing again |
| `CLEARBONDS` | Delete every pairing |

Hosts are matched by their identity address, so a host with changing private addresses (most phones and Macs) is recognised once it has paired. The lists and names are stored on the board and survive updates; `FACTORYRESET` clears them. The Bluetooth console (NUS) shares the link: banning, forgetting or leaving out the host that runs it disconnects the console too, so make these changes over "COM" when in doubt.

The full command list, and how it maps to the HIL protocol, is in [docs/command-set.md](../../docs/command-set.md).

## Stick calibration

Raw stick readings (0–4095 from the ADC) go through [`lib/stick_cal`](lib/stick_cal), which has no Arduino dependencies:

1. **Normalise** each axis on its own side of the centre, using the stored min / centre / max, to −1..1. Sticks are rarely centred in their electrical range, so each half gets its own scale.
2. **Dead zones:** travel inside `dzinner` reads as zero, and travel beyond `1 − dzouter` reads as full. In between is rescaled, so the output still starts at zero just outside the dead zone, with no jump. `radial` works on the distance from centre (round dead zone, no snapping to the axes); `axial` works on each axis separately.
3. **Curve:** `(1 − k)·m + k·m³`, with `k = curve / 100`.
4. **Scale** to ±32767. In radial mode the output is kept inside the unit circle.

Calibration is stored with the other settings (`SAVE` to keep it). Without a stored calibration, the centre is taken at boot and the full ADC range is assumed.

| Command | Level | Reply / effect |
|---|---|---|
| `CAL?` | read | `CAL valid=0/1 x=min/centre/max y=min/centre/max dzinner=.. dzouter=.. dzmode=.. curve=.. invx=.. invy=.. swapxy=.. capture=idle/range`, plus `seen_x=a/b seen_y=c/d` during a range capture |
| `RAW?` | read | `RAW src=adc/inject/none x=.. y=.. cx=.. cy=..`: last raw reading and the calibrated output |
| `CAL CENTRE` | admin | Average 64 readings with the stick at rest as the centre |
| `CAL RANGE START` / `STOP` / `CANCEL` | admin | Record the extremes while the stick is moved round its full travel; `STOP` stores them |
| `CAL SET <min>/<centre>/<max> <min>/<centre>/<max>` | admin | Set X and Y directly, in `CAL?`'s format (restoring a saved calibration). `ERR range` unless each axis is 0–4095 with the centre at least 100 from each end |
| `CAL RESET` | admin | Back to the default (uncalibrated) values |
| `RAW <x> <y>` / `RAW OFF` | control | Inject raw readings (0–4095) in place of the ADC, and switch to wired inputs; `OFF` returns to the ADC |

Errors: `ERR nostick` (no stick and nothing injected), `ERR range` (a span under 100 counts, or the centre outside min..max), `ERR notactive` (`STOP` without `START`).

`RAW` lets the whole pipeline be tried without a stick wired:

```
RAW 2200 2100
OK
CAL CENTRE
OK
CAL RANGE START
OK
RAW 900 300
OK
RAW 3300 3900
OK
CAL RANGE STOP
OK
RAW 2750 2100
OK
RAW?
RAW src=inject x=2750 y=2100 cx=10837 cy=0
```

To wire a real stick and calibrate it, follow the [first stick checklist](../../docs/first-stick.md); the `esp32s3-rig` build (`pio run -e esp32s3-rig`) turns on the stick and the LED ring.

The [Workbench](../../workbench/README.md) has a calibration panel that does the same with buttons and sliders, and plots the raw readings, dead zones and response curve.

### Unit tests

The calibration maths and the firmware identity marker have native unit tests (Unity), which run on the computer without a board:

```sh
pio test -e native
```

## Testing

### Automated end-to-end check

[`tools/poc_check.py`](tools/poc_check.py) drives the gamepad through the debug console and checks the HID reports this computer receives:

```sh
pip install hidapi pyserial
python tools/poc_check.py --port /dev/cu.usbserial-XXXX --link usb   # "USB" connected
python tools/poc_check.py --port /dev/cu.usbserial-XXXX --link ble   # "USB" unplugged, paired
python tools/poc_check.py --port /dev/cu.usbserial-XXXX --link sinput   # blemode sinput, paired again
```

### Results

| Date | Host | Link | Result |
|---|---|---|---|
| 2026-12-07 | macOS | USB | Pass: enumerates as HID gamepad `303a:1001`; `poc_check.py` 8/8 |
| 2026-12-07 | macOS | BLE | Pass: pairs as `e502:bbab`; `poc_check.py` 8/8 |
| 2026-12-07 | macOS | Settings | Pass: `SET`/`GET`/`SAVE`/`DEFAULTS`, validation errors, and values persist across `REBOOT`; BLE check 8/8 afterwards |
| 2026-12-07 | macOS | NUS access levels | Pass: read-only by default; `PRESS`/`SET` denied; control and admin PINs grant levels 2 and 3; `LOGOUT`; lockout after 3 wrong PINs |
| 2026-12-07 | macOS | HIL-compatible queries | Pass: `CONN?`, `LINK?`, `CONFIG?`, `NAME?`, `ADDR?`, `BONDS?`, `LED?`, `TEMP?`, `STATS?` |
| 2026-12-07 | macOS | Stick calibration (injected) | Pass: `CAL CENTRE`, `CAL RANGE`, full travel gives ±32767, dead zone, curve, persists across `REBOOT`; Workbench's `stick-cal.js` matches the board's output; `pio test -e native` 12/12 |
| 2026-12-07 | macOS | BLE NUS | Pass: greeting received; `PING`, `PROTO?`, `CONN?`, `PRESS`, `STATE?`, `RESET`, `DEBUG OFF` correct, while also connected as a gamepad |
| 2026-12-08 | macOS | Firmware updates | Pass: over "COM" (130 s) and Bluetooth (84 s), verified and kept; crashing and hanging images roll back by themselves; `BOOT` switches slots; wrong images and hashes refused. Details in [firmware updates](../../docs/firmware-updates.md#tested-on-the-board-macos-2026-12-08) |
| 2026-12-08 | macOS | `CAL SET` | Pass: valid calibration applied and read back; centre outside the range and values over 4095 give `ERR range`; one axis only gives `ERR args`; `pio test -e native` 20/20 |
| 2026-12-08 | macOS | `LED` override, `TASKS?` | Pass over "COM": `LED ON`/`OFF`/`<r> <g> <b>` give `OK`, 256 gives `ERR range`, `-1`, `1x` and missing values give `ERR args`; `TASKS?` lists 12 tasks in the HIL's format. The bond store holds 8 hosts (checked in the built image) |
| 2026-12-12 | macOS 27.2 | Stick and button 6 (`esp32s3-rig`, `stick-btn-4`) | Pass: the "JoyStick" breakout's X and Y on GPIO1/GPIO2 read the full range 0–4095 in `RAW?`, and pressing the stick lights button 6 (GPIO17) in the WB |

On-board LED on GPIO48 confirmed: green on USB, blinking blue while advertising, steady blue when paired.

### Manual checks

1. **USB:** with "USB" connected, the host should show a gamepad named "POG PoC". Check button presses in a gamepad tester (on Linux: `evtest` or `jstest`; on Windows: "Set up USB game controllers"; in a browser: [hardwaretester.com/gamepad](https://hardwaretester.com/gamepad)).
2. **BLE:** unplug the "USB" cable (power through "COM"), pair with "POG PoC", and repeat the checks. Use the HIL project to observe and record the BLE reports.
3. After changing the report layout, remove or forget the device on the host. Hosts cache HID descriptors and BLE pairings, and a stale cache can make a working device look broken.

macOS and iOS support for generic HID gamepads is limited; test on Windows, Linux or Android first.

Tested with so far:

| Host | Tool | Used for |
|---|---|---|
| macOS 27.2 | [POG Workbench](../../workbench/) in Chrome, over "COM" | Buttons 1–6, the stick's raw and calibrated output |
| macOS 27.2 | [hardwaretester.com/gamepad](https://hardwaretester.com/gamepad), in Chrome | What the host itself sees from the gamepad. Over USB (`303a:1001`, 2026-12-12): pressing the stick lights B5 (button 6; the site counts from 0). With the core's stock descriptor it listed 32 buttons and 10 axes; with our own (`stick-btn-6`) it lists six buttons and two axes. Over Bluetooth (`e502:bbab`), a Mac paired before button 6 showed only B0–B4, from its cached five-button descriptor; after forgetting the board and pairing again it is correct, with six buttons and two axes |
| macOS | [`tools/poc_check.py`](tools/poc_check.py) | HID reports over USB and Bluetooth (see the results above) |

## Running from a USB power bank

For wireless testing before battery work, power the board from a USB power bank instead of a computer. Plug it into either port: with no computer on the "USB" port, USB never connects, so the firmware uses BLE. Use the debug console from a computer only while a cable is connected to "COM".

Many power banks switch off automatically when the current draw is low, and the ESP32-S3 with BLE may draw little enough to trigger this. If the board resets or turns off after a while, try a power bank with an "always on" or "low current" mode, or keep another small load on the power bank.

A power bank is also a candidate supply for the LED ring, since it can supply more current than a computer's USB port. Keep the brightness low anyway, and confirm the ring's supply voltage first.

## Known limitations

- USB axes are 8-bit (−127..127) in the Arduino `USBHIDGamepad` descriptor; BLE axes are 0..32767.
- USB and BLE use different HID descriptors, so button and axis numbering may differ between hosts.
- No calibration storage, response curves or ADS1115 backend yet.
- No battery, power management or haptics.

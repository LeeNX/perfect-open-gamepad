# Console command set and HIL compatibility

The PoC firmware's console (over "COM" serial and BLE NUS) follows the [ESP32 BLE Gamepad HIL](https://github.com/LeeNX/ESP32-BLE-Gamepad-HIL) runner's serial protocol, defined in its `docs/serial-protocol.md`. Shared commands use the same names, arguments and reply formats, so HIL host tooling and this project's tools can talk to either firmware.

**Rule:** keep the two command sets in step. If this project needs a command the HIL lacks, add it here in HIL style and list it under [Candidates for the HIL](#candidates-for-the-hil). Don't change the meaning of a command the HIL already defines.

Protocol basics (same as the HIL): 115200 8N1, one `\n`-terminated command per line, one reply line per command (`OK`, `ERR <reason>`, or `<NAME> …` for queries ending in `?`). Lines starting with `#` are logs, which hosts skip.

## Shared with the HIL

| Command | Here | Notes |
|---|---|---|
| `PING` | ✓ | `PONG` |
| `ID?` | ✓ | `ID poc-gamepad buttons=… axes=… built=… fw=<version>` (same shape; different firmware ID) |
| `NAME?` | ✓ | `NAME <advertised BLE name>` |
| `NAME <text>` / `NAME -` | ✓ | Stores the name and restarts, like the HIL; `-` restores the default. Same as `SET blename` + `SAVE` + `REBOOT`. Up to 29 characters here (18 on the HIL) |
| `SETTINGS?` | ✓, different keys | One line, name last, as in the HIL. Keys are this firmware's settings (see the firmware README) |
| `FACTORYRESET` | ✓ | `OK factoryreset restarting`: erases settings and bonds |
| `ADDR?` | ✓ | `ADDR <aa:bb:cc:dd:ee:ff>` |
| `CONFIG?` | ✓, subset | `buttons hats axes special axesMin axesMax vid pid profile libsha`. **`axesMin=-32767 axesMax=32767`**: `AXIS` values here are logical, centred on 0 |
| `CONN?` | ✓ | `CONN 0` / `CONN 1`: a host is connected on the active output (USB or BLE) |
| `BONDS?` / `CLEARBONDS` | ✓ | Same formats |
| `PRESS <n>` / `RELEASE <n>` | ✓ | Buttons 1–6 |
| `AXIS <x\|y> <int16>` | ✓, x/y only | Range from `CONFIG?` (−32767..32767). The HIL's other axis names give `ERR axis` |
| `RESET` | ✓ | Releases buttons and centres the stick |
| `LED?` | ✓ | `LED rgb <gpio>` |
| `LED ON\|OFF`, `LED <r> <g> <b>` | ✓ | Same replies (`ERR args`, `ERR range`); the override shows on the on-board LED and the ring, and ends at the next command other than `LED`/`LED?`, as on the HIL. A WB that is polling ends it at once |
| `TASKS?` | ✓ | Same format: `TASKS span_ms=<n> <task>:<cpu %>:<least free stack> …`. `loopTask` reads close to 100 %, as on the HIL, because the loop polls without sleeping |
| `TEMP?` | ✓ | `TEMP <celsius>` |
| `STATS?` | ✓, subset | `up reset temp heap heap_min conn reports rssi`, with the HIL's field names; `rssi` is the first Bluetooth link's, as on the HIL |
| `PLED?` / `RGB?` | ✓ | The HIL's `sinput` formats: `PLED recv=0\|1 <n>`, `RGB recv=0\|1 r= g= b=`. `PLED?` works in every mode (the number can also come from `PLED`); `RGB?` only with `blemode sinput`, else `ERR disabled`, as on the HIL's other profiles |
| `ALLOW <addr>[,<addr>…]\|-` / `BAN <addr>\|CURRENT\|-` / `UNBAN <addr>` / `BAN?` / `IDENT?` | ✓ | The HIL's formats and errors (`OK allow=`, `OK ban=`, `BAN <addrs\|->`, `IDENT stored= allow= ban=`; `ERR args\|range\|notconnected\|nvs`), up to 4 addresses each, stored in NVS and applied the same way: the accept list only with no host connected, a banned host disconnected and its pairing dropped. Admin level here (the HIL has no levels). `IDENT?`'s `stored=1` means `blename` isn't the default. `BAN CURRENT` takes the first Bluetooth link, which can be the NUS console's |
| `SLOTS?` / `BOOT <n> [WIPE]` | ✓ | The HIL's formats and errors. Here `BOOT` also starts a trial, so a bad slot falls back by itself; see [firmware updates](firmware-updates.md) |
| `DIS?`, `PNP?`, `RSIZE?`, `RMAP?`, `PEERINFO?`, `BEGIN` | – | Descriptor and link introspection; add when needed |
| `TPRESS`, `TRELEASE`, `BURST` | – | Latency measurement; needs reports sent from the command handler, not the input loop |
| `SPECIAL`, `HAT`, `BATTERY`, `POWERSTATE`, `FEATURE`, `OUTPUT`, `SIM`, `MOTION`, `TOUCH`, `RUMBLE?` | – | Controls this PoC doesn't have yet |

## Only in this firmware: candidates for the HIL

> **In progress — HIL update.** These were added for the PoC in HIL style. `HELP`, `STATE?` and `REBOOT` are being added to the HIL's `hil_runner` (same formats; the HIL's `STATE?` also lists its other axes); move them to the shared table above once that is merged. The HIL's `docs/serial-protocol.md` lists the rest, with why each doesn't fit a serial-only test rig. Tracked in [related-projects.md](related-projects.md).

| Command | Reply | Why |
|---|---|---|
| `HELP` | `#` lines, then `OK` | Discoverability when typing by hand |
| `PROTO?` | `proto <profile-id> <version>` | ESP32-BLE-Gamepad's NuS wire contract, for companion apps |
| `LINK?` | `LINK usb=0\|1 ble=0\|1 active=USB\|BLE\|none` | Per-link detail for a USB + BLE device |
| `STATE?` | `STATE src=gpio\|serial buttons=0x.. x=.. y=..` | Read back the serial-driven state |
| `DEBUG?` / `DEBUG ON\|OFF` | `DEBUG 0\|1` / `OK` | Choose serial or wired inputs as the source |
| `GET <key>` / `SET <key> <value>` | `VAL <key> <value>` / `OK`, `OK reboot`, `ERR key\|value\|reserved` | Generic settings access; the HIL's `NAME`/`ALLOW`/`BAN` are specific cases of this |
| `SAVE` / `DEFAULTS` / `REBOOT` | `OK` | Explicit persistence instead of save-and-restart per command |
| `AUTH <pin>` / `LEVEL?` / `LOGOUT` | `OK level=N`, `ERR auth\|locked\|insecure` / `LEVEL N` | Access levels for consoles reachable over the air (NUS) |
| `CAL?` / `CAL CENTRE\|RESET` / `CAL RANGE START\|STOP\|CANCEL` / `CAL SET <x min/centre/max> <y min/centre/max>` | `CAL valid=.. x=min/centre/max y=.. dzinner=.. dzouter=.. dzmode=.. curve=.. invx=.. invy=.. swapxy=.. capture=..` / `OK`, `ERR nostick\|range\|notactive` | Stick calibration. `CAL SET` restores a calibration in `CAL?`'s format (values 0–4095, centre inside the range with at least 100 each side, else `ERR range`), e.g. from a WB settings file. On the HIL, for its simulated analog inputs, if any |
| `FW?` | `FW version=.. profile=.. chip=.. slot=.. state=.. trial_ms=.. rollback=0\|1 0=<version> 1=<version>` | Firmware identity, trial state and rollback, per slot versions |
| `OTA BEGIN\|DATA\|SUM\|END\|ABORT`, `OTA?` | See [firmware updates](firmware-updates.md#commands) | Firmware updates over the console; the HIL has slots but no upload |
| `RAW?` / `RAW <x> <y>` / `RAW OFF` | `RAW src=.. x=.. y=.. cx=.. cy=..` / `OK` | Inject raw ADC readings to test calibration without a stick |
| `RSSI?` | `RSSI weakest=<dBm\|na> [<addr>=<dBm\|na> …]` | Every Bluetooth link's signal (the HIL's `STATS?` gives only the first), and the smoothed weakest the ring's signal mode shows; the NUS console's link counts too |
| `PLED <0-4>` | `OK`, `ERR args\|range` | Set a player number to test the ring's player mode, until the host sends one (`blemode sinput`) |
| `HOSTS?` | `HOSTS count=<n> <addr>/<flags>/<rssi\|na>/"<label>" …` | Every host the board knows (paired, connected, on a list or named), one line. Flags: `b` paired, `c` connected, `a` allowed, `x` banned, `-` none; addresses upper case |
| `HOST LABEL <addr> <text>\|-` / `HOST FORGET <addr>` | `OK`, `ERR args\|value\|range\|notfound\|nvs` | A name for a host (1–20 printable characters, no `"`; up to 8), stored on the board so every WB shows it. `FORGET` disconnects the host, deletes its pairing and its name. Both admin level |
| `RING?` / `RING <index> [<r> <g> <b>]` / `RING OFF` | `RING on=0\|1 pin=.. count=.. offset=.. rev=0\|1 test=<index>\|-1` / `OK`, `ERR args\|range\|disabled` | Light one LED of an LED ring by its place on the chain, for 15 s (other commands don't end it, unlike `LED`), to line the ring up; the HIL has no ring |

## Access levels

Over BLE NUS, commands are gated by level; "COM" (physical access) is always admin. See `firmware/poc-gamepad/src/debug_console.h`.

| Level | Commands |
|---|---|
| 0 | `PING` `HELP` `PROTO?` `AUTH` `LEVEL?` `LOGOUT` |
| 1, read | `ID?` `CONN?` `LINK?` `STATE?` `DEBUG?` `SETTINGS?` `GET` `CONFIG?` `NAME?` `ADDR?` `BONDS?` `LED?` `TEMP?` `STATS?` `TASKS?` `CAL?` `RAW?` `FW?` `SLOTS?` `OTA?` `RING?` `RSSI?` `PLED?` `RGB?` `HOSTS?` `BAN?` `IDENT?`, plus log lines |
| 2, control | `PRESS` `RELEASE` `AXIS` `RESET` `DEBUG` `RAW` `LED` `RING` `PLED` |
| 3, admin | `SET` `SAVE` `DEFAULTS` `REBOOT` `NAME` `FACTORYRESET` `CLEARBONDS` `CAL` `BOOT` `OTA` `ALLOW` `BAN` `UNBAN` `HOST` |

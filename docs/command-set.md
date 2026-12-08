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
| `PRESS <n>` / `RELEASE <n>` | ✓ | Buttons 1–5 |
| `AXIS <x\|y> <int16>` | ✓, x/y only | Range from `CONFIG?` (−32767..32767). The HIL's other axis names give `ERR axis` |
| `RESET` | ✓ | Releases buttons and centres the stick |
| `LED?` | ✓ | `LED rgb <gpio>` |
| `TEMP?` | ✓ | `TEMP <celsius>` |
| `STATS?` | ✓, subset | `up reset temp heap heap_min conn reports`, with the HIL's field names |
| `ALLOW`, `BAN`, `BAN?`, `UNBAN`, `IDENT?` | – | Not yet; useful together with the NUS access levels |
| `SLOTS?` / `BOOT <n> [WIPE]` | ✓ | The HIL's formats and errors. Here `BOOT` also starts a trial, so a bad slot falls back by itself; see [firmware updates](firmware-updates.md) |
| `DIS?`, `PNP?`, `RSIZE?`, `RMAP?`, `PEERINFO?`, `BEGIN` | – | Descriptor and link introspection; add when needed |
| `TPRESS`, `TRELEASE`, `BURST` | – | Latency measurement; needs reports sent from the command handler, not the input loop |
| `SPECIAL`, `HAT`, `BATTERY`, `POWERSTATE`, `FEATURE`, `OUTPUT`, `SIM`, `MOTION`, `TOUCH`, `RUMBLE?`, `RGB?`, `PLED?` | – | Controls this PoC doesn't have yet |
| `LED ON\|OFF`, `LED <r> <g> <b>` | – | LED override; not yet |
| `TASKS?` | – | Not yet |

## Only in this firmware: candidates for the HIL

> **To do — update the HIL to match.** These were added for the PoC in HIL style. Add the ones that fit to the HIL (`firmware/src/hil_runner.cpp` and `docs/serial-protocol.md`), then move them to the shared table above. Tracked in [related-projects.md](related-projects.md).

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
| `CAL?` / `CAL CENTRE\|RESET` / `CAL RANGE START\|STOP\|CANCEL` / `CAL SET <x min/centre/max> <y min/centre/max>` | `CAL valid=.. x=min/centre/max y=.. dzinner=.. dzouter=.. dzmode=.. curve=.. capture=..` / `OK`, `ERR nostick\|range\|notactive` | Stick calibration. `CAL SET` restores a calibration in `CAL?`'s format (values 0–4095, centre inside the range with at least 100 each side, else `ERR range`), e.g. from a WB settings file. On the HIL, for its simulated analog inputs, if any |
| `FW?` | `FW version=.. profile=.. chip=.. slot=.. state=.. trial_ms=.. rollback=0\|1 0=<version> 1=<version>` | Firmware identity, trial state and rollback, per slot versions |
| `OTA BEGIN\|DATA\|SUM\|END\|ABORT`, `OTA?` | See [firmware updates](firmware-updates.md#commands) | Firmware updates over the console; the HIL has slots but no upload |
| `RAW?` / `RAW <x> <y>` / `RAW OFF` | `RAW src=.. x=.. y=.. cx=.. cy=..` / `OK` | Inject raw ADC readings to test calibration without a stick |

## Access levels

Over BLE NUS, commands are gated by level; "COM" (physical access) is always admin. See `firmware/poc-gamepad/src/debug_console.h`.

| Level | Commands |
|---|---|
| 0 | `PING` `HELP` `PROTO?` `AUTH` `LEVEL?` `LOGOUT` |
| 1, read | `ID?` `CONN?` `LINK?` `STATE?` `DEBUG?` `SETTINGS?` `GET` `CONFIG?` `NAME?` `ADDR?` `BONDS?` `LED?` `TEMP?` `STATS?` `CAL?` `RAW?` `FW?` `SLOTS?` `OTA?`, plus log lines |
| 2, control | `PRESS` `RELEASE` `AXIS` `RESET` `DEBUG` `RAW` |
| 3, admin | `SET` `SAVE` `DEFAULTS` `REBOOT` `NAME` `FACTORYRESET` `CLEARBONDS` `CAL` `BOOT` `OTA` |

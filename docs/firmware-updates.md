# Firmware updates and recovery

Status: **standard updates built and tested** over "COM" and Bluetooth, with the command-line tool [`tools/fw_update.py`](../firmware/poc-gamepad/tools/fw_update.py) and the Workbench's Firmware card ("Install firmware"). Recovery in the Workbench is not built yet. This note records how updates work; [firmware-update-research.md](firmware-update-research.md) records what was tried and measured on the way, and open questions. Both exist so the firmware, the Workbench and the HIL stay in step.

There are two ways to put new firmware on a board:

| | Standard update | Recovery |
|---|---|---|
| For | Normal updates to a working board | A blank board, a board that won't start, or going back to a known image |
| Done by | Our firmware, from the Workbench | The ESP32-S3's built-in bootloader, from the Workbench (Espressif's esptool-js) |
| Links | Bluetooth (NUS) or USB serial ("COM") | USB serial ("COM"), or the native "USB" port in download mode |
| Image | `firmware.bin` (app only) | `firmware.factory.bin` (whole flash: bootloader, partition table, app) |
| Settings and pairings | Kept | **Erased** (the factory image writes blank bytes over the settings area) |
| If it goes wrong | The board rolls back to the previous firmware by itself | Repeat the recovery; the bootloader in ROM can't be overwritten |
| Access | Admin level; over Bluetooth, only on an encrypted (paired) link | Physical access to the board |

Both images come from the CI firmware build (see [CONTRIBUTING.md](../CONTRIBUTING.md#firmware-builds)), with SHA-256 sums.

## Standard update

![Update flow: send the new version into the spare slot, check it, restart on a 15-second trial, then keep it or roll back to the old version by itself](images/firmware-update-flow.svg)

The board has two app slots of 6.25 MB each (`default_16MB.csv`), and the firmware is about 730 KB. An update writes the new image into the slot that isn't running, checks it, and switches to it on the next start. The running firmware isn't touched until the new one has proven itself.

Flow:

1. The tool reads the board's identity and slots (`FW?`, `SLOTS?`), and refuses an image built for a different profile or chip (see [Image identity](#image-identity)).
2. `OTA BEGIN <size> <sha256>` (admin level). The firmware erases the spare slot as data arrives.
3. The image is sent in chunks at increasing offsets. The firmware answers with the next offset it expects, so a lost chunk is resent rather than corrupting the image (see [Data paths](#data-paths)).
4. The tool checks the board's copy with `OTA SUM 0 <size>` before finishing, and if it differs, bisects with smaller `OTA SUM` ranges to report the first wrong byte.
5. `OTA END`: the firmware hashes the image **as read back from flash** and compares it with the SHA-256 from `OTA BEGIN`, checks it is a valid ESP32-S3 app and carries this firmware's profile and chip, then selects the slot for the next boot and restarts. `OTA ABORT`, or 30 s without data, leaves the running firmware as it was.
6. **Trial:** the new firmware starts "pending". It is kept once it has run for 15 s with the loop watchdog on (a hang of more than 5 s restarts it). If it crashes, hangs or restarts before then, the bootloader goes back to the previous slot, and the old firmware reports `rollback=1` in `FW?`.
7. The tool reconnects and reports whether the new version was kept or rolled back.

While a firmware is on trial, `OTA BEGIN` is refused (`ERR trial`): the other slot holds the fallback and must not be overwritten.

`BOOT <n>` switches to the other slot by hand, with the same trial, so a bad switch also falls back by itself.

How it is built:

- Rollback uses the Arduino core's prebuilt bootloader (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y`). The firmware overrides `verifyRollbackLater()` so the core doesn't mark every new app good at start-up, and marks itself good at the end of the trial.
- The firmware remembers each slot's version, and the slot it asked to boot, in NVS (namespace `ogfw`), so `FW?` can name both versions and spot a rollback.
- Test builds `esp32s3-crashtest` and `esp32s3-hangtest` (in `platformio.ini`) crash or hang 8 s after start, to check the rollback.

On a board with the LED ring fitted, the ring shows the update as it happens: progress while the image arrives, green once it's checked, the trial after the restart, and whether the new firmware was kept or rolled back. See [the ring](../firmware/poc-gamepad/README.md#optional-12-led-ring).

### Image identity

Arduino builds always say "arduino-lib-builder" as their project name in the app description, so that can't tell our images apart. The firmware carries its own marker string instead:

```
POGFW1:<profile>:<chip>:<version>      e.g. POGFW1:pog/poc:esp32s3:00f974a
```

The version comes from `git describe --tags --always --dirty` at build time (`scripts/fw_version.py`), or from the `POG_FW_VERSION` environment variable. The firmware finds the marker while the image streams in (`lib/fw_marker`, with unit tests) and refuses an image without one, or for another profile or chip (`ERR image`). The tool checks the same before starting.

This guards against mistakes, not tampering: anyone with the admin PIN can install any image that carries a matching marker. Signed images (ESP-IDF secure boot, or a signature checked by the firmware) are a later step.

### Data paths

| Link | How the data is sent | Measured (macOS, about 730 KB) |
|---|---|---|
| "COM" (CH340, 115200 baud) | `OTA DATA <offset> <base64>` lines of 384 bytes, one at a time | About 6 KB/s, 130 s |
| Bluetooth, console (NUS) | The same `OTA DATA` lines | About 2 KB/s: NUS only accepts writes with response, one round trip per write. Kept as a fallback |
| Bluetooth, data service | Binary packets on a dedicated characteristic, writes without response | 8.5 KB/s steady, 84 s, on the final firmware. Earlier runs ranged 3–17 KB/s |

The Bluetooth data service:

- Service `3d8a7fa9-d019-4ea3-b79e-f7910a0287f9`, characteristic `5d31102c-4701-4c30-9561-668b107a9609`: write, write without response, notify. Writes need an encrypted (paired) link, and are only accepted after `OTA BEGIN` on the console (admin level).
- Each packet is `[offset: u32 little-endian][data]`, up to the link's write size (249 bytes of data on macOS).
- The board acknowledges by notification, `[next offset: u32][flags: u8]`, every 2048 bytes or after 20 ms with no data. Flag bit 0 means it saw a gap (a lost or out-of-order packet) and the sender should rewind to that offset.
- The sender keeps at most 8 KB unacknowledged. With 16 KB, the board ran short of Bluetooth buffers: packets were dropped and acknowledgements failed.
- At `OTA BEGIN` the board asks for a 15 ms connection interval and the largest data length (251).
- Packets are queued from the Bluetooth task to the main loop, which writes flash (64 packets deep).

### What was learnt while testing

- **One write per line over NUS.** Each write to NUS is a separate notification, and the host may lose pieces when a reply is printed in parts. Console replies and logs are now built in full and sent as one write, which fixed truncated `OTA SUM` replies.
- **"COM" needs one line at a time during an update.** While flash is being erased, the CPU's cache is off and the UART's hardware buffer overflows if more lines are already on their way, giving damaged lines (`ERR unknown`, `ERR data`). The tool sends the next line only after the reply, and treats those errors as lost lines and resends.
- **Read-back hash at `OTA END`.** A few early Bluetooth runs with many gaps ended in `ERR hash`, although `OTA SUM` checks of the board's copy matched the file. The cause wasn't found. Since `OTA END` hashes what is actually in flash (rather than a running hash of the data as it arrived), and the tool verifies with `OTA SUM` first, every run has passed.
- **Speed over Bluetooth depends mostly on the host.** The board's counters (`OTA?` shows packets, queue depth, drops, gaps, failed notifications) showed a queue depth of 1 and no drops, so the board wasn't the limit; macOS's Bluetooth stack (through `bleak`) was. Chrome's Web Bluetooth, Windows, Linux and Android are still to be measured.

### Tested on the board (macOS, 2026-12-08)

| Check | Result |
|---|---|
| Update over "COM" | Verified, kept after the trial |
| Update over Bluetooth (data service) | Verified, kept after the trial; 84 s |
| Image that crashes 8 s after start | Rolled back by itself; `FW?` shows `rollback=1` |
| Image that hangs 8 s after start | Watchdog restart, rolled back by itself |
| `BOOT 0` / `BOOT 1` | Switches, with a trial; `BOOT 9` → `ERR no_such_slot`, `BOOT x` → `ERR args` |
| `OTA BEGIN` while on trial | `ERR trial` |
| Random bytes, no marker, another profile's marker, truncated image | `ERR image` |
| Wrong SHA-256 | `ERR hash` |
| Other errors seen | `ERR size`, `ERR args`, `ERR notactive`, `ERR offset` |

### Command-line tool

```sh
cd firmware/poc-gamepad
uv run --with pyserial tools/fw_update.py --port <COM port> .pio/build/esp32s3/firmware.bin
uv run --with bleak tools/fw_update.py --ble --pin <admin PIN> .pio/build/esp32s3/firmware.bin
uv run --with pyserial tools/fw_update.py --port <COM port> --status     # FW? and SLOTS?
uv run --with pyserial tools/fw_update.py --port <COM port> --boot 0     # switch slot
```

Over Bluetooth the computer must already be paired with the board, and the admin PIN set (`SET pinadmin …` over "COM"). `--text` uses the console path over Bluetooth instead of the data service; `-v` shows each command.

### Commands

These follow the HIL's existing slot commands, and add the upload itself:

| Command | Level | Reply | HIL |
|---|---|---|---|
| `SLOTS?` | read | `SLOTS running=<n> boot=<n> count=<n> <i>=<sha256>/<state>/<project>/<version> …`, the HIL's format | In the HIL |
| `BOOT <n> [WIPE]` | admin | `OK`, then restart into slot `<n>`; `WIPE` erases settings first. Same errors as the HIL | In the HIL |
| `FW?` | read | `FW version=<v> profile=<p> chip=<c> slot=<n> state=<s> trial_ms=<n> rollback=0\|1 0=<version> 1=<version>` | New: HIL candidate |
| `OTA BEGIN <size> <sha256>` | admin | `OK` or `ERR args\|size\|busy\|trial\|no_slot\|begin` | New: HIL candidate |
| `OTA DATA <offset> <base64>` | admin | `OK <next offset>` or `ERR offset <next offset>\|data\|image\|notactive` | New: HIL candidate |
| `OTA SUM <offset> <length>` | admin | `SUM <sha256>` of that range as written to flash, or `ERR range\|read` | New: HIL candidate |
| `OTA END` | admin | `OK slot=<n> restarting`, or `ERR hash\|image\|size\|notactive` | New: HIL candidate |
| `OTA ABORT` | admin | `OK` | New: HIL candidate |
| `OTA?` | read | `OTA idle\|receiving <bytes>/<size>\|ready slot=<n>`, then Bluetooth data-path counters | New: HIL candidate |

[command-set.md](command-set.md) has the full console command list.

## Recovery

Recovery bypasses our firmware and talks to the ESP32-S3's ROM bootloader, which is always there. The Workbench will include it, using [esptool-js](https://github.com/espressif/esptool-js) over Web Serial, as a separate "Recover a board" section with a clear warning that settings and pairings are erased.

- **Over "COM" (CH340):** the page resets the board into the bootloader by itself, through the port's DTR/RTS lines.
- **Over the native "USB" port:** in normal use this port is the USB gamepad, not a serial port. Put the board into download mode first: hold BOOT, press and release RST, release BOOT. A "USB JTAG_serial debug unit" port appears. Press RST after flashing.
- Write `firmware.factory.bin` at `0x0`. esptool checks each block's hash on the chip, so the known problem with *reading* flash over the CH340 on macOS ([hardware inventory](hardware-inventory.md)) doesn't affect writing.

Until then, the same can be done from the command line:

```sh
uvx esptool --chip esp32s3 --port <port> write-flash 0x0 firmware.factory.bin
```

# Firmware updates: research notes

Notes from building and testing firmware updates over Bluetooth and "COM" (December 2026), for anyone who picks this area up next. [firmware-updates.md](firmware-updates.md) describes how updates work now; this page records **how we got there**: what was tried, what was measured, what didn't work, and what is still open.

All measurements: macOS on Apple Silicon, `bleak` (Python) for Bluetooth, the ESP32-S3 N16R8 dual USB-C board, about 730 KB images, NimBLE-Arduino 2.6.0, Arduino core 3.3.12.

## Where to find things

| What | Where |
|---|---|
| Update logic, trial, rollback, `OTA …`/`FW?` commands | `firmware/poc-gamepad/src/fw_update.{h,cpp}` |
| Bluetooth data service (binary path) | `firmware/poc-gamepad/src/ota_ble.{h,cpp}` |
| Slot listing and `BOOT` (ported from the HIL) | `firmware/poc-gamepad/src/slots.{h,cpp}` |
| Image identity marker, with unit tests | `firmware/poc-gamepad/lib/fw_marker/`, `test/test_fw_marker/` |
| Version stamping at build time | `firmware/poc-gamepad/scripts/fw_version.py` |
| Host tool (serial and Bluetooth, verify, bisect, trial watch) | `firmware/poc-gamepad/tools/fw_update.py` |
| Images that crash or hang, to test rollback | `pio run -e esp32s3-crashtest`, `-e esp32s3-hangtest` |

## Timeline of the Bluetooth path

| Step | Change | Result |
|---|---|---|
| 1 | Text commands (`OTA DATA <offset> <base64>`) over the NUS console, one write each | About **2 KB/s**. Works, but slow |
| 2 | Writes *without* response to NUS, to stop waiting for each round trip | **Silently ignored.** NUS-NimBLE-Serial's RX characteristic only has the WRITE property, so the host's write-without-response packets are dropped without an error. Easy to miss: nothing fails, the board just never sees the data |
| 3 | A separate GATT service for update data: binary packets `[offset][bytes]`, writes without response, acknowledgements by notification | First run **9.6 KB/s** (74 s) |
| 4 | Larger window (16 KB unacknowledged) | Worse: queue overflow, dropped packets, gaps, and failed notifications (the NimBLE host ran out of buffers ("mbufs") for the acknowledgements) |
| 5 | Window back to 8 KB, board queue 64 deep with a 200 ms wait instead of dropping | No more drops. Speed 3–17 KB/s, varying from run to run |
| 6 | Intermittent `ERR hash` at `OTA END` (see below); `OTA END` now hashes the image read back from flash; the tool verifies with `OTA SUM` before `OTA END` | Every run since has passed |
| 7 | Replies and logs sent as one write per line over NUS | Fixed truncated `OTA SUM` replies |
| 8 | Final firmware | **8.5 KB/s steady, 84 s**, verified and kept |

For comparison, "COM" (CH340 at 115200 baud, base64 text) gives about 6 KB/s, 130 s.

## Findings

### The host is the bottleneck, not the board

`OTA?` reports the board-side counters for the Bluetooth path: `ble=<packets>/<max queued>/<drops>/<gaps>/<notify fails> itvl=<connection interval> mtu=<mtu>`. In the good runs the queue never held more than 1 packet, with no drops and no failed notifications: the main loop writes flash faster than packets arrive. So the speed is set by how many packets the host sends per connection event.

On macOS, the first transfer after connecting was often the fastest (up to 17 KB/s), and later ones on the same connection about 4 KB/s. We didn't find out why. macOS doesn't let an app choose the connection interval; the board's request for 15 ms (`updateConnParams(12,12,0,400)`) may or may not be granted, and `OTA?` shows what was.

### Flow control: keep the window small

The sender may have at most 8 KB unacknowledged; the board acknowledges every 2 KB, or after 20 ms with no data (so the tail of the image is acknowledged too). A bigger window didn't go faster: it overflowed the board's Bluetooth buffers. If a packet goes missing, the board sees a jump in offsets, drops the later packets, and sends a notification with the "gap" flag and the offset it wants; the sender rewinds to it. Gap notifications are limited to one per 100 ms so a burst of out-of-order packets doesn't flood the link.

The tool also recovers from a lost acknowledgement: after 1 s without one, it asks `OTA?` over the console for the board's position and carries on from there.

### The unexplained `ERR hash`

A few early Bluetooth runs, all with many gaps and rewinds, ended with `ERR hash` at `OTA END`, although `OTA SUM` over every prefix of the image matched the file. At that time the board hashed the data as it arrived (a running SHA-256), and the suspicion is that a duplicate or rewound packet was fed to the hash differently from how it was written to flash. We didn't prove it. The fix was to stop keeping a running hash and instead hash the slot's contents at `OTA END`, which checks exactly what will run. If `ERR hash` ever appears again, `tools/fw_update.py` bisects with `OTA SUM` and prints the first byte that differs.

### "COM" can't take lines back to back during an update

Sending two `OTA DATA` lines without waiting for the first reply gave `ERR unknown` and `ERR data`: damaged lines. While the ESP32 erases or writes flash, its cache is off and interrupts that run from flash are delayed; the UART's 128-byte hardware FIFO overflows before the driver empties it. A larger software buffer (`Serial.setRxBufferSize(2048)`) doesn't help, because the bytes are lost before they reach it. So the tool sends one line at a time over "COM", and treats those errors as lost lines.

Separately, the CH340 on macOS is known to lose bytes on **reads** of flash with esptool ([hardware inventory](hardware-inventory.md)); writing through our own firmware was unaffected.

### NUS: one notification per write

The NUS console sends each `write()` as its own notification. A reply printed in pieces (a hash byte by byte, or `printf` in several calls) becomes many small notifications, and under load the host lost some, giving truncated replies. All console output now goes through a line buffer and leaves as one write per line. Anything that prints to NUS should keep it that way.

### Arduino-specific traps

- **Rollback needs `verifyRollbackLater()`.** The Arduino core marks a new app as valid at start-up unless the sketch defines `extern "C" bool verifyRollbackLater() { return true; }`. Without it, rollback never happens.
- **The app description doesn't identify our firmware.** Arduino builds always report project `arduino-lib-builder` and the core's version in `esp_app_desc_t` (you can see it in `SLOTS?`). Hence our own marker string, `OGPADFW1:<profile>:<chip>:<version>`, found by scanning the image as it streams in.
- **`Preferences::getString` on a missing key logs an error** (`[E] … nvs_get_str len fail`) on the console. A host tool that takes the first non-`#` line as the reply will misread it. Check with `isKey()` first, and make tools skip ESP log lines (`fw_update.py` and the WB's `console-client.js` do).
- **The NUS greeting can contain a NUL byte** on connect; the tool strips them.

## How to repeat the tests

1. Build two images with different versions so you can tell them apart:
   ```sh
   OGPAD_FW_VERSION=test-a pio run -e esp32s3 && cp .pio/build/esp32s3/firmware.bin /tmp/a.bin
   OGPAD_FW_VERSION=test-b pio run -e esp32s3 && cp .pio/build/esp32s3/firmware.bin /tmp/b.bin
   ```
2. Flash one over "COM" as usual. Updates are refused while the board is on trial, so wait 15 s after each start (or check `FW?` for `state=valid` or `undefined`).
3. Over Bluetooth, pair the computer with the board first, then set an admin PIN over "COM" with `SET pinadmin <pin>` (without `SAVE`, it lasts until the next restart).
4. Run `tools/fw_update.py` (see [firmware-updates.md](firmware-updates.md#command-line-tool)); add `-v` to see each command, and `--window-bytes` to try other window sizes. The tool prints the rewinds it needed and the board's `OTA?` counters.
5. Rollback: install the image from `pio run -e esp32s3-crashtest` or `-e esp32s3-hangtest`; about 10 s after it starts the board should be back on the previous version, with `rollback=1` in `FW?`.

## Open questions and ideas

- **Web Bluetooth in Chrome** (the WB's future firmware panel): measure on macOS, Windows, Linux and Android. Chrome's `writeValueWithoutResponse` may pace differently from `bleak`.
- **Windows, Linux and Android hosts** with `bleak` (or nRF Connect for a quick check of the connection interval and MTU they grant).
- **2M PHY:** not requested yet. The ESP32-S3 supports it; asking for it at `OTA BEGIN` may double the air rate where the host agrees.
- **Why the first transfer per connection is faster on macOS**, and whether reconnecting before an update helps.
- **L2CAP connection-oriented channels** would avoid GATT overhead and give built-in flow control, but Web Bluetooth doesn't support them, so they'd only help native tools.
- **Compression:** the image compresses from 729 KB to 453 KB with zlib level 9 (38% smaller), so a compressed transfer could save about a third of the time. ESP-IDF has no built-in decompressing OTA writer; it would need a decompressor in the firmware.
- **Signed images:** today the SHA-256 and marker guard against mistakes, not tampering.
- **Faster "COM":** a higher baud rate (e.g. 921600) during an update, if the CH340 and macOS keep up; the one-line-at-a-time limit stays.
- **Port the `OTA …` commands to the HIL**, which has `SLOTS?`/`BOOT` but no upload (see [command-set.md](command-set.md)).

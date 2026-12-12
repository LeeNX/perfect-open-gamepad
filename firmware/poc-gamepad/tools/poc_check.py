#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later

"""End-to-end check for the Perfect Open Gamepad (POG) PoC firmware.

Drives the gamepad through the serial debug console on the "COM" port and
reads the resulting HID input reports on this computer, over USB or BLE.

Requirements: pip install hidapi pyserial

Usage:
    python poc_check.py --port /dev/cu.usbserial-1130 --link usb
    python poc_check.py --port /dev/cu.usbserial-1130 --link ble   # pair first
    python poc_check.py --port /dev/cu.usbserial-1130 --link sinput  # blemode sinput, paired

Notes:
  - On macOS, opening the CH340 "COM" port resets the board, even with DTR and
    RTS held low. The script waits for the HID device to come back first.
  - For SInput, set blemode sinput (SET blemode sinput, SAVE, REBOOT), then
    have the host forget the board and pair it again: the IDs and report
    layout change. Back to generic the same way.
  - For BLE, unplug the "USB" cable (the firmware prefers USB when present)
    and pair "POG PoC" with this computer before running.
"""

import argparse
import sys
import time

import hid
import serial

# (vendor_id, product_id) for each link.
LINKS = {
    "usb": (0x303A, 0x1001),  # Arduino core TinyUSB defaults (the descriptor is our own)
    "ble": (0xE502, 0xBBAB),  # ESP32-BLE-Gamepad defaults
    "sinput": (0x2E8A, 0x10C6),  # SInput's IDs, which SDL3 and Steam look for (blemode sinput)
}

# Reports that carry the gamepad's state, by link (SInput also sends 0x02,
# replies to the host's commands).
STATE_REPORT_ID = {"sinput": 0x01}


def decode(link, r):
    """Decode a report into (buttons, x, y) in each link's native units."""
    if link == "sinput":
        # id 0x01, plug, charge, buttons 0-3, then int16 LE sticks; buttons
        # 1-4 are South/East/West/North (bits 0-3), 5-6 the shoulders
        # (buttons_1 bits 2-3); same signed range as USB.
        buttons = (r[3] & 0x0F) | (((r[4] >> 2) & 0x03) << 4)
        x = int.from_bytes(r[7:9], "little", signed=True)
        y = int.from_bytes(r[9:11], "little", signed=True)
        return buttons, x, y
    if link == "usb":
        # id, buttons (6 bits), x (int16 LE), y (int16 LE); -32767..32767, 0 = centre
        buttons = r[1] & 0x3F
        x = int.from_bytes(r[2:4], "little", signed=True)
        y = int.from_bytes(r[4:6], "little", signed=True)
    else:
        # id, buttons (u8 for <= 8 buttons), x (u16 LE), y (u16 LE); 0..32767
        buttons = r[1]
        x = int.from_bytes(r[2:4], "little")
        y = int.from_bytes(r[4:6], "little")
    return buttons, x, y


# (command, expected buttons, expected x, expected y) per link.
# fmt: off
STEPS = [
    ("RESET",         0b000, {"usb": 0, "ble": 16383},    {"usb": 0, "ble": 16383}),
    ("PRESS 1",       0b001, {"usb": 0, "ble": 16383},    {"usb": 0, "ble": 16383}),
    ("PRESS 3",       0b101, {"usb": 0, "ble": 16383},    {"usb": 0, "ble": 16383}),
    ("RELEASE 1",     0b100, {"usb": 0, "ble": 16383},    {"usb": 0, "ble": 16383}),
    ("AXIS x 32767",  0b100, {"usb": 32767, "ble": 32767}, {"usb": 0, "ble": 16383}),
    ("AXIS y -32767", 0b100, {"usb": 32767, "ble": 32767}, {"usb": -32767, "ble": 0}),
    ("AXIS x -16000", 0b100, {"usb": -16000, "ble": 8383}, {"usb": -32767, "ble": 0}),
    ("RESET",         0b000, {"usb": 0, "ble": 16383},    {"usb": 0, "ble": 16383}),
]
# fmt: on


def find_gamepad(vid, pid):
    for d in hid.enumerate(vid, pid):
        if d["usage_page"] == 1 and d["usage"] == 5:
            return d
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", required=True, help='serial port of the "COM" connector')
    ap.add_argument("--link", choices=LINKS, required=True)
    ap.add_argument("--timeout", type=float, default=30.0, help="seconds to wait for the HID device")
    args = ap.parse_args()
    vid, pid = LINKS[args.link]
    expect = "usb" if args.link == "sinput" else args.link  # SInput's sticks are signed, as USB's

    s = serial.Serial()
    s.port, s.baudrate, s.timeout = args.port, 115200, 0.2
    s.dtr = s.rts = False
    s.open()

    # The board may have reset on open: wait for the device to (re)appear.
    time.sleep(1.0)
    deadline = time.time() + args.timeout
    dev = None
    while time.time() < deadline and not (dev := find_gamepad(vid, pid)):
        time.sleep(0.2)
    if not dev:
        print(f"FAIL: no {args.link.upper()} gamepad {vid:04x}:{pid:04x} found within {args.timeout:.0f}s")
        return 1
    time.sleep(1.5 if args.link == "usb" else 3.0)  # let the link settle
    s.reset_input_buffer()

    h = hid.device()
    h.open_path(dev["path"])
    h.set_nonblocking(True)

    def drain():
        last = None
        while r := h.read(64):
            if r[0] == STATE_REPORT_ID.get(args.link, r[0]):
                last = r
        return last

    # The firmware sends on change, plus a heartbeat every second, so wait for
    # one report as a baseline. A command that changes nothing (e.g. the first
    # RESET) produces no new report; compare against the last one instead.
    time.sleep(1.2)
    last = drain()
    failures = 0
    for cmd, eb, ex, ey in STEPS:
        s.write((cmd + "\n").encode())
        time.sleep(0.2)
        text = s.read(2048).decode(errors="replace")
        replies = [line for line in text.splitlines() if line and not line.startswith("#")]
        r = drain() or last
        if not r:
            print(f"FAIL {cmd:15} reply={'|'.join(replies)} report=(none)")
            failures += 1
            continue
        last = r
        got = decode(args.link, r)
        want = (eb, ex[expect], ey[expect])
        ok = replies[-1:] == ["OK"] and got == want
        failures += not ok
        status = "ok  " if ok else "FAIL"
        detail = f"buttons={got[0]:#04x} x={got[1]:6} y={got[2]:6}"
        expected = "" if ok else f"  expected buttons={want[0]:#04x} x={want[1]} y={want[2]}"
        print(f"{status} {cmd:15} reply={'|'.join(replies):4} {detail}{expected}")

    s.write(b"DEBUG OFF\n")
    h.close()
    s.close()
    print(f"{args.link.upper()}: {'PASS' if failures == 0 else f'{failures} FAILED'}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())

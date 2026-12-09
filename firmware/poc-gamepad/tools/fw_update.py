#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later

"""Install a firmware update over the console ("COM" serial or Bluetooth NUS).

Uses the firmware's own update commands (OTA BEGIN / DATA / END), keeps
settings, and checks the result: after the restart it waits for the new
firmware's trial and reports whether it was kept or rolled back. See
docs/firmware-updates.md.

    uv run --with pyserial tools/fw_update.py --port /dev/cu.usbserial-XXXX firmware.bin
    uv run --with bleak tools/fw_update.py --ble --pin <admin PIN> firmware.bin
    uv run --with pyserial tools/fw_update.py --port ... --status        # FW? and SLOTS? only
    uv run --with pyserial tools/fw_update.py --port ... --boot 0        # switch slot (BOOT 0)

Over Bluetooth the board must be paired with this computer, so the link is
encrypted, and the admin PIN must be set (SET pinadmin on "COM").
"""

from __future__ import annotations

import argparse
import asyncio
import base64
import hashlib
import re
import struct
import sys
import time

CHUNK = 384  # bytes per OTA DATA line; the firmware's kOtaChunkMax
TRIAL_S = 15  # the firmware's kTrialMs
# ESP-IDF log lines: Arduino style "[  1234][E][file.cpp:12] ..." and IDF style "E (1234) tag: ...".
ESP_LOG = re.compile(r"^(\[\s*\d+\]\[[EWIDV]\]|[EWIDV] \(\d+\) )")
MARKER = re.compile(rb"POGFW1:([!-~]{1,40}):([!-~]{1,40}):([!-~]{1,40})\x00")


def image_marker(data: bytes) -> tuple[str, str, str] | None:
    for m in MARKER.finditer(data):
        fields = [f.decode() for f in m.groups()]
        if ":" not in fields[2]:
            return fields[0], fields[1], fields[2]
    return None


def kv(line: str) -> dict[str, str]:
    return dict(re.findall(r"(\S+?)=(\S+)", line))


class Link:
    """One command, one reply line; '#' log lines are printed and skipped."""

    # OTA DATA lines in flight before waiting for a reply. Serial: 1, because
    # while the board erases flash its UART can't keep up (bytes would be lost).
    window = 1

    def __init__(self, verbose: bool):
        self.verbose = verbose

    async def send_line(self, text: str) -> None:
        raise NotImplementedError

    async def read_line(self, timeout: float) -> str | None:
        raise NotImplementedError

    async def close(self) -> None:
        pass

    async def flush(self) -> None:
        """Drop replies still on their way (after a timeout)."""
        while await self.read_line(0.3) is not None:
            pass

    async def command(self, cmd: str, timeout: float = 5.0) -> str:
        await self.send_line(cmd)
        return await self.next_reply(cmd, timeout)

    async def next_reply(self, cmd: str, timeout: float = 5.0) -> str:
        deadline = time.monotonic() + timeout
        word = cmd.split()[0].upper()
        while (left := deadline - time.monotonic()) > 0:
            line = await self.read_line(left)
            if line is None:
                break
            # Skip log lines: ours ("# ..."), the NUS greeting, and ESP-IDF's.
            if not line or line.startswith(("#", "hello ")) or ESP_LOG.match(line):
                if line and self.verbose:
                    print(f"  {line}")
                continue
            if word.endswith("?") and not line.upper().startswith(word[:-1]) and not line.startswith("ERR"):
                continue
            return line
        raise TimeoutError(f"no reply to {cmd.split()[0]} {cmd.split()[1] if ' ' in cmd else ''}".strip())

    async def wait_ready(self, timeout: float) -> None:
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            try:
                if await self.command("PING", 1.0) == "PONG":
                    return
            except TimeoutError:
                pass
        raise TimeoutError("board did not answer PING")


class SerialLink(Link):
    def __init__(self, port: str, verbose: bool):
        super().__init__(verbose)
        import serial  # pyserial

        self.port_name = port
        self.ser = serial.Serial(port, 115200, timeout=0.05)
        self.buf = b""

    async def send_line(self, text: str) -> None:
        self.ser.write((text + "\n").encode())

    async def read_line(self, timeout: float) -> str | None:
        deadline = time.monotonic() + timeout
        while b"\n" not in self.buf:
            if time.monotonic() > deadline:
                return None
            self.buf += self.ser.read(4096)
            await asyncio.sleep(0)
        line, self.buf = self.buf.split(b"\n", 1)
        return line.decode(errors="replace").strip()

    async def reopen(self) -> None:
        pass  # the CH340 port stays open across the board's restart

    async def close(self) -> None:
        self.ser.close()


class BleLink(Link):
    window = 6
    OTA_DATA = "5d31102c-4701-4c30-9561-668b107a9609"  # fast update data path (src/ota_ble.h)
    NUS_RX = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
    NUS_TX = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"
    NUS = "6e400001-b5a3-f393-e0a9-e50e24dcca9e"

    def __init__(self, name: str | None, verbose: bool):
        super().__init__(verbose)
        self.name = name
        self.client = None
        self.queue: asyncio.Queue[str] = asyncio.Queue()
        self.partial = ""
        self.ota_char = None
        self.acks: asyncio.Queue[tuple[int, bool]] = asyncio.Queue()

    async def open(self) -> None:
        from bleak import BleakClient, BleakScanner

        def match(d, adv):
            names = (adv.local_name or "", d.name or "")
            if self.name:
                return any(n == self.name for n in names)
            return self.NUS in [u.lower() for u in adv.service_uuids] or any(n.startswith("POG") for n in names)

        dev = await BleakScanner.find_device_by_filter(match, timeout=15)
        if not dev:
            raise TimeoutError("board not found over Bluetooth")
        self.client = BleakClient(dev)
        await self.client.connect()
        await self.client.start_notify(self.NUS_TX, self._on_notify)
        rx = self.client.services.get_characteristic(self.NUS_RX)
        # Each write fits one packet (MTU - 3), avoiding slow multi-packet "long writes".
        # NUS's RX characteristic only takes writes with response.
        self.write_size = max(20, min(getattr(rx, "max_write_without_response_size", 20), 512))
        self.ota_char = self.client.services.get_characteristic(self.OTA_DATA)
        if self.ota_char:
            await self.client.start_notify(self.OTA_DATA, self._on_ack)

    def _on_ack(self, _, data: bytearray) -> None:
        if len(data) >= 5:
            self.acks.put_nowait((struct.unpack_from("<I", data)[0], bool(data[4] & 1)))

    async def send_image(self, data: bytes, window_bytes: int, show) -> int:
        """Binary data path: packets [offset u32][bytes] as writes without response; returns resends."""
        payload = self.write_size - 4
        while not self.acks.empty():
            self.acks.get_nowait()
        acked = sent = resends = 0
        self.rewinds: list[tuple[int, int, str]] = []  # (resume offset, sent so far, why)
        while acked < len(data):
            while sent < len(data) and sent - acked < window_bytes:
                chunk = data[sent : sent + payload]
                await self.client.write_gatt_char(self.OTA_DATA, struct.pack("<I", sent) + chunk, response=False)
                sent += len(chunk)
            try:
                nxt, gap = await asyncio.wait_for(self.acks.get(), 1)
            except TimeoutError:
                # No acknowledgement: ask the console where the board is.
                m = re.match(r"OTA receiving (\d+)/", await self.command("OTA?"))
                if not m:
                    raise RuntimeError("update stopped on the board") from None
                nxt, gap = int(m.group(1)), True
                self.rewinds.append((nxt, sent, "timeout"))
            else:
                if gap:
                    self.rewinds.append((nxt, sent, "gap"))
            acked = max(acked, nxt)
            if gap:
                resends += 1
                sent = acked = nxt
            show(acked)
        return resends

    def _on_notify(self, _, data: bytearray) -> None:
        self.partial += data.decode(errors="replace").replace("\x00", "")
        while "\n" in self.partial:
            line, self.partial = self.partial.split("\n", 1)
            self.queue.put_nowait(line.strip())

    async def send_line(self, text: str) -> None:
        data = (text + "\n").encode()
        # The board holds each write until its console has read it, so nothing overruns.
        for i in range(0, len(data), self.write_size):
            await self.client.write_gatt_char(self.NUS_RX, data[i : i + self.write_size], response=True)

    async def read_line(self, timeout: float) -> str | None:
        try:
            return await asyncio.wait_for(self.queue.get(), timeout)
        except TimeoutError:
            return None

    async def reopen(self) -> None:
        # The board restarts after OTA END / BOOT: retry until it advertises again.
        await self.close()
        for attempt in range(6):
            await asyncio.sleep(3)
            try:
                await self.open()
                return
            except Exception as e:  # noqa: BLE001 (bleak raises several types)
                if attempt == 5:
                    raise
                print(f"  (reconnecting: {e})")

    async def close(self) -> None:
        if self.client and self.client.is_connected:
            await self.client.disconnect()


async def status(link: Link) -> dict[str, str]:
    fw = await link.command("FW?")
    print(fw)
    print(await link.command("SLOTS?", 10))
    return kv(fw)


async def watch_trial(link: Link, old_slot: str) -> int:
    await link.reopen()
    await link.wait_ready(40)
    fw = kv(await link.command("FW?"))
    if fw.get("rollback") == "1" or fw.get("slot") == old_slot:
        print(f"Rolled back: still running {fw.get('version')} in slot {fw.get('slot')}.")
        return 1
    print(f"Started {fw.get('version')} in slot {fw.get('slot')}, state {fw.get('state')}; waiting for its trial...")
    deadline = time.monotonic() + TRIAL_S + 30
    while time.monotonic() < deadline:
        await asyncio.sleep(2)
        try:
            await link.wait_ready(20)
            fw = kv(await link.command("FW?"))
        except TimeoutError:
            print("  (no answer; the board may be restarting)")
            await link.reopen()
            continue
        if fw.get("slot") == old_slot or fw.get("rollback") == "1":
            print(f"Rolled back: the new firmware failed its trial; running {fw.get('version')} again.")
            return 1
        if fw.get("state") == "valid":
            print(f"Kept: {fw.get('version')} passed its trial in slot {fw.get('slot')}.")
            return 0
    print("No result in time; check FW? by hand.")
    return 1


async def update(link: Link, data: bytes, args) -> int:
    marker = image_marker(data)
    if not marker:
        print("This file has no POG firmware marker; refusing to send it.")
        return 1
    print(f"Image: {len(data)} bytes, profile {marker[0]}, chip {marker[1]}, version {marker[2]}")
    fw = await status(link)
    if marker[0] != fw.get("profile") or marker[1] != fw.get("chip"):
        print(f"The board is {fw.get('profile')} / {fw.get('chip')}; refusing to send a different firmware.")
        return 1
    sha = hashlib.sha256(data).hexdigest()
    reply = await link.command(f"OTA BEGIN {len(data)} {sha}", 15)
    if reply != "OK":
        print(f"OTA BEGIN: {reply}")
        return 1
    start = time.monotonic()
    last_pct = [-1]

    def show(done: int) -> None:
        pct = done * 100 // len(data)
        if pct != last_pct[0]:
            rate = done / max(time.monotonic() - start, 0.001) / 1024
            print(f"\r  sent {pct:3d}%  {rate:5.1f} KB/s", end="", flush=True)
            last_pct[0] = pct

    if isinstance(link, BleLink) and link.ota_char and not args.text:
        print(f"  Bluetooth data path, {link.write_size - 4}-byte packets")
        resends = await link.send_image(data, args.window_bytes, show)
        if resends:
            print(f"\n  resent after {resends} gap(s)", end="")
        print(f"\n  {len(data)} bytes in {time.monotonic() - start:.1f} s")
        return await finish(link, fw, data)
    window = args.window or link.window
    confirmed = 0  # bytes the board has acknowledged
    sent = 0  # bytes sent, acknowledged or not
    inflight = 0  # OTA DATA lines awaiting a reply
    resyncs = 0
    last_shown = -1
    while confirmed < len(data):
        while inflight < window and sent < len(data):
            chunk = base64.b64encode(data[sent : sent + CHUNK]).decode()
            await link.send_line(f"OTA DATA {sent} {chunk}")
            sent = min(sent + CHUNK, len(data))
            inflight += 1
        try:
            reply = await link.next_reply("OTA", 8)
        except TimeoutError:
            reply = None
        if reply is not None:
            inflight -= 1
        parts = (reply or "").split()
        if parts[:1] == ["OK"] and len(parts) == 2:
            confirmed = max(confirmed, int(parts[1]))
        elif (
            reply is None
            or parts[:2] == ["ERR", "offset"]
            or reply
            in (
                "ERR unknown",
                "ERR args",
                "ERR toolong",
                "ERR data",
            )
        ):
            # The last four mean a line arrived damaged.
            # A lost line or reply: let the rest arrive, ask where the board is, resend from there.
            resyncs += 1
            if resyncs > 20:
                print("\nToo many resends; giving up.")
                await link.command("OTA ABORT")
                return 1
            await link.flush()
            status_line = await link.command("OTA?")
            m = re.match(r"OTA receiving (\d+)/", status_line)
            if not m:
                print(f"\nUpdate stopped on the board: {status_line}")
                return 1
            confirmed = sent = int(m.group(1))
            inflight = 0
        else:
            print(f"\nOTA DATA: {reply!r}")
            await link.command("OTA ABORT")
            return 1
        pct = confirmed * 100 // len(data)
        if pct != last_shown:
            rate = confirmed / max(time.monotonic() - start, 0.001) / 1024
            print(f"\r  sent {pct:3d}%  {rate:5.1f} KB/s", end="", flush=True)
            last_shown = pct
    if resyncs:
        print(f"\n  resent after {resyncs} lost line(s) or replies", end="")
    print(f"\n  {len(data)} bytes in {time.monotonic() - start:.1f} s")
    return await finish(link, fw, data)


async def verify(link: Link, data: bytes) -> bool:
    """Compare the board's hash of the received data (OTA SUM) with the file; on a
    mismatch, find the first differing byte. True if they match."""

    async def same(n: int) -> bool:
        reply = await link.command(f"OTA SUM 0 {n}", 20)
        return reply.split()[-1] == hashlib.sha256(data[:n]).hexdigest()

    if await same(len(data)):
        return True
    lo, hi = 0, len(data)
    while hi - lo > 1:
        mid = (lo + hi) // 2
        if await same(mid):
            lo = mid
        else:
            hi = mid
    print(f"Data on the board differs from the file from byte {lo}.")
    for r in getattr(link, "rewinds", []):
        if abs(r[0] - lo) < 8192 or abs(r[1] - lo) < 8192:
            print(f"  nearby resend: resumed at {r[0]}, had sent {r[1]} ({r[2]})")
    return False


async def finish(link: Link, fw: dict[str, str], data: bytes) -> int:
    if not await verify(link, data):
        print("Not installing: aborting the update.")
        await link.command("OTA ABORT")
        return 1
    print("Verified: the board's copy matches the file.")
    reply = await link.command("OTA END", 20)
    print(f"OTA END: {reply}")
    if not reply.startswith("OK"):
        return 1
    return await watch_trial(link, fw.get("slot", ""))


async def main() -> int:
    ap = argparse.ArgumentParser(description="Install firmware over the Perfect Open Gamepad (POG) console.")
    ap.add_argument("image", nargs="?", help="firmware.bin (app image) to install")
    ap.add_argument("--port", help='"COM" serial port')
    ap.add_argument("--ble", action="store_true", help="use Bluetooth (NUS) instead of serial")
    ap.add_argument("--name", help="Bluetooth name to look for (default: any POG board)")
    ap.add_argument("--pin", help="admin PIN, for Bluetooth")
    ap.add_argument("--status", action="store_true", help="only show FW? and SLOTS?")
    ap.add_argument("--boot", type=int, help="switch to this slot (BOOT n) and watch its trial")
    ap.add_argument("--window", type=int, help="OTA DATA lines in flight (default: 1 serial, 6 Bluetooth)")
    ap.add_argument("--text", action="store_true", help="Bluetooth: send data as OTA DATA lines on the console")
    ap.add_argument(
        "--window-bytes", type=int, default=8192, help="Bluetooth data path: bytes in flight (default 8192)"
    )
    ap.add_argument("-v", "--verbose", action="store_true", help="show the board's log lines")
    args = ap.parse_args()
    if not args.ble and not args.port:
        ap.error("give --port, or --ble")
    if not (args.status or args.boot is not None or args.image):
        ap.error("give an image, --status or --boot")

    if args.ble:
        link: Link = BleLink(args.name, args.verbose)
        await link.open()
    else:
        link = SerialLink(args.port, args.verbose)
    try:
        await link.wait_ready(15)
        if args.ble and args.pin:
            print(f"AUTH: {await link.command(f'AUTH {args.pin}')}")
        if args.status:
            await status(link)
            return 0
        if args.boot is not None:
            fw = await status(link)
            reply = await link.command(f"BOOT {args.boot}", 15)
            print(f"BOOT {args.boot}: {reply}")
            return await watch_trial(link, fw.get("slot", "")) if reply == "OK" else 1
        with open(args.image, "rb") as f:
            data = f.read()
        return await update(link, data, args)
    finally:
        await link.close()


if __name__ == "__main__":
    sys.exit(asyncio.run(main()))

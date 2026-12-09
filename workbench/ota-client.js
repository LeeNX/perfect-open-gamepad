// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// Firmware updates from the WB: the same steps as firmware/poc-gamepad/tools/
// fw_update.py, over the console client (any link) plus, on Bluetooth, the
// board's binary data service. See docs/firmware-updates.md. No DOM use, so
// it can be tested in Node against a simulated board.

export const OTA_SERVICE = '3d8a7fa9-d019-4ea3-b79e-f7910a0287f9';
export const OTA_DATA = '5d31102c-4701-4c30-9561-668b107a9609';
export const CHUNK = 384; // bytes per OTA DATA line (the firmware's kOtaChunkMax)
export const TRIAL_MS = 15000; // the firmware's kTrialMs
export const WINDOW_BYTES = 8192; // most unacknowledged bytes on the Bluetooth data path

const PREFIX = new TextEncoder().encode('POGFW1:');
const FIELD = /^[!-9;-~]{1,40}$/; // printable, no spaces or colons

// The firmware identity marker, "POGFW1:<profile>:<chip>:<version>\0", or null.
export function imageMarker(bytes) {
  outer: for (let i = 0; i + PREFIX.length < bytes.length; i++) {
    for (let k = 0; k < PREFIX.length; k++) if (bytes[i + k] !== PREFIX[k]) continue outer;
    let end = i + PREFIX.length;
    while (end < bytes.length && bytes[end] !== 0 && end - i < 140) end++;
    if (bytes[end] !== 0) continue;
    const parts = new TextDecoder().decode(bytes.subarray(i + PREFIX.length, end)).split(':');
    if (parts.length === 3 && parts.every((p) => FIELD.test(p)))
      return { profile: parts[0], chip: parts[1], version: parts[2] };
  }
  return null;
}

export async function sha256Hex(bytes) {
  const d = new Uint8Array(await crypto.subtle.digest('SHA-256', bytes));
  return Array.from(d, (b) => b.toString(16).padStart(2, '0')).join('');
}

function base64(bytes) {
  let s = '';
  for (const b of bytes) s += String.fromCharCode(b);
  return btoa(s);
}

// Check a file against the board's FW? reply (parsed). Returns { marker } or { error }.
export function checkImage(bytes, fw) {
  if (bytes.length < 1024) return { error: 'This file is too small to be a firmware image.' };
  if (bytes[0] !== 0xe9) return { error: 'This is not an ESP32 app image (use firmware.bin, not the factory image).' };
  const marker = imageMarker(bytes);
  if (!marker) return { error: 'This file has no POG firmware marker, so it isn’t firmware for this project.' };
  if (fw && (marker.profile !== fw.profile || marker.chip !== fw.chip))
    return {
      marker,
      error: `This firmware is for ${marker.profile} on ${marker.chip}; the board is ${fw.profile} on ${fw.chip}.`,
    };
  return { marker };
}

const BEGIN_ERRORS = {
  'ERR trial': 'The running firmware is still on trial; wait until it has been kept (at most 15 s), then try again.',
  'ERR size': 'The board refused the size: the file is too small or too large for a firmware slot.',
  'ERR no_slot': 'The board has no spare firmware slot.',
  'ERR denied': 'Needs admin access.',
  'ERR begin': 'The board could not start writing the spare slot.',
};
const END_ERRORS = {
  'ERR hash': 'The board’s copy doesn’t match the file’s SHA-256.',
  'ERR image': 'The board refused the image: not valid firmware for this board.',
  'ERR size': 'The board received the wrong number of bytes.',
};

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

class Cancelled extends Error {}

// One update. command(cmd, timeoutMs) sends a console command and resolves
// with its reply (rejects on timeout). dataPath, on Bluetooth, is
// { write(Uint8Array), nextAck(timeoutMs) -> {next, gap} | null, clearAcks() }.
export class Updater {
  constructor({ command, dataPath = null, onProgress = () => {}, onLog = () => {} }) {
    this.command = command;
    this.dataPath = dataPath;
    this.onProgress = onProgress;
    this.onLog = onLog;
    this.cancelled = false;
  }

  cancel() {
    this.cancelled = true;
  }

  checkCancel() {
    if (this.cancelled) throw new Cancelled('Cancelled.');
  }

  // Send, verify and install. Resolves { ok: true, slot } once the board
  // restarts into the new firmware, or { ok: false, message }.
  async install(bytes) {
    const n = bytes.length;
    const sha = await sha256Hex(bytes);
    this.onProgress({ phase: 'begin', done: 0, total: n });
    let reply = await this.command(`OTA BEGIN ${n} ${sha}`, 20000);
    if (reply === 'ERR busy') {
      // An earlier attempt that stopped half way: the board would drop it
      // after 30 s; abort it now and start again.
      this.onLog('An earlier update was still open on the board; aborting it and starting again.');
      await this.command('OTA ABORT');
      reply = await this.command(`OTA BEGIN ${n} ${sha}`, 20000);
    }
    if (reply !== 'OK') return { ok: false, message: BEGIN_ERRORS[reply] || `OTA BEGIN: ${reply}` };

    try {
      const start = Date.now();
      const progress = (done) =>
        this.onProgress({ phase: 'send', done, total: n, rate: done / Math.max((Date.now() - start) / 1000, 0.001) });
      if (this.dataPath) await this.sendBinary(bytes, progress);
      else await this.sendText(bytes, progress);
      this.onLog(`Sent ${n} bytes in ${((Date.now() - start) / 1000).toFixed(1)} s.`);

      this.onProgress({ phase: 'verify', done: n, total: n });
      const bad = await this.firstDifference(bytes);
      if (bad !== null) {
        await this.command('OTA ABORT').catch(() => {});
        return {
          ok: false,
          message: `The board’s copy differs from the file from byte ${bad}; nothing was installed.`,
        };
      }
      this.checkCancel();
      this.onProgress({ phase: 'end', done: n, total: n });
      reply = await this.command('OTA END', 20000);
      const m = /^OK slot=(\d+)/.exec(reply);
      if (!m) return { ok: false, message: END_ERRORS[reply] || `OTA END: ${reply}` };
      return { ok: true, slot: Number(m[1]) };
    } catch (err) {
      await this.command('OTA ABORT').catch(() => {});
      return { ok: false, message: err instanceof Cancelled ? 'Cancelled; nothing was installed.' : err.message };
    }
  }

  // Where the board is, after a lost line or acknowledgement.
  async boardPosition() {
    const st = await this.command('OTA?', 5000);
    const m = /^OTA receiving (\d+)\//.exec(st);
    if (!m) throw new Error(`The update stopped on the board (${st}).`);
    return Number(m[1]);
  }

  // Console path: one OTA DATA line at a time (needed on "COM": the board's
  // UART can't take more while it erases flash).
  async sendText(bytes, progress) {
    let pos = 0;
    let resyncs = 0;
    while (pos < bytes.length) {
      this.checkCancel();
      const end = Math.min(pos + CHUNK, bytes.length);
      let reply = null;
      try {
        reply = await this.command(`OTA DATA ${pos} ${base64(bytes.subarray(pos, end))}`, 8000);
      } catch {
        /* timeout: resync below */
      }
      const ok = /^OK (\d+)$/.exec(reply || '');
      if (ok) {
        pos = Number(ok[1]);
        progress(pos);
        continue;
      }
      // A lost or damaged line (or reply): ask where the board is, go on from there.
      if (reply === null || /^ERR (offset|unknown|args|toolong|data)\b/.test(reply)) {
        if (++resyncs > 20) throw new Error('Too many lost lines; giving up.');
        await sleep(300); // let a late reply arrive before asking
        pos = await this.boardPosition();
        continue;
      }
      throw new Error(reply === 'ERR image' ? END_ERRORS['ERR image'] : `OTA DATA: ${reply}`);
    }
    if (resyncs) this.onLog(`Resent after ${resyncs} lost line(s).`);
  }

  // Bluetooth data path: packets [offset u32 LE][bytes] as writes without
  // response; the board acknowledges with [next u32][flags], flag 1 = gap.
  async sendBinary(bytes, progress) {
    const path = this.dataPath;
    path.clearAcks();
    // Find the packet size: send one full-size packet and see how much
    // arrived (the browser doesn't say how large a write may be).
    let payload = 0;
    for (const size of [240, 178, 16]) {
      await path.write(packet(0, bytes.subarray(0, size))).catch(() => {});
      const ack = await path.nextAck(1500);
      const got = ack ? ack.next : await this.boardPosition();
      if (got >= size) {
        payload = size;
        break;
      }
      if (got > 0) {
        payload = got;
        break;
      }
    }
    if (!payload) throw new Error('The Bluetooth data path isn’t getting through.');
    this.onLog(`Bluetooth data path: ${payload}-byte packets.`);
    let acked = await this.boardPosition();
    let sent = acked;
    let rewinds = 0;
    path.clearAcks();
    while (acked < bytes.length) {
      this.checkCancel();
      while (sent < bytes.length && sent - acked < WINDOW_BYTES) {
        const len = Math.min(payload, bytes.length - sent);
        await path.write(packet(sent, bytes.subarray(sent, sent + len)));
        sent += len;
      }
      let ack = await path.nextAck(1000);
      if (!ack) ack = { next: await this.boardPosition(), gap: true };
      acked = Math.max(acked, ack.next);
      if (ack.gap) {
        if (++rewinds > 200) throw new Error('Too many lost packets; giving up.');
        sent = acked = ack.next;
      }
      progress(acked);
    }
    if (rewinds) this.onLog(`Resent after ${rewinds} gap(s).`);
  }

  // null if the board's copy matches, else the first byte that differs.
  async firstDifference(bytes) {
    const same = async (len) => {
      const reply = await this.command(`OTA SUM 0 ${len}`, 20000);
      return reply.split(' ').pop() === (await sha256Hex(bytes.subarray(0, len)));
    };
    if (await same(bytes.length)) return null;
    let lo = 0;
    let hi = bytes.length;
    while (hi - lo > 1) {
      const mid = (lo + hi) >> 1;
      if (await same(mid)) lo = mid;
      else hi = mid;
    }
    return lo;
  }
}

function packet(offset, data) {
  const p = new Uint8Array(4 + data.length);
  new DataView(p.buffer).setUint32(0, offset, true);
  p.set(data, 4);
  return p;
}

// A queue of acknowledgements from notifications, for dataPath.nextAck.
export class AckQueue {
  constructor() {
    this.items = [];
    this.waiters = [];
  }
  push(dataView) {
    if (dataView.byteLength < 5) return;
    const ack = { next: dataView.getUint32(0, true), gap: Boolean(dataView.getUint8(4) & 1) };
    const w = this.waiters.shift();
    if (w) w(ack);
    else this.items.push(ack);
  }
  next(timeoutMs) {
    if (this.items.length) return Promise.resolve(this.items.shift());
    return new Promise((resolve) => {
      const w = (ack) => {
        clearTimeout(t);
        resolve(ack);
      };
      const t = setTimeout(() => {
        this.waiters = this.waiters.filter((x) => x !== w);
        resolve(null);
      }, timeoutMs);
      this.waiters.push(w);
    });
  }
  clear() {
    this.items = [];
  }
}

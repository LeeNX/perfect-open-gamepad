// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// LED ring layout, the same maths as the firmware's lib/ring_map: "positions"
// count clockwise from 12 o'clock as the user sees the ring; "indexes" are the
// LEDs' places on the data chain (0 = first after DI). No browser APIs, so it
// can be tested in Node.

// LED index for a clock position, given the index at 12 o'clock (offset) and
// whether the chain runs anticlockwise (reverse).
export function indexFor({ count, offset, reverse }, position) {
  if (!count) return 0;
  let p = ((position % count) + count) % count;
  if (reverse) p = (count - p) % count;
  return (p + offset) % count;
}

// Clock position of an LED index: the inverse of indexFor.
export function positionOf(layout, index) {
  for (let p = 0; p < layout.count; p++) if (indexFor(layout, p) === index) return p;
  return -1;
}

// Parse "RING on=1 pin=21 count=12 offset=0 rev=0 test=-1".
export function parseRing(line) {
  if (!/^RING /.test(line)) return null;
  const kv = Object.fromEntries(
    line
      .slice(5)
      .trim()
      .split(/\s+/)
      .map((p) => p.split('=')),
  );
  return {
    on: kv.on === '1',
    pin: Number(kv.pin),
    count: Number(kv.count) || 0,
    offset: Number(kv.offset) || 0,
    reverse: kv.rev === '1',
    test: kv.test === undefined ? -1 : Number(kv.test),
  };
}

// Signal display, as the firmware's ringmap::signalLeds: LEDs lit for an RSSI.
export const SIGNAL_WEAK_DBM = -90;
export const SIGNAL_STRONG_DBM = -40;
export function signalLeds(rssi, count) {
  if (!count || rssi === null || rssi === undefined) return 0;
  if (rssi <= SIGNAL_WEAK_DBM) return 1;
  if (rssi >= SIGNAL_STRONG_DBM) return count;
  const f = (rssi - SIGNAL_WEAK_DBM) / (SIGNAL_STRONG_DBM - SIGNAL_WEAK_DBM);
  return Math.min(count, Math.max(1, 1 + Math.round(f * (count - 1))));
}

// Colour band, as ringmap::signalBand: good, fair or weak.
export function signalBand(rssi) {
  return rssi >= -65 ? 'good' : rssi >= -78 ? 'fair' : 'weak';
}

// Parse "RSSI weakest=-70 aa:bb:cc:dd:ee:ff=-70 11:22:33:44:55:66=na".
export function parseRssi(line) {
  if (!/^RSSI /.test(line)) return null;
  const num = (v) => (v === 'na' || v === undefined ? null : Number(v));
  const out = { weakest: null, links: [] };
  for (const part of line.slice(5).trim().split(/\s+/)) {
    const eq = part.lastIndexOf('=');
    if (eq < 0) continue;
    const key = part.slice(0, eq);
    const value = part.slice(eq + 1);
    if (key === 'weakest') out.weakest = num(value);
    else out.links.push({ addr: key, rssi: num(value) });
  }
  return out;
}

// Clock-face label for a position on a ring of `count` LEDs ("12", "3", …),
// or "" between the hours.
export function hourLabel(position, count) {
  const hours = (position * 12) / count;
  if (!Number.isInteger(hours)) return '';
  return String(hours === 0 ? 12 : hours);
}

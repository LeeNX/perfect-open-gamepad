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

// Clock-face label for a position on a ring of `count` LEDs ("12", "3", …),
// or "" between the hours.
export function hourLabel(position, count) {
  const hours = (position * 12) / count;
  if (!Number.isInteger(hours)) return '';
  return String(hours === 0 ? 12 : hours);
}

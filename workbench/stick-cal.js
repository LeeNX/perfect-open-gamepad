// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// JavaScript mirror of firmware/poc-gamepad/lib/stick_cal (for plotting the
// response in the Workbench). Keep in step with stick_cal.cpp.

export function shape(m, innerPermille, outerPermille, curve) {
  const inner = Math.min(innerPermille, 500) / 1000;
  const outer = Math.min(outerPermille, 500) / 1000;
  const k = Math.min(curve, 100) / 100;
  if (m <= inner) return 0;
  const span = 1 - inner - outer;
  let s = span > 0 ? (m - inner) / span : 1;
  if (s > 1) s = 1;
  return (1 - k) * s + k * s * s * s;
}

export function normalise(raw, axis) {
  const d = raw - axis.centre;
  if (d === 0) return 0;
  const span = d > 0 ? axis.max - axis.centre : axis.centre - axis.min;
  if (span <= 0) return 0;
  return Math.max(-1, Math.min(1, d / span));
}

// cfg: { x: {min, centre, max}, y: {...}, dzinner, dzouter, dzmode, curve, invx, invy, swapxy }
export function apply(rawX, rawY, cfg) {
  let nx = normalise(rawX, cfg.x);
  let ny = normalise(rawY, cfg.y);
  if (cfg.swapxy) [nx, ny] = [ny, nx];
  if (cfg.invx) nx = -nx;
  if (cfg.invy) ny = -ny;
  const out = (v) => Math.round(Math.max(-1, Math.min(1, v)) * 32767);
  if (cfg.dzmode === 'axial') {
    const sx = shape(Math.abs(nx), cfg.dzinner, cfg.dzouter, cfg.curve);
    const sy = shape(Math.abs(ny), cfg.dzinner, cfg.dzouter, cfg.curve);
    return { x: out(Math.sign(nx) * sx), y: out(Math.sign(ny) * sy) };
  }
  const r = Math.hypot(nx, ny);
  if (r <= 0) return { x: 0, y: 0 };
  const scale = shape(Math.min(r, 1), cfg.dzinner, cfg.dzouter, cfg.curve) / r;
  let ox = nx * scale;
  let oy = ny * scale;
  const len = Math.hypot(ox, oy);
  if (len > 1) {
    ox /= len;
    oy /= len;
  }
  return { x: out(ox), y: out(oy) };
}

// Parse "CAL valid=1 x=900/2200/3300 y=... dzinner=40 ... capture=range seen_x=a/b seen_y=c/d".
export function parseCal(line) {
  const kv = {};
  for (const m of line.matchAll(/(\w+)=(\S+)/g)) kv[m[1]] = m[2];
  const axis = (v) => {
    const [min, centre, max] = (v || '0/2047/4095').split('/').map(Number);
    return { min, centre, max };
  };
  const pair = (v) => (v ? v.split('/').map(Number) : null);
  return {
    valid: kv.valid === '1',
    x: axis(kv.x),
    y: axis(kv.y),
    dzinner: Number(kv.dzinner || 0),
    dzouter: Number(kv.dzouter || 0),
    dzmode: kv.dzmode || 'radial',
    curve: Number(kv.curve || 0),
    invx: kv.invx === '1',
    invy: kv.invy === '1',
    swapxy: kv.swapxy === '1',
    capturing: kv.capture === 'range',
    seenX: pair(kv.seen_x),
    seenY: pair(kv.seen_y),
  };
}

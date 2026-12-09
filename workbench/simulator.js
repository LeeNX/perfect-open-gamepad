// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// Simulator patterns for the WB's test controls: stick positions and button
// combinations as functions of time, so the page can drive the gamepad through
// AXIS and PRESS/RELEASE without anyone touching it. Pure functions; the page
// samples them on a timer and sends only what changed.

const TAU = 2 * Math.PI;
const clamp = (v) => Math.max(-1, Math.min(1, v));
// Triangle wave, -1..1, period 1.
const tri = (t) => 4 * Math.abs(t - Math.floor(t + 0.5)) - 1;

// Stick patterns: t in seconds (already scaled by speed), returns [x, y] in -1..1.
// y follows the HID convention: positive is down.
export const STICK_PATTERNS = {
  circle: { label: 'Circle', at: (t) => [Math.cos(TAU * 0.5 * t), Math.sin(TAU * 0.5 * t)] },
  figure8: { label: 'Figure of eight', at: (t) => [Math.sin(TAU * 0.4 * t), Math.sin(TAU * 0.8 * t)] },
  square: {
    label: 'Square (edges)',
    at: (t) => {
      const p = ((t * 0.5) % 1) * 4; // four sides, 2 s round
      const s = Math.floor(p);
      const f = p - s;
      const v = 2 * f - 1;
      return [
        [v, -1],
        [1, v],
        [-v, 1],
        [-1, -v],
      ][s];
    },
  },
  sweepx: { label: 'Sweep X', at: (t) => [tri(t * 0.5), 0] },
  sweepy: { label: 'Sweep Y', at: (t) => [0, tri(t * 0.5)] },
  spiral: {
    label: 'Spiral in and out',
    at: (t) => {
      const r = (tri(t * 0.25) + 1) / 2;
      return [r * Math.cos(TAU * 0.7 * t), r * Math.sin(TAU * 0.7 * t)];
    },
  },
  wander: {
    label: 'Wander (smooth, irregular)',
    at: (t) => [
      clamp(0.6 * Math.sin(1.3 * t) + 0.4 * Math.sin(2.9 * t + 1)),
      clamp(0.6 * Math.sin(1.7 * t + 2) + 0.4 * Math.sin(3.7 * t)),
    ],
  },
  snap: {
    label: 'Snap to directions',
    at: (t) => {
      // Centre, then one of 8 directions, every 0.5 s: tests dead zones and edges.
      const step = Math.floor(t * 2);
      if (step % 2 === 0) return [0, 0];
      const a = (hash(step) % 8) * (TAU / 8);
      return [Math.round(Math.cos(a) * 1000) / 1000, Math.round(Math.sin(a) * 1000) / 1000];
    },
  },
  still: { label: 'Centred (no movement)', at: () => [0, 0] },
};

// Button patterns: returns a bitmask (bit 0 = button 1) for `count` buttons.
export const BUTTON_PATTERNS = {
  chase: { label: 'Chase (one at a time)', at: (t, n) => 1 << (Math.floor(t * 4) % n) },
  bounce: {
    label: 'Bounce (back and forth)',
    at: (t, n) => {
      const len = 2 * n - 2;
      const i = Math.floor(t * 4) % len;
      return 1 << (i < n ? i : len - i);
    },
  },
  count: { label: 'Binary count', at: (t, n) => Math.floor(t * 3) % (1 << n) },
  blink: { label: 'All blink', at: (t, n) => (Math.floor(t * 2) % 2 ? (1 << n) - 1 : 0) },
  pairs: {
    label: 'Pairs (two at once)',
    at: (t, n) => {
      const i = Math.floor(t * 2) % (n - 1);
      return (1 << i) | (1 << (i + 1));
    },
  },
  random: { label: 'Random', at: (t, n) => hash(Math.floor(t * 3)) % (1 << n) },
  taps: {
    label: 'Quick taps',
    // Each button in turn: 80 ms press, then a gap; tests short presses.
    at: (t, n) => {
      const step = t * 3;
      return step - Math.floor(step) < 0.24 ? 1 << (Math.floor(step) % n) : 0;
    },
  },
  none: { label: 'None', at: () => 0 },
};

// Small integer hash, so "random" patterns repeat the same way every run.
function hash(i) {
  let h = (i * 2654435761) >>> 0;
  h ^= h >>> 15;
  h = Math.imul(h, 2246822519) >>> 0;
  h ^= h >>> 13;
  return h >>> 0;
}

const STICK_CYCLE = ['circle', 'figure8', 'square', 'spiral', 'wander', 'snap', 'sweepx', 'sweepy'];
const BUTTON_CYCLE = ['chase', 'bounce', 'count', 'pairs', 'random', 'taps', 'blink'];

// Either list can be set to CYCLE: that list then steps to its next pattern
// every cycleSeconds. Stick and buttons have lists of different lengths, so
// when both cycle the combinations keep changing.
export const CYCLE = 'cycle';
export const CYCLE_LABEL = 'Change every 10 s (all in turn)';

export function patternsAt(t, { stick, buttons, cycleSeconds = 10 }) {
  const k = Math.floor(t / cycleSeconds);
  return {
    stick: stick === CYCLE ? STICK_CYCLE[k % STICK_CYCLE.length] : stick,
    buttons: buttons === CYCLE ? BUTTON_CYCLE[k % BUTTON_CYCLE.length] : buttons,
  };
}

// One sample: stick as int16 for AXIS, buttons as a bitmask.
export function sample(t, speed, opts, buttonCount) {
  const p = patternsAt(t, opts);
  const ts = t * speed;
  const [x, y] = STICK_PATTERNS[p.stick].at(ts);
  return {
    ...p,
    x: Math.round(clamp(x) * 32767),
    y: Math.round(clamp(y) * 32767),
    mask: BUTTON_PATTERNS[p.buttons].at(ts, buttonCount) & ((1 << buttonCount) - 1),
  };
}

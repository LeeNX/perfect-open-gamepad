// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// Settings files from "Download settings": reading them back, comparing them
// with the board, and the commands that restore them. No browser APIs, so it
// can be tested in Node.

export const FILE_FORMAT = 'pog-settings';
// Files saved before the rename to POG (WB 0.4.x and earlier) are read too.
const OLD_FORMATS = ['open-gamepad-settings'];

// Settings the WB can restore with SET, in the order shown, with labels and how
// to show their values. PINs are never in a file (the board only says whether
// one is set), so they are compared but not restored.
export const SETTING_ROWS = [
  { key: 'blename', label: 'BLE name' },
  {
    key: 'outmode',
    label: 'Output',
    values: { auto: 'Auto (USB if connected, else BLE)', usb: 'USB only', ble: 'Bluetooth only' },
  },
  {
    key: 'blemode',
    label: 'Bluetooth gamepad type',
    values: { generic: 'Generic HID gamepad', sinput: 'SInput' },
  },
  { key: 'ledpin', label: 'LED pin' },
  { key: 'ledbright', label: 'LED brightness' },
  { key: 'ring', label: 'LED ring fitted', values: { 0: 'no', 1: 'yes' } },
  { key: 'ringoff', label: "LED ring: LED at 12 o'clock" },
  { key: 'ringrev', label: 'LED ring: chain anticlockwise', values: { 0: 'no', 1: 'yes' } },
  {
    key: 'ringmode',
    label: 'LED ring shows',
    values: { status: 'status', signal: 'Bluetooth signal', player: 'player number', off: 'nothing' },
  },
  { key: 'nus', label: 'Bluetooth console (NUS)', values: { 0: 'off', 1: 'on' } },
  {
    key: 'nusdefault',
    label: 'Bluetooth console default access',
    values: { 0: '0: none', 1: '1: read-only', 2: '2: control' },
  },
  { key: 'dbgdefault', label: 'Start with serial test controls', values: { 0: 'no', 1: 'yes' } },
  { key: 'dzinner', label: 'Inner dead zone (‰)' },
  { key: 'dzouter', label: 'Outer dead zone (‰)' },
  { key: 'dzmode', label: 'Dead zone shape', values: { radial: 'Radial (round)', axial: 'Axial (per axis)' } },
  { key: 'curve', label: 'Curve' },
  { key: 'invx', label: 'Reverse X', values: { 0: 'no', 1: 'yes' } },
  { key: 'invy', label: 'Reverse Y', values: { 0: 'no', 1: 'yes' } },
  { key: 'swapxy', label: 'Swap X and Y', values: { 0: 'no', 1: 'yes' } },
  { key: 'pinctrl', label: 'Control PIN', pin: true },
  { key: 'pinadmin', label: 'Admin PIN', pin: true },
];

// Read a downloaded settings file. Returns { data } or { error }.
export function readSettingsFile(text) {
  let data;
  try {
    data = JSON.parse(text);
  } catch {
    return { error: 'This is not a settings file (it isn’t valid JSON).' };
  }
  if (!data || (data.format !== FILE_FORMAT && !OLD_FORMATS.includes(data.format)))
    return { error: 'This is not a POG settings file (made with "Download settings").' };
  if (data.version !== 1) return { error: `This settings file is version ${data.version}; this page reads version 1.` };
  if (!data.settings || typeof data.settings !== 'object') return { error: 'The file has no settings in it.' };
  return { data };
}

const show = (row, v) => {
  if (v === undefined || v === null) return '–';
  if (row.pin) return v === 'set' ? 'set' : 'not set';
  return (row.values && row.values[v]) || String(v);
};

// The calibration as one comparable value: "x=min/c/max y=min/c/max", or
// "none" when the stick isn't calibrated (the board then guesses at start-up).
export function calKey(cal) {
  if (!cal) return undefined;
  return cal.valid === '1' ? `x=${cal.x} y=${cal.y}` : 'none';
}

const calShow = (key) =>
  key === undefined ? '–' : key === 'none' ? 'not calibrated' : key.replace('x=', 'X ').replace(' y=', ', Y ');

// Compare a file with the board. `board` is { settings, calibration } in the
// same shape as the file (parsed SETTINGS? and CAL?). Each row: key, label,
// board and file (as shown), same, and restore: the commands to apply the
// file's value, or null if it can't be restored (with a reason in note).
export function compareSettings(file, board) {
  const rows = [];
  for (const row of SETTING_ROWS) {
    const f = file.settings[row.key];
    const b = board.settings[row.key];
    const r = { key: row.key, label: row.label, board: show(row, b), file: show(row, f), same: f === b, restore: null };
    if (row.pin) r.note = 'PINs are never saved in the file; set them under Settings.';
    else if (f === undefined) r.note = 'Not in the file (saved by an older firmware).';
    else if (b === undefined) r.note = 'This firmware doesn’t have this setting.';
    else r.restore = [`SET ${row.key} ${f}`];
    if (row.key === 'nus' && f === '0' && !r.same)
      r.note = 'Turns the Bluetooth console off after Save and a restart; use USB serial to turn it back on.';
    rows.push(r);
  }
  const fc = calKey(file.calibration);
  const bc = calKey(board.calibration);
  const cal = {
    key: 'calibration',
    label: 'Stick calibration',
    board: calShow(bc),
    file: calShow(fc),
    same: fc === bc,
    restore: null,
  };
  if (fc === undefined) cal.note = 'Not in the file.';
  else if (fc === 'none') cal.restore = ['CAL RESET'];
  else {
    cal.restore = [`CAL SET ${file.calibration.x} ${file.calibration.y}`];
    cal.note = 'Calibration belongs to one stick: restore it only to the same board and stick.';
  }
  rows.push(cal);
  return rows;
}

// Explain a reply to a restore command.
export function restoreResult(reply) {
  if (reply === 'OK') return { ok: true };
  if (reply === 'OK reboot') return { ok: true, reboot: true };
  const why = {
    'ERR key': 'this firmware doesn’t have this setting',
    'ERR value': 'the board refused the value',
    'ERR reserved': 'that pin is reserved on this board',
    'ERR range': 'the board refused the calibration',
    'ERR args': 'this firmware can’t restore calibration (it needs a newer firmware)',
    'ERR denied': 'needs admin access',
  };
  return { ok: false, why: why[reply] || reply };
}

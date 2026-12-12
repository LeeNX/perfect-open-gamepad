// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// POG Workbench (WB), for the Perfect Open Gamepad: connects over Web Serial ("COM") or Web Bluetooth
// (NUS) and drives the firmware's console. See docs/command-set.md.

import {
  ConsoleClient,
  openSerial,
  openBluetooth,
  parseSettings,
  parseKeyValues,
  parseSlots,
} from './console-client.js';
import { parseCal, shape } from './stick-cal.js';
import { STICK_PATTERNS, BUTTON_PATTERNS, CYCLE, CYCLE_LABEL, sample } from './simulator.js';
import { readSettingsFile, compareSettings, restoreResult } from './settings-file.js';
import { Updater, checkImage, sha256Hex, TRIAL_MS } from './ota-client.js';
import { WB_VERSION } from './version.js';
import { openDemo } from './demo-board.js';
import { indexFor, positionOf, parseRing, hourLabel, parseRssi, signalLeds, signalBand } from './ring.js';
import { parseHosts, hostState, validLabel } from './hosts.js';

const $ = (id) => document.getElementById(id);
const BUTTON_COUNT = 6;
const POLL_COMMANDS = new Set([
  'STATE?',
  'LINK?',
  'STATS?',
  'LEVEL?',
  'RAW?',
  'CAL?',
  'RING?',
  'RSSI?',
  'PLED?',
  'HOSTS?',
]);

let client = null;
let transport = null;
let level = 0;
let pollTimer = null;
let pollBusy = false;
let pollTick = 0;
let loadedSettings = {};
let pressed = 0; // bitmask of buttons pressed from this page
let cal = null; // parsed CAL? reply
let pollEvery = 1; // poll RAW? every N ticks (more often over serial)
let fw = null; // parsed FW? and SLOTS? replies
let fwTimer = null; // refreshes the firmware card when a trial ends
let linkKind = null; // 'serial' or 'ble'
let ring = null; // parsed RING? reply, or null if the firmware has no ring commands
let ringChase = null; // { stop: bool } while a chase runs
let rssiSupported = false; // the firmware answers RSSI?
const rssiSamples = []; // { t: ms since epoch, weakest: dBm|null, links }
const RSSI_WINDOW_MS = 5 * 60 * 1000; // the chart shows the last 5 minutes
const auto = { timer: null, start: 0, busy: false, mask: 0, x: null, y: null, shown: '', ticks: 0, trail: [] }; // simulator
const SIM_COMMANDS = new Set(['AXIS', 'PRESS', 'RELEASE']);
let quietReply = false; // the next reply belongs to a hidden command
let lastBle = null; // the Bluetooth device last connected, for reconnecting after a restart
let sessionPin = null; // the last PIN that unlocked, in memory only, to unlock again after a restart
let keepConnected = false; // reconnect by itself when Bluetooth drops (during an update)
let expectRestart = false; // OTA END sent: the board restarts, and a dropped link is expected
let reconnectNote = ''; // what reconnecting is up to, for the Firmware card
let updating = null; // the Updater while an update runs
let fwImage = null; // { bytes, marker, sha, name } chosen for installing

// --- Log -------------------------------------------------------------------

// Everything shown in the console this session, with times, for "Download log".
const sessionLog = [];
const SESSION_LOG_MAX = 20000;

function log(text, cls = '') {
  sessionLog.push(`${new Date().toISOString()} ${text}`);
  if (sessionLog.length > SESSION_LOG_MAX) sessionLog.splice(0, sessionLog.length - SESSION_LOG_MAX);
  const el = $('log');
  const atBottom = el.scrollTop + el.clientHeight >= el.scrollHeight - 4;
  const line = document.createElement('div');
  if (cls) line.className = cls;
  line.textContent = text;
  el.appendChild(line);
  while (el.childNodes.length > 500) el.removeChild(el.firstChild);
  if (atBottom) el.scrollTop = el.scrollHeight;
}

function onTraffic(dir, line) {
  const word = line.split(/\s+/)[0].toUpperCase();
  // While the simulator runs, hide its stream of commands and their replies.
  if (!$('show-polls').checked) {
    if (dir === 'tx')
      quietReply =
        (auto.timer !== null && SIM_COMMANDS.has(word)) || (updating !== null && /^OTA (DATA|SUM) /.test(line));
    else if (quietReply) {
      quietReply = false;
      return;
    }
    if (quietReply) return;
  }
  if (!$('show-polls').checked && (POLL_COMMANDS.has(word) || lastPollReply(word, dir))) return;
  log((dir === 'tx' ? '> ' : '') + line, dir === 'tx' ? 'tx' : line.startsWith('ERR') ? 'err' : '');
}

// Poll replies start with the polled command's name, without its "?" (STATE,
// RSSI, …), so every command in POLL_COMMANDS is covered.
function lastPollReply(word, dir) {
  return dir === 'rx' && POLL_COMMANDS.has(`${word}?`);
}

// --- Connection ------------------------------------------------------------

function setStatus(text, ok = false) {
  $('status').textContent = text;
  $('status').classList.toggle('ok', ok);
}

function setConnectedUi(connected) {
  $('btn-serial').hidden = connected;
  $('btn-ble').hidden = connected;
  $('btn-demo').hidden = connected;
  document.body.classList.toggle('demo', connected && linkKind === 'demo');
  $('btn-disconnect').hidden = !connected;
  if (!connected) {
    stopAuto(false, 'Stopped: disconnected.');
    level = 0;
    applyLevel();
    for (const id of [
      'f-name',
      'f-id',
      'f-link',
      'f-up',
      'f-temp',
      'f-heap',
      'f-reports',
      'f-level',
      'f-src',
      'f-x',
      'f-y',
      'f-fwver',
      'f-fwstate',
    ])
      $(id).textContent = '–';
    clearTimeout(fwTimer);
    fw = null;
    $('slots-body').replaceChildren();
    $('fw-rollback').hidden = true;
    $('fw-msg').textContent = '';
    $('settings-unsaved').hidden = true;
  }
}

// Returns true once connected. `device`: reconnect to this Bluetooth device
// without the chooser (after a restart), and unlock again with sessionPin.
// `quiet`: a failure is one of several reconnect attempts, so it is reported as
// information rather than an error.
async function connect(kind, { device = null, quiet = false } = {}) {
  try {
    setStatus(
      device
        ? reconnectNote || 'Reconnecting…'
        : kind === 'serial'
          ? "Choose the board's COM port…"
          : kind === 'demo'
            ? 'Starting the simulated board…'
            : 'Choose "POG PoC"…',
    );
    const handlers = {
      onText: (text) => client && client.feed(text),
      onClose: () => disconnected('Connection closed.'),
    };
    transport =
      kind === 'serial'
        ? await openSerial(handlers)
        : kind === 'demo'
          ? openDemo(handlers)
          : await openBluetooth({ ...handlers, device });
    if (transport.device) lastBle = transport.device;
    client = new ConsoleClient(transport, {
      onLog: (l) => log(l, l.startsWith('#') ? 'info' : ''),
      onTraffic,
      // Bluetooth replies can take a few seconds just after connecting, while
      // the computer sets up encryption and the connection.
      timeoutMs: kind === 'ble' ? 6000 : 2500,
    });
    setConnectedUi(true);
    setStatus('Connected, waiting for the board…');

    // Opening the serial port usually resets the board: wait, then retry PING.
    if (kind === 'serial') await sleep(1200);
    let alive = false;
    for (let i = 0; i < 6 && !alive; i++) {
      try {
        alive = (await client.command('PING', 1000)) === 'PONG';
      } catch {
        await sleep(500);
      }
    }
    if (!alive) throw new Error('The board did not answer PING.');

    if (device && sessionPin) {
      const reply = await send(`AUTH ${sessionPin}`).catch((e) => `ERR ${e.message}`);
      if (!reply.startsWith('OK')) {
        sessionPin = null;
        const why =
          reply === 'ERR auth'
            ? 'the PIN no longer matches (a PIN that was set but not saved is lost when the board restarts)'
            : reply === 'ERR insecure'
              ? 'the Bluetooth link is not encrypted yet'
              : reply;
        log(`# WB: reconnected, but could not unlock again: ${why}. Enter a PIN under Access.`, 'err');
        $('auth-msg').textContent = `Not unlocked after the restart: ${why}.`;
      }
    }
    linkKind = kind;
    await refreshAll();
    setStatus(
      kind === 'demo'
        ? 'Demo: connected to a simulated board in this page, not real hardware. Disconnect to use a real board.'
        : `Connected over ${kind === 'serial' ? 'USB serial (COM)' : 'Bluetooth (NUS)'}.`,
      true,
    );
    setConnectedUi(true);
    pollEvery = kind === 'ble' ? 2 : 1;
    if (!updating) startPolling(kind === 'ble' ? 600 : 300);
    return true;
  } catch (err) {
    if (err && err.name === 'NotFoundError') {
      setStatus('No device chosen.');
      return false;
    }
    const msg = String(err && err.message ? err.message : err);
    await disconnect();
    if (quiet) {
      log(`# WB: not back yet (${msg}); trying again.`, 'info');
      return false;
    }
    log(msg, 'err');
    setStatus('Could not connect: ' + msg);
    return false;
  }
}

// After a restart over Bluetooth: try to reconnect for about half a minute.
async function reconnectBle() {
  const tries = 12;
  for (let i = 1; i <= tries && keepConnected && !client; i++) {
    reconnectNote = `${expectRestart ? 'The board is restarting; reconnecting' : 'Reconnecting'} (attempt ${i} of ${tries})…`;
    setStatus(reconnectNote);
    await sleep(2500);
    if (!client && (await connect('ble', { device: lastBle, quiet: true }))) {
      reconnectNote = '';
      log('# WB: reconnected.', 'info');
      return;
    }
  }
  reconnectNote = '';
  if (!client) setStatus('Could not reconnect by itself; connect again with the button above.');
}

async function disconnect() {
  stopPolling();
  const t = transport;
  const c = client;
  client = null;
  transport = null;
  if (c) await c.close().catch(() => {});
  else if (t) await t.close().catch(() => {});
  if (ringChase) ringChase.stop = true;
  ring = null;
  rssiSupported = false;
  renderRing();
  setConnectedUi(false);
}

function disconnected(reason) {
  if (!client) return;
  if (expectRestart)
    reason =
      '# WB: the connection dropped because the board is restarting into the new firmware, as expected; reconnecting by itself.';
  log(reason, 'info');
  disconnect().then(() => {
    setStatus(reason);
    if (keepConnected && lastBle) reconnectBle();
  });
}

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// A question ("…?") that gets no reply in time is asked once more before
// giving up: over Bluetooth a reply is now and then held up for a few seconds,
// and one slow reply shouldn't drop the connection.
async function send(cmd, timeoutMs) {
  if (!client) throw new Error('Not connected');
  try {
    return await client.command(cmd, timeoutMs);
  } catch (err) {
    const question = cmd.trim().split(/\s+/)[0].endsWith('?');
    if (!question || !client || !/^timeout/.test(err.message)) throw err;
    log(`# WB: no reply to ${cmd} in time; asking again.`, 'info');
    return client.command(cmd, timeoutMs);
  }
}

// --- Data ------------------------------------------------------------------

async function refreshAll() {
  await refreshLevel();
  if (level >= 1) {
    const id = await send('ID?');
    $('f-id').textContent = id.replace(/^ID\s+/, '');
    const name = await send('NAME?');
    $('f-name').textContent = name.replace(/^NAME\s+/, '');
    await refreshSettings();
    await refreshStats();
    await refreshCal();
    await refreshRing();
    await refreshRssi();
    await refreshHosts();
    await refreshFirmware();
  }
}

async function refreshLevel() {
  const reply = await send('LEVEL?');
  const m = /^LEVEL (\d)/.exec(reply);
  level = m ? Number(m[1]) : 0;
  applyLevel();
}

function applyLevel() {
  const names = ['0: none', '1: read-only', '2: control', '3: admin'];
  $('f-level').textContent = client ? names[level] || String(level) : '–';
  for (const el of document.querySelectorAll('[data-level]')) {
    const need = Number(el.dataset.level);
    const ok = client && level >= need;
    el.classList.toggle('locked', !ok && el.classList.contains('card'));
    for (const ctl of el.querySelectorAll('button, input, select')) {
      // Settings inputs are readable at level 1 but editable only at 3.
      const needed = ctl.closest('[data-level="3"]') || (el.id === 'card-settings' && !ctl.closest('.row')) ? 3 : need;
      // data-blocked: not allowed right now whatever the level (e.g. the running slot).
      ctl.disabled = !(client && level >= needed) || ctl.dataset.blocked === '1';
    }
  }
}

async function refreshSettings() {
  const reply = await send('SETTINGS?');
  if (!reply.startsWith('SETTINGS')) return;
  loadedSettings = parseSettings(reply);
  const f = $('settings-form');
  for (const [key, value] of Object.entries(loadedSettings)) {
    const input = f.elements[key];
    if (!input) continue;
    if (input.type === 'checkbox') input.checked = value === '1';
    else if (input.type === 'password') {
      input.value = '';
      input.placeholder = value === 'set' ? 'set (unchanged)' : 'not set';
    } else input.value = value;
  }
  // Settings this board's firmware doesn't have (older versions) are greyed out
  // and never sent.
  for (const el of f.elements) {
    if (!el.name || el.type === 'password') continue;
    if (el.name in loadedSettings) {
      if (el.dataset.unsupported) delete el.dataset.blocked;
      delete el.dataset.unsupported;
    } else {
      el.dataset.unsupported = '1';
      el.dataset.blocked = '1';
    }
  }
  $('settings-unsaved').hidden = loadedSettings.dirty !== '1';
  $('settings-msg').textContent = '';
  applyLevel();
}

async function refreshStats() {
  const link = parseKeyValues(await send('LINK?'));
  $('f-link').textContent =
    link.active === 'none'
      ? 'none'
      : `${link.active} (USB ${link.usb === '1' ? 'connected' : 'not connected'}, BLE ${link.ble === '1' ? 'connected' : 'not connected'})`;
  const s = parseKeyValues(await send('STATS?'));
  $('f-up').textContent = s.up ? formatUptime(Number(s.up)) : '–';
  $('f-temp').textContent = s.temp ? `${s.temp} °C` : '–';
  $('f-heap').textContent = s.heap
    ? `${Math.round(Number(s.heap) / 1024)} KB (lowest ${Math.round(Number(s.heap_min) / 1024)} KB)`
    : '–';
  $('f-reports').textContent = s.reports || '–';
}

function formatUptime(ms) {
  const s = Math.floor(ms / 1000);
  const h = Math.floor(s / 3600);
  const m = Math.floor((s % 3600) / 60);
  return h ? `${h} h ${m} min` : m ? `${m} min ${s % 60} s` : `${s} s`;
}

const stickTrail = []; // recent Live state positions, newest first

function showState(st) {
  const buttons = parseInt(st.buttons, 16) || 0;
  for (let i = 0; i < BUTTON_COUNT; i++) $(`ind-${i + 1}`).classList.toggle('on', Boolean(buttons & (1 << i)));
  const x = Number(st.x) || 0;
  const y = Number(st.y) || 0;
  const pos = [`${50 + (x / 32767) * 42}%`, `${50 + (y / 32767) * 42}%`];
  // Trail: each ghost takes the position the one before it had.
  stickTrail.unshift(pos);
  stickTrail.length = Math.min(stickTrail.length, 4);
  ['stick-dot', 'stick-ghost-1', 'stick-ghost-2', 'stick-ghost-3'].forEach((id, i) => {
    const [left, top] = stickTrail[Math.min(i, stickTrail.length - 1)];
    $(id).style.left = left;
    $(id).style.top = top;
  });
  $('f-src').textContent = st.src === 'serial' ? 'test controls' : 'wired inputs';
  $('f-x').textContent = x;
  $('f-y').textContent = y;
  // What the host receives, in the calibration panel too (with the test
  // controls on, it is their value rather than the stick's).
  $('f-calout').textContent = `${x} / ${y}${st.src === 'serial' ? ' (test controls)' : ''}`;
  $('auto-actual').setAttribute('cx', (x / 32767).toFixed(3));
  $('auto-actual').setAttribute('cy', (y / 32767).toFixed(3));
}

// --- Firmware slots ----------------------------------------------------------

const SLOT_STATES = {
  pending: 'on trial',
  valid: 'kept (passed its trial)',
  undefined: 'flashed directly (no trial)',
  new: 'installed, not started yet',
  invalid: 'failed its trial',
  aborted: 'failed its trial',
  none: 'unknown',
};

async function refreshFirmware() {
  const info = parseKeyValues(await send('FW?'));
  const slotsReply = await send('SLOTS?');
  if (!info.version || !slotsReply.startsWith('SLOTS')) return;
  fw = { info, ...parseSlots(slotsReply) };
  renderFirmware();
  updateInstallButton();
  // During a trial, look again once it should be over.
  clearTimeout(fwTimer);
  const left = Number(info.trial_ms || 0);
  if (left > 0) fwTimer = setTimeout(() => client && refreshFirmware().catch(() => {}), left + 1500);
}

function renderFirmware() {
  const { info, running, boot, slots } = fw;
  const left = Number(info.trial_ms || 0);
  $('f-fwver').textContent = `${info.version} (${info.profile}, ${info.chip})`;
  $('f-fwstate').textContent =
    info.state === 'pending'
      ? `On trial in slot ${running}: kept after ${Math.ceil(left / 1000)} more seconds if it keeps running`
      : `Running from slot ${running}, ${SLOT_STATES[info.state] || info.state}`;
  const rb = $('fw-rollback');
  rb.hidden = info.rollback !== '1';
  rb.textContent =
    'The last update or slot switch failed its trial, so the board went back to this firmware by itself.';

  const onTrial = info.state === 'pending';
  const body = $('slots-body');
  body.replaceChildren();
  for (const s of slots) {
    const tr = document.createElement('tr');
    const version = info[String(s.index)];
    const cells = [document.createElement('td'), document.createElement('td'), document.createElement('td')];
    cells[0].textContent = String(s.index);
    if (s.index === running) cells[0].append(tag('running', 'running'));
    if (s.index === boot && boot !== running) cells[0].append(tag('starts next'));

    if (s.empty) cells[1].textContent = 'empty';
    else {
      cells[1].textContent = version && version !== 'unknown' ? version : 'not recorded';
      const code = document.createElement('code');
      code.textContent = s.sha.slice(0, 12);
      code.title = `SHA-256 ${s.sha}`;
      cells[1].append(document.createElement('br'), code);
    }

    let state = s.empty ? '–' : SLOT_STATES[s.state] || s.state;
    if (!s.empty && s.index !== running && (s.state === 'valid' || s.state === 'undefined'))
      state += onTrial ? '; fallback if the trial fails' : '; previous version';
    cells[2].textContent = state;

    const action = document.createElement('td');
    action.dataset.level = '3';
    const b = document.createElement('button');
    b.type = 'button';
    b.textContent = 'Start this slot';
    const why =
      s.index === running
        ? 'Already running'
        : s.empty
          ? 'Nothing installed in this slot'
          : onTrial
            ? 'Wait until the current firmware has finished its trial'
            : s.state === 'invalid' || s.state === 'aborted'
              ? 'This firmware failed its trial'
              : '';
    b.dataset.blocked = why ? '1' : '0';
    b.title = why || `Restart into slot ${s.index}`;
    b.addEventListener('click', () => bootSlot(s.index, cells[1].firstChild.textContent));
    action.append(b);

    tr.append(...cells, action);
    body.append(tr);
  }
  applyLevel();
}

function tag(text, cls = '') {
  const span = document.createElement('span');
  span.className = `slot-tag ${cls}`.trim();
  span.textContent = text;
  return span;
}

const BOOT_ERRORS = {
  'ERR no_such_slot': 'There is no such slot.',
  'ERR slot_empty': 'Nothing is installed in that slot.',
  'ERR image_invalid': 'The firmware in that slot is damaged or not a valid program.',
  'ERR busy': 'An update is being received; wait for it to finish or abort it.',
  'ERR denied': 'Needs admin access.',
};

async function bootSlot(index, version) {
  if (
    !confirm(
      `Restart into slot ${index} (${version})?\n\nIt runs on trial for 15 seconds. If it crashes or hangs, the board ` +
        'goes back to the current firmware by itself. Settings and pairings are kept.',
    )
  )
    return;
  const reply = await send(`BOOT ${index}`).catch((e) => `ERR ${e.message}`);
  $('fw-msg').textContent =
    reply === 'OK'
      ? 'Restarting into the other slot. Reconnect once the board is back (a few seconds).'
      : BOOT_ERRORS[reply] || reply;
}

// --- Polling ---------------------------------------------------------------

function startPolling(intervalMs) {
  stopPolling();
  pollTimer = setInterval(async () => {
    if (!client || pollBusy || level < 1) return;
    pollBusy = true;
    try {
      showState(parseKeyValues(await send('STATE?')));
      ++pollTick;
      if (pollTick % pollEvery === 0) showRaw(parseKeyValues(await send('RAW?')));
      if (cal && cal.capturing) await refreshCal();
      if (rssiSupported && pollTick % (linkKind === 'ble' ? 2 : 3) === 0) await refreshRssi();
      if (pollTick % 8 === 0) {
        await refreshStats();
        if (ring && !ringChase) await refreshRing(); // a test LED goes out by itself after 15 s
        if (hosts && pollTick % 16 === 0) await refreshHosts();
        await refreshLevel(); // levels can drop (idle timeout, new client)
      }
    } catch {
      /* timeouts are logged by the next command */
    }
    pollBusy = false;
  }, intervalMs);
}

function stopPolling() {
  if (pollTimer) clearInterval(pollTimer);
  pollTimer = null;
  pollBusy = false;
}

// --- Test controls -----------------------------------------------------------

function buildButtons() {
  for (let i = 1; i <= BUTTON_COUNT; i++) {
    const ind = document.createElement('span');
    ind.id = `ind-${i}`;
    ind.textContent = i;
    $('buttons').appendChild(ind);

    const b = document.createElement('button');
    b.type = 'button';
    b.textContent = `Button ${i}`;
    b.setAttribute('aria-pressed', 'false');
    b.addEventListener('click', async () => {
      const on = !(pressed & (1 << (i - 1)));
      const reply = await send(`${on ? 'PRESS' : 'RELEASE'} ${i}`).catch((e) => `ERR ${e.message}`);
      if (reply === 'OK') {
        pressed = on ? pressed | (1 << (i - 1)) : pressed & ~(1 << (i - 1));
        b.setAttribute('aria-pressed', String(on));
      }
    });
    $('press-buttons').appendChild(b);
  }
}

// Send only the latest slider value, at most one AXIS command in flight.
function axisSender(axis) {
  let latest = null;
  let busy = false;
  return async function update(value) {
    latest = value;
    if (busy) return;
    busy = true;
    while (latest !== null) {
      const v = latest;
      latest = null;
      await send(`AXIS ${axis} ${v}`).catch(() => {});
    }
    busy = false;
  };
}

function resetControls() {
  pressed = 0;
  for (const b of $('press-buttons').querySelectorAll('button')) b.setAttribute('aria-pressed', 'false');
  $('ctl-x').value = 0;
  $('ctl-y').value = 0;
}

// --- Firmware install -----------------------------------------------------------

function fwInstallMessage(text, cls = '') {
  $('fw-progress-text').textContent = text;
  $('fw-progress-text').className = `small ${cls}`.trim();
}

// Time spent on an install, shown under the progress bar and updated every
// second: elapsed in all phases, and while sending an estimate of the time left
// (from the average rate so far, once there is enough to go on).
let installTime = null;
const ETA_MIN_BYTES = 4096;
const ETA_MIN_MS = 2000;

function mmss(ms) {
  const s = Math.max(0, Math.round(ms / 1000));
  return `${Math.floor(s / 60)}:${String(s % 60).padStart(2, '0')}`;
}

function startInstallTime() {
  installTime = { started: Date.now(), sendStart: 0, sendEnd: 0, done: 0, total: 0, rate: 0, at: 0 };
  $('fw-progress-time').hidden = false;
  installTime.timer = setInterval(showInstallTime, 1000);
  showInstallTime();
}

function showInstallTime() {
  if (!installTime) return;
  const t = installTime;
  const now = Date.now();
  let text = `${mmss(now - t.started)} so far`;
  if (t.sendStart && !t.sendEnd) {
    if (t.done < ETA_MIN_BYTES || now - t.sendStart < ETA_MIN_MS || t.rate <= 0)
      text += ' · working out the time left…';
    else text += ` · about ${mmss(((t.total - t.done) / t.rate) * 1000 - (now - t.at))} left`;
  }
  $('fw-progress-time').textContent = text;
}

function stopInstallTime() {
  if (!installTime) return null;
  clearInterval(installTime.timer);
  const t = installTime;
  installTime = null;
  const sent = t.sendStart && t.sendEnd ? `, sending ${mmss(t.sendEnd - t.sendStart)}` : '';
  $('fw-progress-time').textContent = `Took ${mmss(Date.now() - t.started)} in all${sent}.`;
  return t;
}

function updateInstallButton() {
  const why = !fwImage
    ? 'Choose a firmware file first'
    : fwImage.error
      ? fwImage.error
      : updating
        ? 'An update is running'
        : fw && fw.info.state === 'pending'
          ? 'Wait until the running firmware has finished its trial'
          : '';
  $('btn-fw-install').dataset.blocked = why ? '1' : '0';
  $('btn-fw-install').title = why || 'Send this firmware to the spare slot and switch to it';
  applyLevel();
}

async function chooseFirmware(file) {
  const bytes = new Uint8Array(await file.arrayBuffer());
  const { marker, error } = checkImage(bytes, fw ? fw.info : null);
  fwImage = { bytes, marker, error, name: file.name, sha: await sha256Hex(bytes) };
  $('fw-file-info').hidden = false;
  $('f-fwfile').textContent = file.name;
  $('f-fwfilever').textContent = marker ? `${marker.version} (${marker.profile}, ${marker.chip})` : '–';
  $('f-fwfilesize').textContent = `${(bytes.length / 1024).toFixed(0)} KB (${bytes.length} bytes)`;
  $('f-fwfilesha').textContent = fwImage.sha.slice(0, 16) + '…';
  $('f-fwfilesha').title = fwImage.sha;
  let note = error || '';
  if (!error && fw) {
    const other = fw.slots.find((s) => s.index !== fw.running);
    if (marker.version === fw.info.version)
      note = 'This is the version already running; installing it again is allowed.';
    else if (other && fw.info[String(other.index)] === marker.version)
      note = `Slot ${other.index} already has this version: "Start this slot" switches to it without sending anything.`;
    else note = 'Ready to install.';
  }
  fwInstallMessage(note, error ? 'err-text' : '');
  updateInstallButton();
}

async function installFirmware() {
  if (!fwImage || fwImage.error || updating || !client) return;
  const oldSlot = fw ? fw.info.slot : null;
  const viaBle = linkKind === 'ble';
  if (
    !confirm(
      `Install ${fwImage.marker.version} into the spare slot?\n\n` +
        'The board keeps running while it receives the file, then restarts into the new firmware, which runs on ' +
        'trial for 15 seconds. If it crashes or hangs, the board goes back to the current firmware by itself. ' +
        'Settings and pairings are kept.' +
        (viaBle
          ? '\n\nOver Bluetooth this takes a minute or two; keep this tab open and the computer awake. ' +
            'When the board restarts the Bluetooth connection drops for a few seconds; the WB reconnects by itself ' +
            '(this can take up to half a minute) and then follows the trial.'
          : '\n\nWhen the board restarts, the console goes quiet for a few seconds; the WB waits for it.'),
    )
  )
    return;

  if (
    loadedSettings &&
    loadedSettings.dirty === '1' &&
    !confirm(
      'The board has settings changes that are applied but not saved (PINs included). The restart at the end of ' +
        'the update discards them.\n\nInstall anyway? (Cancel, then press Save in the Settings card, to keep them.)',
    )
  )
    return;

  await stopAuto();
  stopPolling();
  const started = Date.now();
  updating = new Updater({
    command: (cmd, t) => send(cmd, t),
    dataPath: viaBle && transport && transport.dataPath ? transport.dataPath : null,
    onLog: (line) => log(`# WB: ${line}`, 'info'),
    onProgress: ({ phase, done, total, rate }) => {
      const bar = $('fw-progress');
      bar.hidden = false;
      bar.value = total ? done / total : 0;
      const t = installTime;
      if (phase === 'begin') fwInstallMessage('Starting…');
      else if (phase === 'send') {
        if (t) {
          if (!t.sendStart) t.sendStart = Date.now();
          Object.assign(t, { done, total, rate, at: Date.now() });
        }
        fwInstallMessage(
          `Sending: ${Math.floor((done / total) * 100)} % (${Math.floor(done / 1024)} KB of ${Math.ceil(total / 1024)} KB), ${(rate / 1024).toFixed(1)} KB/s.`,
        );
      } else if (phase === 'verify') {
        if (t && !t.sendEnd) t.sendEnd = Date.now();
        fwInstallMessage('Checking the board’s copy against the file…');
      } else if (phase === 'end') {
        expectRestart = true;
        fwInstallMessage('Installing…');
      }
      showInstallTime();
    },
  });
  startInstallTime();
  $('btn-fw-cancel').hidden = false;
  updateInstallButton();
  if (viaBle && !(transport && transport.dataPath))
    log('# WB: this firmware has no Bluetooth update service; sending through the console (slow).', 'info');

  // The board restarts straight after OTA END; over Bluetooth that drops the
  // link, so reconnecting has to be armed before then.
  keepConnected = viaBle;
  let result;
  try {
    result = await updating.install(fwImage.bytes);
  } catch (err) {
    result = { ok: false, message: err.message };
  }
  $('btn-fw-cancel').hidden = true;
  if (!result.ok) {
    keepConnected = false;
    expectRestart = false;
    fwInstallMessage(result.message, 'err-text');
    finishInstall();
    return;
  }

  const secs = ((Date.now() - started) / 1000).toFixed(0);
  log(`# WB: firmware sent and checked in ${secs} s; the board is restarting into slot ${result.slot}.`, 'info');
  fwInstallMessage(
    `Sent and checked in ${secs} s. The board is restarting into slot ${result.slot}: ` +
      (viaBle
        ? 'the Bluetooth connection drops for a few seconds and the WB reconnects by itself.'
        : 'the console goes quiet for a few seconds.'),
    'warning',
  );
  const outcome = await watchTrial(oldSlot, fwImage.marker.version);
  keepConnected = false;
  expectRestart = false;
  fwInstallMessage(outcome.text, outcome.ok ? 'ok-text' : 'err-text');
  log(`# WB: ${outcome.text}`, 'info');
  finishInstall();
}

function finishInstall() {
  const t = stopInstallTime();
  if (t) log(`# WB: ${$('fw-progress-time').textContent}`, 'info');
  updating = null;
  $('btn-fw-cancel').hidden = true;
  if (client) startPolling(linkKind === 'ble' ? 600 : 300);
  updateInstallButton();
  if (client) refreshFirmware().catch(() => {});
}

// After OTA END: wait for the board to come back, then follow the trial.
async function watchTrial(oldSlot, version) {
  await sleep(2000);
  const deadline = Date.now() + TRIAL_MS + 60000;
  while (Date.now() < deadline) {
    await sleep(1500);
    if (!client) {
      // Bluetooth reconnecting
      if (reconnectNote) fwInstallMessage(reconnectNote, 'warning');
      continue;
    }
    let info;
    try {
      info = parseKeyValues(await send('FW?', 2000));
    } catch {
      fwInstallMessage('Waiting for the board to finish restarting…', 'warning');
      continue;
    }
    if (!info.version) continue;
    if (info.slot === oldSlot || info.rollback === '1')
      return {
        ok: false,
        text: `Rolled back: the new firmware didn’t pass its trial, so the board went back to ${info.version} by itself.`,
      };
    if (info.state === 'valid')
      return { ok: true, text: `Kept: ${info.version} passed its trial and runs from slot ${info.slot}.` };
    if (info.state === 'pending')
      fwInstallMessage(
        `Running ${info.version} on trial: kept after ${Math.ceil(Number(info.trial_ms || 0) / 1000)} more seconds if it keeps running.`,
      );
  }
  return { ok: false, text: `No result in time; check the Firmware card (expected ${version}).` };
}

// --- Simulator -----------------------------------------------------------------

function autoOptions() {
  return { stick: $('auto-stick').value, buttons: $('auto-buttons').value };
}

async function startAuto() {
  if (!client || auto.timer) return;
  const reply = await send('RESET').catch((e) => `ERR ${e.message}`);
  if (reply !== 'OK') {
    $('auto-msg').textContent = reply === 'ERR denied' ? 'Needs control access.' : reply;
    return;
  }
  resetControls();
  Object.assign(auto, {
    start: performance.now(),
    busy: false,
    mask: 0,
    x: null,
    y: null,
    shown: '',
    ticks: 0,
    trail: [],
  });
  // Bluetooth round trips are slower: sample less often there.
  auto.timer = setInterval(autoTick, linkKind === 'ble' ? 100 : 40);
  $('btn-auto').textContent = 'Stop simulator';
}

async function autoTick() {
  if (!client || auto.busy) return;
  auto.busy = true;
  try {
    const s = sample(
      (performance.now() - auto.start) / 1000,
      Number($('auto-speed').value),
      autoOptions(),
      BUTTON_COUNT,
    );
    const label = `Running: ${STICK_PATTERNS[s.stick].label.toLowerCase()}, buttons ${BUTTON_PATTERNS[s.buttons].label.toLowerCase()}.`;
    if (label !== auto.shown) $('auto-msg').textContent = auto.shown = label;
    $('ctl-x').value = s.x;
    $('ctl-y').value = s.y;
    showAutoTarget(s);
    const cmds = [];
    if (s.x !== auto.x) cmds.push([`AXIS x ${s.x}`, () => (auto.x = s.x)]);
    if (s.y !== auto.y) cmds.push([`AXIS y ${s.y}`, () => (auto.y = s.y)]);
    for (let i = 0; i < BUTTON_COUNT; i++) {
      const bit = 1 << i;
      if ((s.mask ^ auto.mask) & bit) {
        const on = Boolean(s.mask & bit);
        cmds.push([
          `${on ? 'PRESS' : 'RELEASE'} ${i + 1}`,
          () => (auto.mask = on ? auto.mask | bit : auto.mask & ~bit),
        ]);
      }
    }
    for (const [cmd, done] of cmds) {
      if (!auto.timer) break;
      const reply = await send(cmd);
      if (reply === 'OK') done();
      else if (reply === 'ERR denied') return stopAuto(false, 'Stopped: needs control access.');
    }
    // Read back what the board is sending far more often than the normal
    // poll, so short presses show in Live state too.
    if (auto.timer && ++auto.ticks % (linkKind === 'ble' ? 2 : 1) === 0)
      showState(parseKeyValues(await send('STATE?')));
  } catch {
    /* a timeout: try again on the next tick */
  } finally {
    auto.busy = false;
  }
}

function showAutoTarget(s) {
  const x = s.x / 32767;
  const y = s.y / 32767;
  $('auto-target').setAttribute('cx', x.toFixed(3));
  $('auto-target').setAttribute('cy', y.toFixed(3));
  auto.trail.push(`${x.toFixed(3)},${y.toFixed(3)}`);
  if (auto.trail.length > 40) auto.trail.shift();
  $('auto-trail').setAttribute('points', auto.trail.join(' '));
  for (let i = 0; i < BUTTON_COUNT; i++) {
    const on = Boolean(s.mask & (1 << i));
    $(`auto-ind-${i + 1}`).classList.toggle('on', on);
    // The test-control toggles follow the simulator too.
    $('press-buttons').children[i].setAttribute('aria-pressed', String(on));
  }
}

async function stopAuto(release = true, message = 'Stopped.') {
  if (!auto.timer) return;
  clearInterval(auto.timer);
  auto.timer = null;
  $('btn-auto').textContent = 'Start simulator';
  $('auto-msg').textContent = message;
  if (release && client) await send('RESET').catch(() => {});
  resetControls();
  auto.trail = [];
  $('auto-trail').setAttribute('points', '');
  showAutoTarget({ x: 0, y: 0, mask: 0 });
  auto.trail = [];
}

// --- Downloads -----------------------------------------------------------------

function download(name, text, type) {
  const url = URL.createObjectURL(new Blob([text], { type }));
  const a = document.createElement('a');
  a.href = url;
  a.download = name;
  a.click();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
}

// 2026-12-08T09-15-02, safe in file names on every OS.
const fileStamp = () => new Date().toISOString().slice(0, 19).replace(/:/g, '-');

// Settings, calibration and firmware details, read fresh from the board. PINs
// are never sent by the board (SETTINGS? only says whether each one is set).
async function exportSettings() {
  const raw = {};
  for (const cmd of ['ID?', 'NAME?', 'SETTINGS?', 'CAL?', 'FW?', 'SLOTS?', 'CONFIG?', 'LINK?'])
    raw[cmd] = await send(cmd).catch((e) => `ERR ${e.message}`);
  const data = {
    format: 'pog-settings',
    version: 1,
    exported: new Date().toISOString(),
    workbench: WB_VERSION,
    link: linkKind,
    device: {
      id: raw['ID?'].replace(/^ID\s+/, ''),
      name: raw['NAME?'].replace(/^NAME\s+/, ''),
      firmware: parseKeyValues(raw['FW?']),
    },
    settings: raw['SETTINGS?'].startsWith('SETTINGS') ? parseSettings(raw['SETTINGS?']) : null,
    calibration: raw['CAL?'].startsWith('CAL ') ? parseKeyValues(raw['CAL?']) : null,
    slots: raw['SLOTS?'].startsWith('SLOTS') ? parseSlots(raw['SLOTS?']) : null,
    replies: raw, // the board's own words, for bug reports
  };
  download(`pog-settings-${fileStamp()}.json`, JSON.stringify(data, null, 2) + '\n', 'application/json');
  $('settings-msg').textContent = 'Settings downloaded. PINs are not included.';
}

function downloadLog() {
  const header = [
    `# POG Workbench ${WB_VERSION} console log`,
    `# Saved ${new Date().toISOString()}`,
    `# Board: ${$('f-id').textContent} (${$('f-name').textContent}), link: ${linkKind || 'not connected'}`,
    `# Polling commands ${$('show-polls').checked ? 'shown' : 'hidden'}; lines are "time text", "> " marks commands sent`,
    '',
  ];
  download(`pog-log-${fileStamp()}.txt`, header.concat(sessionLog).join('\n') + '\n', 'text/plain');
}

// --- Compare and restore -----------------------------------------------------

let restoreFile = null; // parsed settings file being compared
let restoreRows = [];

async function readBoardForCompare() {
  const s = await send('SETTINGS?');
  const c = await send('CAL?');
  if (!s.startsWith('SETTINGS') || !c.startsWith('CAL ')) throw new Error('the board did not send its settings');
  return { settings: parseSettings(s), calibration: parseKeyValues(c) };
}

async function openSettingsFile(file) {
  const { data, error } = readSettingsFile(await file.text());
  if (error) {
    $('settings-msg').textContent = error;
    return;
  }
  restoreFile = data;
  $('restore-msg').textContent = '';
  await renderCompare();
  $('restore-dialog').showModal();
}

async function renderCompare() {
  const board = await readBoardForCompare();
  restoreRows = compareSettings(restoreFile, board);
  const d = restoreFile;
  const when = d.exported ? new Date(d.exported).toLocaleString() : 'unknown time';
  const fileFw = d.device && d.device.firmware ? d.device.firmware.version : 'unknown';
  const boardFw = fw ? fw.info.version : '?';
  const diffs = restoreRows.filter((r) => !r.same).length;
  const admin = level >= 3;
  $('restore-summary').textContent =
    `File saved ${when} from "${(d.device && d.device.name) || 'unknown'}", firmware ${fileFw}. ` +
    `This board: "${$('f-name').textContent}", firmware ${boardFw}. ` +
    (diffs ? `${diffs} setting${diffs === 1 ? '' : 's'} differ.` : 'Everything matches the board.') +
    (admin ? '' : ' Compare only: unlock admin level (Access) to restore.');

  const body = $('restore-body');
  body.replaceChildren();
  for (const r of restoreRows) {
    if (r.same && !$('restore-all').checked) continue;
    const tr = document.createElement('tr');
    tr.className = r.same ? 'same' : 'diff';
    const name = document.createElement('td');
    name.textContent = r.label;
    if (r.note) {
      const note = document.createElement('span');
      note.className = 'note';
      note.textContent = r.note;
      name.append(note);
    }
    const b = document.createElement('td');
    b.textContent = r.board;
    const f = document.createElement('td');
    f.textContent = r.file;
    const pick = document.createElement('td');
    if (r.restore && !r.same) {
      const box = document.createElement('input');
      box.type = 'checkbox';
      box.checked = true;
      box.disabled = !admin;
      box.dataset.key = r.key;
      box.setAttribute('aria-label', `Restore ${r.label}`);
      pick.append(box);
    } else pick.textContent = r.same ? 'same' : '–';
    tr.append(name, b, f, pick);
    body.append(tr);
  }
  $('btn-restore').disabled = !admin || !body.querySelector('input:checked');
  $('btn-restore-save').disabled = !admin;
}

async function restoreSelected() {
  const keys = [...$('restore-body').querySelectorAll('input:checked')].map((el) => el.dataset.key);
  const rows = restoreRows.filter((r) => keys.includes(r.key));
  if (!rows.length) return;
  $('btn-restore').disabled = true;
  const done = [];
  const failed = [];
  let reboot = false;
  for (const r of rows) {
    for (const cmd of r.restore) {
      const res = restoreResult(await send(cmd).catch((e) => `ERR ${e.message}`));
      if (res.ok) {
        done.push(r.label);
        reboot ||= Boolean(res.reboot);
      } else failed.push(`${r.label}: ${res.why}`);
    }
  }
  await renderCompare().catch(() => {});
  await refreshSettings().catch(() => {});
  await refreshCal().catch(() => {});
  $('restore-msg').textContent =
    (done.length ? `Restored: ${done.join(', ')}. Press "Save on the board" to keep them after a restart.` : '') +
    (reboot ? ' Some take effect only after Save and a restart (Reboot).' : '') +
    (failed.length ? ` Not restored: ${failed.join('; ')}.` : '');
}

// --- Settings ------------------------------------------------------------------

async function applySettings(e) {
  e.preventDefault();
  const f = $('settings-form');
  if (!f.reportValidity()) return;
  const changes = [];
  for (const el of f.elements) {
    if (!el.name || el.dataset.unsupported) continue;
    let value;
    if (el.type === 'checkbox') value = el.checked ? '1' : '0';
    else if (el.type === 'password') {
      if (!el.value) continue;
      value = el.value;
    } else value = String(el.value).trim();
    if (el.type !== 'password' && value === loadedSettings[el.name]) continue;
    changes.push([el.name, value]);
  }
  if (!changes.length) {
    $('settings-msg').textContent = 'Nothing changed.';
    return;
  }
  const results = [];
  let reboot = false;
  for (const [key, value] of changes) {
    const reply = await send(`SET ${key} ${value}`).catch((err) => `ERR ${err.message}`);
    if (reply === 'OK reboot') reboot = true;
    results.push(`${key}: ${reply.startsWith('OK') ? 'applied' : reply}`);
  }
  await refreshSettings();
  $('settings-msg').textContent =
    results.join('; ') +
    '. ' +
    (reboot ? 'Some changes need Save, then Reboot.' : 'Press Save to keep them after a reboot.');
}

async function simple(cmd, confirmText) {
  if (confirmText && !confirm(confirmText)) return;
  const reply = await send(cmd).catch((err) => `ERR ${err.message}`);
  $('settings-msg').textContent = `${cmd}: ${reply}`;
  if (/^OK/.test(reply) && /restart|REBOOT/.test(reply + cmd)) {
    $('settings-msg').textContent += ' The board is restarting; reconnect if the connection drops.';
    return;
  }
  await refreshSettings().catch(() => {});
}

// --- Calibration -------------------------------------------------------------

const SVG_Y = (v) => v; // raw Y is drawn downwards, like the HID Y axis

async function refreshCal() {
  const reply = await send('CAL?');
  if (!reply.startsWith('CAL ')) return;
  cal = parseCal(reply);
  renderCal();
}

// Map a normalised point (-1..1 per axis) back to raw units for drawing.
function toRaw(nx, ny) {
  const ax = (n, a) => a.centre + n * (n >= 0 ? a.max - a.centre : a.centre - a.min);
  return [ax(nx, cal.x), ax(ny, cal.y)];
}

function zonePoints(radius, mode) {
  const pts = [];
  if (mode === 'axial') {
    for (const [nx, ny] of [
      [-radius, -radius],
      [radius, -radius],
      [radius, radius],
      [-radius, radius],
    ])
      pts.push(toRaw(nx, ny));
  } else {
    for (let i = 0; i < 64; i++) {
      const t = (i / 64) * 2 * Math.PI;
      pts.push(toRaw(radius * Math.cos(t), radius * Math.sin(t)));
    }
  }
  return pts.map(([x, y]) => `${x.toFixed(0)},${SVG_Y(y).toFixed(0)}`).join(' ');
}

function tuning() {
  // Slider values (may be ahead of the board while being dragged).
  return {
    dzinner: Number($('cal-dzinner').value),
    dzouter: Number($('cal-dzouter').value),
    curve: Number($('cal-curve').value),
    dzmode: $('cal-dzmode').value,
  };
}

function renderCal() {
  if (!cal) return;
  const r = $('raw-range');
  r.setAttribute('x', cal.x.min);
  r.setAttribute('y', cal.y.min);
  r.setAttribute('width', Math.max(cal.x.max - cal.x.min, 1));
  r.setAttribute('height', Math.max(cal.y.max - cal.y.min, 1));
  const cx = $('raw-cx');
  cx.setAttribute('x1', cal.x.centre);
  cx.setAttribute('x2', cal.x.centre);
  cx.setAttribute('y1', cal.y.min);
  cx.setAttribute('y2', cal.y.max);
  const cy = $('raw-cy');
  cy.setAttribute('y1', cal.y.centre);
  cy.setAttribute('y2', cal.y.centre);
  cy.setAttribute('x1', cal.x.min);
  cy.setAttribute('x2', cal.x.max);

  const seen = $('raw-seen');
  seen.hidden = !(cal.capturing && cal.seenX && cal.seenY);
  $('seen-note').hidden = seen.hidden;
  if (!seen.hidden) {
    seen.setAttribute('x', cal.seenX[0]);
    seen.setAttribute('y', cal.seenY[0]);
    seen.setAttribute('width', Math.max(cal.seenX[1] - cal.seenX[0], 1));
    seen.setAttribute('height', Math.max(cal.seenY[1] - cal.seenY[0], 1));
  }

  // Sliders follow the board unless the user is adjusting one.
  for (const [id, value] of [
    ['cal-dzinner', cal.dzinner],
    ['cal-dzouter', cal.dzouter],
    ['cal-curve', cal.curve],
    ['cal-dzmode', cal.dzmode],
  ]) {
    if (document.activeElement !== $(id)) $(id).value = value;
  }
  for (const key of ['invx', 'invy', 'swapxy']) $(`cal-${key}`).checked = cal[key];
  renderFlip();
  renderTuning();

  $('f-cal').textContent = cal.capturing
    ? 'capturing range…'
    : cal.valid
      ? `calibrated (X ${cal.x.min}/${cal.x.centre}/${cal.x.max}, Y ${cal.y.min}/${cal.y.centre}/${cal.y.max})`
      : 'not calibrated (defaults)';
  $('btn-cal-range').textContent = cal.capturing ? 'Finish range capture' : 'Start range capture';
  $('btn-cal-cancel').hidden = !cal.capturing;
}

// Draw the raw plot the way the output moves: with Swap X and Y the plot is
// transposed, and Reverse X/Y mirror it (after the swap, as on the board).
// The raw numbers shown beside it stay raw.
function renderFlip() {
  const { invx, invy, swapxy } = cal;
  const parts = [];
  if (invx || invy)
    parts.push(`translate(${invx ? 4095 : 0} ${invy ? 4095 : 0}) scale(${invx ? -1 : 1} ${invy ? -1 : 1})`);
  if (swapxy) parts.push('matrix(0 1 1 0 0 0)');
  const view = $('raw-view');
  if (parts.length) view.setAttribute('transform', parts.join(' '));
  else view.removeAttribute('transform');
  const what = [swapxy && 'X and Y swapped', invx && 'X reversed', invy && 'Y reversed'].filter(Boolean);
  $('flip-note').hidden = what.length === 0;
  $('flip-what').textContent = what.join(', ');
}

function renderTuning() {
  if (!cal) return;
  const t = tuning();
  $('o-dzinner').textContent = `${(t.dzinner / 10).toFixed(1)} %`;
  $('o-dzouter').textContent = `${(t.dzouter / 10).toFixed(1)} %`;
  $('o-curve').textContent = `${t.curve}`;
  // Corner labels, outside the flipped group so they stay readable.
  $('dz-label-inner').textContent = `inner dead zone ${(t.dzinner / 10).toFixed(1)} %`;
  $('dz-label-outer').textContent = `outer saturation ${(t.dzouter / 10).toFixed(1)} %`;
  $('raw-dz-inner').setAttribute('points', zonePoints(t.dzinner / 1000, t.dzmode));
  const outer = zonePoints(1 - t.dzouter / 1000, t.dzmode);
  $('raw-dz-outer').setAttribute('points', outer);
  // Saturation band: the calibrated box minus the outer edge (even-odd fill).
  const { x: ax, y: ay } = cal;
  const box = `M${ax.min},${ay.min} H${ax.max} V${ay.max} H${ax.min} Z`;
  $('raw-dz-band').setAttribute('d', `${box} M${outer.replace(/ /g, ' L')} Z`);
  const pts = [];
  for (let i = 0; i <= 100; i++) {
    const m = i / 100;
    pts.push(`${m.toFixed(3)},${(-shape(m, t.dzinner, t.dzouter, t.curve)).toFixed(4)}`);
  }
  $('curve-line').setAttribute('points', pts.join(' '));
}

function showRaw(raw) {
  if (!raw.x) return;
  const names = { adc: 'stick (ADC)', inject: 'simulated', none: 'no stick' };
  $('f-rawsrc').textContent = names[raw.src] || raw.src;
  $('f-raw').textContent = raw.src === 'none' ? '–' : `${raw.x} / ${raw.y}`;
  const dot = $('raw-dot');
  dot.style.display = raw.src === 'none' ? 'none' : '';
  dot.setAttribute('cx', raw.x);
  dot.setAttribute('cy', SVG_Y(Number(raw.y)));
}

const CAL_ERRORS = {
  'ERR nostick': 'No stick reading: wire a stick (POC_STICK_ENABLED=1) or use "Simulate a stick" below.',
  'ERR range': 'Not enough travel recorded on one side of an axis; move the stick further and try again.',
  'ERR notactive': 'Range capture is not running.',
  'ERR denied': 'Needs admin access.',
};

async function calCommand(cmd, okText) {
  const reply = await send(cmd).catch((e) => `ERR ${e.message}`);
  $('cal-msg').textContent = reply.startsWith('OK') ? okText : CAL_ERRORS[reply] || reply;
  await refreshCal().catch(() => {});
  await refreshSettings().catch(() => {});
}

// Send only the latest simulated raw position, one RAW command at a time.
function rawSender() {
  let latest = null;
  let busy = false;
  return async function update(x, y) {
    latest = [x, y];
    if (busy) return;
    busy = true;
    while (latest) {
      const [vx, vy] = latest;
      latest = null;
      await send(`RAW ${vx} ${vy}`).catch(() => {});
    }
    busy = false;
  };
}

// --- LED ring ----------------------------------------------------------------

const SVG_NS = 'http://www.w3.org/2000/svg';
const RING_ERRORS = {
  'ERR disabled': 'The ring is turned off: tick "Ring fitted" first.',
  'ERR range': 'No LED with that number on this ring.',
  'ERR denied': 'Needs control access (admin for the settings).',
  'ERR unknown': 'This firmware has no ring commands; install a newer one.',
};

async function refreshRing() {
  const reply = await send('RING?').catch(() => '');
  ring = parseRing(reply);
  if (ring) {
    const pled = /^PLED recv=\d (\d)/.exec(await send('PLED?').catch(() => ''));
    if (pled) $('ring-player').value = pled[1];
  }
  renderRing();
}

function ringMessage(text) {
  $('ring-msg').textContent = text;
}

function renderRing() {
  const dots = $('ring-dots');
  dots.replaceChildren();
  if (!ring) {
    $('f-ring').textContent = client ? 'not in this firmware' : '–';
    for (const id of ['f-ring-up', 'f-ring-dir', 'f-ring-test']) $(id).textContent = '–';
    $('ring-centre').textContent = '';
    return;
  }
  $('f-ring').textContent = `${ring.on ? 'on' : 'off'}, ${ring.count} LEDs on GPIO${ring.pin}`;
  $('f-ring-up').textContent = `LED ${ring.offset} on the chain`;
  $('f-ring-dir').textContent = ring.reverse ? 'chain runs anticlockwise' : 'chain runs clockwise';
  $('f-ring-test').textContent =
    ring.test >= 0 ? `LED ${ring.test} (${clockName(positionOf(ring, ring.test))})` : 'none';
  $('ring-centre').textContent = ring.on ? '' : 'off';
  $('ring-rev').checked = ring.reverse;
  $('ring-on').checked = ring.on;
  if (loadedSettings.ringmode) $('ring-mode').value = loadedSettings.ringmode;
  for (let p = 0; p < ring.count; p++) {
    const a = (p / ring.count) * 2 * Math.PI;
    const index = indexFor(ring, p);
    const g = document.createElementNS(SVG_NS, 'g');
    g.classList.add('ring-led');
    if (index === ring.test) g.classList.add('lit');
    if (!ring.on) g.classList.add('off');
    g.setAttribute('transform', `translate(${(Math.sin(a) * 92).toFixed(1)} ${(-Math.cos(a) * 92).toFixed(1)})`);
    g.setAttribute('role', 'button');
    g.setAttribute('aria-label', `Light LED ${index} (${clockName(p)})`);
    const dot = document.createElementNS(SVG_NS, 'circle');
    dot.setAttribute('r', '14');
    const label = document.createElementNS(SVG_NS, 'text');
    label.setAttribute('y', '5');
    label.textContent = String(index);
    g.append(dot, label);
    g.addEventListener('click', () => ringLight(index));
    dots.append(g);
    const hour = hourLabel(p, ring.count);
    if (['12', '3', '6', '9'].includes(hour)) {
      const t = document.createElementNS(SVG_NS, 'text');
      t.classList.add('ring-hour');
      t.setAttribute('x', (Math.sin(a) * 58).toFixed(1));
      t.setAttribute('y', (-Math.cos(a) * 58 + 5).toFixed(1));
      t.textContent = hour;
      dots.append(t);
    }
  }
}

function clockName(position) {
  if (!ring || position < 0) return '';
  const hours = (position * 12) / ring.count;
  const h = Math.floor(hours) || 12;
  return Number.isInteger(hours) ? `${h} o'clock` : `past ${h} o'clock`;
}

async function ringCommand(cmd) {
  const reply = await send(cmd).catch((e) => `ERR ${e.message}`);
  if (!reply.startsWith('OK')) ringMessage(RING_ERRORS[reply] || `${cmd}: ${reply}`);
  return reply.startsWith('OK');
}

async function ringLight(index) {
  if (!ring) return;
  if (await ringCommand(`RING ${index}`)) {
    ring.test = index;
    renderRing();
    ringMessage(`LED ${index} is lit. If it's the one at the top, press "Lit LED is 12 o'clock".`);
  }
}

function ringStep(delta) {
  if (!ring || !ring.count) return;
  const from = ring.test >= 0 ? ring.test : ring.offset - delta;
  ringLight((((from + delta) % ring.count) + ring.count) % ring.count);
}

async function ringStartChase() {
  if (!ring || ringChase) return;
  const run = { stop: false };
  ringChase = run;
  $('btn-ring-chase').disabled = true;
  ringMessage('Chasing from 12 o’clock, clockwise as you look at the ring…');
  for (let lap = 0; lap < 2 && !run.stop; lap++) {
    for (let p = 0; p < ring.count && !run.stop; p++) {
      const index = indexFor(ring, p);
      // 12 o'clock in green, so the start of each lap is easy to see.
      const ok = await ringCommand(p === 0 ? `RING ${index} 0 64 0` : `RING ${index}`);
      if (!ok) run.stop = true;
      ring.test = index;
      renderRing();
      await sleep(p === 0 ? 500 : 180);
    }
  }
  await ringCommand('RING OFF');
  ring.test = -1;
  ringChase = null;
  $('btn-ring-chase').disabled = !(client && level >= 2);
  renderRing();
  if (!run.stop)
    ringMessage(
      'Did the green LED start at the top and the chase go clockwise? If it went anticlockwise, tick "Chain runs anticlockwise" and chase again.',
    );
}

async function ringStop() {
  if (ringChase) ringChase.stop = true;
  if (await ringCommand('RING OFF')) {
    ring.test = -1;
    renderRing();
    ringMessage('Back to the normal display.');
  }
}

async function ringSet(key, value, okText) {
  const reply = await send(`SET ${key} ${value}`).catch((e) => `ERR ${e.message}`);
  ringMessage(reply.startsWith('OK') ? okText : RING_ERRORS[reply] || `SET ${key}: ${reply}`);
  await refreshSettings().catch(() => {}); // first: the ring card reads ringmode from it
  await refreshRing();
}

async function ringMakeUp() {
  if (!ring) return;
  if (ring.test < 0) {
    ringMessage('Light an LED first (click a dot, or Next), then press this when the one at the top is lit.');
    return;
  }
  const index = ring.test;
  await ringSet('ringoff', index, `LED ${index} is now 12 o'clock. Try "Chase clockwise", then Save.`);
  await ringCommand(`RING ${index} 0 64 0`); // keep it lit, in green: it's the top now
}

// --- Bluetooth signal ----------------------------------------------------------

const RSSI_TOP = -30; // dBm at the top of the chart
const RSSI_BOTTOM = -100; // and at the bottom

// --- Bluetooth hosts ---------------------------------------------------------

let hosts = null; // parsed HOSTS?, null when the firmware hasn't got it

async function refreshHosts() {
  const reply = await send('HOSTS?').catch(() => '');
  hosts = parseHosts(reply);
  const body = $('hosts-body');
  body.replaceChildren();
  if (!hosts) {
    $('f-allow').textContent = client ? 'not in this firmware' : '–';
    return;
  }
  const allowed = hosts.filter((h) => h.allowed);
  $('f-allow').textContent = allowed.length
    ? `only ${allowed.map((h) => h.label || h.addr).join(', ')}`
    : 'any host (no allow list)';
  if (!hosts.length) {
    const tr = document.createElement('tr');
    const td = document.createElement('td');
    td.colSpan = 4;
    td.textContent = 'No hosts yet: pair one, and it shows here.';
    tr.append(td);
    body.append(tr);
  }
  for (const h of hosts) {
    const tr = document.createElement('tr');
    const name = document.createElement('td');
    name.className = h.label ? 'host-label' : 'muted';
    name.textContent = h.label || 'no name';
    const addr = document.createElement('td');
    const code = document.createElement('code');
    code.textContent = h.addr;
    addr.append(code);
    const state = document.createElement('td');
    state.textContent = hostState(h);
    const actions = document.createElement('td');
    actions.dataset.level = '3';
    const button = (text, action, title) => {
      const b = document.createElement('button');
      b.type = 'button';
      b.textContent = text;
      b.dataset.action = action;
      b.dataset.addr = h.addr;
      if (title) b.title = title;
      actions.append(b);
    };
    button('Name…', 'label', 'Give this host a name, shown here and on every computer running the WB');
    button(h.allowed ? 'Disallow' : 'Allow', h.allowed ? 'disallow' : 'allow', 'Add to or remove from the allow list');
    button(h.banned ? 'Unban' : 'Ban', h.banned ? 'unban' : 'ban');
    if (h.paired || h.connected) button('Forget', 'forget', 'Delete its pairing; the host must forget the board too');
    tr.append(name, addr, state, actions);
    body.append(tr);
  }
  applyLevel();
}

async function hostCommand(cmd, confirmText) {
  if (confirmText && !confirm(confirmText)) return;
  const reply = await send(cmd).catch((err) => `ERR ${err.message}`);
  $('hosts-msg').textContent = `${cmd}: ${reply}`;
  await refreshHosts().catch(() => {});
}

async function hostAction(e) {
  const b = e.target.closest('button[data-action]');
  if (!b || !hosts) return;
  const h = hosts.find((x) => x.addr === b.dataset.addr);
  if (!h) return;
  const allowList = hosts.filter((x) => x.allowed).map((x) => x.addr);
  const who = h.label || h.addr;
  switch (b.dataset.action) {
    case 'label': {
      const text = prompt(`Name for ${h.addr} (up to 20 characters; empty to remove):`, h.label);
      if (text === null) return;
      const t = text.trim();
      if (t && !validLabel(t)) {
        $('hosts-msg').textContent = 'A name is 1–20 plain characters, without ".';
        return;
      }
      await hostCommand(`HOST LABEL ${h.addr} ${t || '-'}`);
      return;
    }
    case 'allow':
      await hostCommand(
        `ALLOW ${[...allowList, h.addr].join(',')}`,
        allowList.length
          ? null
          : `Only ${who} will be able to connect over Bluetooth (other hosts are disconnected). Continue?`,
      );
      return;
    case 'disallow': {
      const rest = allowList.filter((a) => a !== h.addr);
      await hostCommand(`ALLOW ${rest.length ? rest.join(',') : '-'}`);
      return;
    }
    case 'ban':
      await hostCommand(
        `BAN ${h.addr}`,
        `Ban ${who}? It is disconnected and its pairing deleted whenever it connects.`,
      );
      return;
    case 'unban':
      await hostCommand(`UNBAN ${h.addr}`);
      return;
    case 'forget':
      await hostCommand(
        `HOST FORGET ${h.addr}`,
        `Forget ${who}? Its pairing is deleted; to connect again, it must forget the board and pair anew.`,
      );
      return;
  }
}

async function refreshRssi() {
  const reply = await send('RSSI?').catch(() => '');
  const r = parseRssi(reply);
  rssiSupported = Boolean(r);
  if (!r) {
    $('f-rssi').textContent = client ? 'not in this firmware' : '–';
    return;
  }
  const now = Date.now();
  rssiSamples.push({ t: now, weakest: r.weakest, links: r.links });
  while (rssiSamples.length && now - rssiSamples[0].t > RSSI_WINDOW_MS) rssiSamples.shift();
  renderRssi(r);
}

function renderRssi(r) {
  const count = ring ? ring.count : 12;
  if (r.weakest === null) $('f-rssi').textContent = 'no Bluetooth link';
  else
    $('f-rssi').textContent =
      `${r.weakest} dBm, ${signalBand(r.weakest)} (ring: ${signalLeds(r.weakest, count)} of ${count} LEDs)`;
  $('f-rssi-links').textContent = r.links.length
    ? r.links.map((l) => `${l.addr}: ${l.rssi === null ? 'n/a' : `${l.rssi} dBm`}`).join('; ')
    : 'none';
  const values = rssiSamples.map((s) => s.weakest).filter((v) => v !== null);
  $('f-rssi-range').textContent = values.length
    ? `${Math.min(...values)} to ${Math.max(...values)} dBm, average ${Math.round(values.reduce((a, b) => a + b, 0) / values.length)} dBm`
    : '–';
  drawRssi();
}

// Chart y (5 at the top to 165 at the bottom) for a value in dBm, clamped.
function rssiY(dbm) {
  const clamped = Math.max(RSSI_BOTTOM, Math.min(RSSI_TOP, dbm));
  return ((RSSI_TOP - clamped) / (RSSI_TOP - RSSI_BOTTOM)) * 160 + 5;
}

// The chart is drawn at its width on the page, so its labels aren't stretched.
function rssiWidth() {
  return Math.max(200, Math.round($('rssi-chart').getBoundingClientRect().width) || 600);
}

function drawRssiGrid() {
  const w = rssiWidth();
  $('rssi-chart').setAttribute('viewBox', `0 0 ${w} 170`);
  const grid = $('rssi-grid');
  grid.replaceChildren();
  // Bands as the ring colours them, and labelled lines every 10 dBm.
  for (const [top, bottom, cls] of [
    [RSSI_TOP, -65, 'band-good'],
    [-65, -78, 'band-fair'],
    [-78, RSSI_BOTTOM, 'band-weak'],
  ]) {
    const rect = document.createElementNS(SVG_NS, 'rect');
    rect.setAttribute('x', '0');
    rect.setAttribute('width', String(w));
    rect.setAttribute('y', rssiY(top));
    rect.setAttribute('height', rssiY(bottom) - rssiY(top));
    rect.setAttribute('class', cls);
    grid.append(rect);
  }
  for (let d = -40; d >= -90; d -= 10) {
    const line = document.createElementNS(SVG_NS, 'line');
    line.setAttribute('x1', '0');
    line.setAttribute('x2', String(w));
    line.setAttribute('y1', rssiY(d));
    line.setAttribute('y2', rssiY(d));
    line.setAttribute('class', 'rssi-gridline');
    const label = document.createElementNS(SVG_NS, 'text');
    label.setAttribute('x', '4');
    label.setAttribute('y', rssiY(d) - 2);
    label.setAttribute('class', 'rssi-label');
    label.textContent = `${d} dBm`;
    grid.append(line, label);
  }
}

function drawRssi() {
  const w = rssiWidth();
  if ($('rssi-chart').viewBox.baseVal.width !== w) drawRssiGrid();
  const now = Date.now();
  const points = rssiSamples
    .filter((s) => s.weakest !== null)
    .map((s) => `${(w - ((now - s.t) / RSSI_WINDOW_MS) * w).toFixed(1)},${rssiY(s.weakest).toFixed(1)}`);
  $('rssi-line').setAttribute('points', points.join(' '));
}

function rssiCsv() {
  const rows = ['time,weakest_dbm,links'];
  for (const s of rssiSamples) {
    const links = s.links.map((l) => `${l.addr}=${l.rssi === null ? 'na' : l.rssi}`).join(' ');
    rows.push(`${new Date(s.t).toISOString()},${s.weakest === null ? '' : s.weakest},${links}`);
  }
  return rows.join('\n') + '\n';
}

// --- Screenshots -----------------------------------------------------------------

// ?shot=<card id> (tools/screenshots.sh): only that card, on the simulated
// board, set up to show something; "page" keeps the whole page.
const SHOT_SETUP = {
  'card-ring': () => ringLight(2),
  'card-sim': () => {
    $('auto-stick').selectedIndex = 1;
    return startAuto();
  },
  'card-control': async () => {
    await send('PRESS 3');
    await send('AXIS x 12000');
    await send('AXIS y -20000');
  },
};

async function startShot(id) {
  document.body.classList.add('shot');
  if (id !== 'page') {
    for (const card of document.querySelectorAll('main > section')) card.hidden = card.id !== id;
    document.body.classList.add('shot-card');
  }
  if (await connect('demo')) await SHOT_SETUP[id]?.();
}

// --- Wiring --------------------------------------------------------------------

function init() {
  buildButtons();
  $('wb-version').textContent = `WB ${WB_VERSION}`;
  document.title = `POG Workbench ${WB_VERSION}`;

  if (!window.isSecureContext) {
    $('support').hidden = false;
    $('support').textContent =
      'Open this page from http://localhost or https://; browsers block serial and Bluetooth access on other pages.';
  }
  if (!('serial' in navigator)) {
    $('btn-serial').disabled = true;
    $('btn-serial').title = 'Web Serial is not supported in this browser';
  }
  if (!('bluetooth' in navigator)) {
    $('btn-ble').disabled = true;
    $('btn-ble').title = 'Web Bluetooth is not supported in this browser';
  }
  if (!('serial' in navigator) && !('bluetooth' in navigator)) {
    $('support').hidden = false;
    $('support').textContent =
      'This browser supports neither Web Serial nor Web Bluetooth. Use Chrome or Edge on a desktop.';
  }

  $('btn-serial').addEventListener('click', () => connect('serial'));
  $('btn-ble').addEventListener('click', () => connect('ble'));
  $('btn-demo').addEventListener('click', () => connect('demo'));
  // ?demo in the address: start on the simulated board (for trying the WB
  // without hardware, and for the screenshots).
  const params = new URLSearchParams(location.search);
  if (params.has('shot')) startShot(params.get('shot'));
  else if (params.has('demo')) connect('demo');
  $('btn-disconnect').addEventListener('click', async () => {
    await disconnect();
    setStatus('Disconnected.');
  });

  const sendX = axisSender('x');
  const sendY = axisSender('y');
  $('ctl-x').addEventListener('input', (e) => sendX(e.target.value));
  $('ctl-y').addEventListener('input', (e) => sendY(e.target.value));
  $('btn-centre').addEventListener('click', () => {
    $('ctl-x').value = 0;
    $('ctl-y').value = 0;
    sendX(0);
    sendY(0);
  });
  $('btn-reset').addEventListener('click', async () => {
    await stopAuto(false);
    await send('RESET').catch(() => {});
    resetControls();
  });
  $('btn-gpio').addEventListener('click', async () => {
    await stopAuto();
    await send('DEBUG OFF').catch(() => {});
    resetControls();
  });

  // Simulator
  for (const [id, patterns] of [
    ['auto-stick', STICK_PATTERNS],
    ['auto-buttons', BUTTON_PATTERNS],
  ]) {
    $(id).append(new Option(CYCLE_LABEL, CYCLE));
    for (const [key, p] of Object.entries(patterns)) $(id).append(new Option(p.label, key));
    $(id).value = CYCLE;
  }
  for (let i = 1; i <= BUTTON_COUNT; i++) {
    const ind = document.createElement('span');
    ind.id = `auto-ind-${i}`;
    ind.textContent = i;
    $('auto-buttons-ind').appendChild(ind);
  }
  $('auto-speed').addEventListener('input', () => ($('o-auto-speed').textContent = `${$('auto-speed').value}×`));
  $('btn-auto').addEventListener('click', () => (auto.timer ? stopAuto() : startAuto()));

  $('btn-fw-file').addEventListener('click', () => $('fw-file').click());
  $('fw-file').addEventListener('change', (e) => {
    const file = e.target.files[0];
    e.target.value = '';
    if (file)
      chooseFirmware(file).catch((err) => fwInstallMessage(`Could not read the file: ${err.message}`, 'err-text'));
  });
  $('btn-fw-install').addEventListener('click', () => installFirmware());
  $('btn-fw-cancel').addEventListener('click', () => {
    if (updating) updating.cancel();
    fwInstallMessage('Cancelling…');
  });

  $('btn-fw-refresh').addEventListener('click', () =>
    refreshFirmware().catch((e) => ($('fw-msg').textContent = e.message)),
  );

  $('settings-form').addEventListener('submit', applySettings);
  $('btn-export').addEventListener('click', () =>
    exportSettings().catch((e) => ($('settings-msg').textContent = `Could not read the settings: ${e.message}`)),
  );
  $('btn-log-download').addEventListener('click', downloadLog);
  $('btn-compare').addEventListener('click', () => $('restore-file').click());
  $('restore-file').addEventListener('change', (e) => {
    const file = e.target.files[0];
    e.target.value = ''; // so choosing the same file again still fires
    if (file)
      openSettingsFile(file).catch((err) => ($('settings-msg').textContent = `Could not compare: ${err.message}`));
  });
  $('restore-all').addEventListener('change', () => renderCompare().catch(() => {}));
  $('btn-restore').addEventListener('click', () =>
    restoreSelected().catch((err) => ($('restore-msg').textContent = err.message)),
  );
  $('btn-restore-save').addEventListener('click', async () => {
    const reply = await send('SAVE').catch((e) => `ERR ${e.message}`);
    $('restore-msg').textContent = reply === 'OK' ? 'Saved on the board.' : `Save: ${reply}`;
    await refreshSettings().catch(() => {});
  });
  $('btn-restore-close').addEventListener('click', () => $('restore-dialog').close());
  $('btn-log-clear').addEventListener('click', () => {
    sessionLog.length = 0;
    $('log').replaceChildren();
  });
  $('btn-save').addEventListener('click', () => simple('SAVE'));
  $('btn-reload').addEventListener('click', () => refreshSettings().catch(() => {}));
  $('btn-defaults').addEventListener('click', () =>
    simple(
      'DEFAULTS',
      'Reset all settings to defaults? This also clears the PINs. Press Save afterwards to keep the defaults.',
    ),
  );
  $('btn-reboot').addEventListener('click', () => simple('REBOOT', 'Restart the board? Unsaved changes are lost.'));
  $('btn-factory').addEventListener('click', () =>
    simple('FACTORYRESET', 'Erase all settings and Bluetooth pairings, and restart? Hosts will need to pair again.'),
  );

  $('auth-form').addEventListener('submit', async (e) => {
    e.preventDefault();
    const pin = $('auth-pin').value.trim();
    if (!pin) return;
    const reply = await send(`AUTH ${pin}`).catch((err) => `ERR ${err.message}`);
    $('auth-pin').value = '';
    if (reply.startsWith('OK')) sessionPin = pin; // kept in memory only, to unlock again after an update's restart
    const messages = {
      'ERR auth':
        loadedSettings && loadedSettings.pinctrl === 'unset' && loadedSettings.pinadmin === 'unset'
          ? 'The board has no PIN set (one set but not saved is lost when it restarts). Set one over "COM" and press Save.'
          : 'Wrong PIN.',
      'ERR locked': 'Too many wrong PINs; try again in 30 seconds.',
      'ERR insecure': 'The Bluetooth link is not encrypted. Pair the board with this computer first.',
    };
    $('auth-msg').textContent = reply.startsWith('OK') ? 'Unlocked.' : messages[reply] || reply;
    await refreshLevel().catch(() => {});
    if (level >= 1) await refreshSettings().catch(() => {});
  });
  $('btn-logout').addEventListener('click', async () => {
    await send('LOGOUT').catch(() => {});
    $('auth-msg').textContent = 'Locked.';
    await refreshLevel().catch(() => {});
  });

  $('console-form').addEventListener('submit', async (e) => {
    e.preventDefault();
    const cmd = $('console-input').value.trim();
    if (!cmd || !client) return;
    $('console-input').value = '';
    // onTraffic logs commands and replies, except poll-type commands while
    // polling is hidden: show those here, since they were typed by hand.
    const hidden = POLL_COMMANDS.has(cmd.split(/\s+/)[0].toUpperCase()) && !$('show-polls').checked;
    if (hidden) log('> ' + cmd, 'tx');
    try {
      const reply = await client.command(cmd, 4000);
      if (hidden) log(reply);
    } catch (err) {
      log(err.message, 'err');
    }
  });

  // Calibration
  $('btn-cal-centre').addEventListener('click', () =>
    calCommand('CAL CENTRE', 'Centre captured. Press Save to keep it.'),
  );
  $('btn-cal-range').addEventListener('click', () => {
    if (cal && cal.capturing) return calCommand('CAL RANGE STOP', 'Range captured. Press Save to keep it.');
    return calCommand('CAL RANGE START', 'Move the stick round its full travel a few times, then press Finish.');
  });
  $('btn-cal-cancel').addEventListener('click', () => calCommand('CAL RANGE CANCEL', 'Range capture cancelled.'));
  $('btn-cal-reset').addEventListener('click', () => {
    if (confirm('Reset the stick calibration to defaults? Press Save afterwards to keep it.'))
      calCommand('CAL RESET', 'Calibration reset. Press Save to keep it.');
  });
  $('btn-cal-save').addEventListener('click', () => calCommand('SAVE', 'Saved.'));
  $('btn-ring-prev').addEventListener('click', () => ringStep(-1));
  $('btn-ring-next').addEventListener('click', () => ringStep(1));
  $('btn-ring-chase').addEventListener('click', ringStartChase);
  $('btn-ring-off').addEventListener('click', ringStop);
  $('btn-ring-up').addEventListener('click', ringMakeUp);
  $('ring-rev').addEventListener('change', (e) =>
    ringSet(
      'ringrev',
      e.target.checked ? 1 : 0,
      e.target.checked ? 'Chain set to anticlockwise.' : 'Chain set to clockwise.',
    ),
  );
  $('ring-on').addEventListener('change', (e) =>
    ringSet('ring', e.target.checked ? 1 : 0, e.target.checked ? 'Ring turned on.' : 'Ring turned off.'),
  );
  $('ring-mode').addEventListener('change', (e) =>
    ringSet(
      'ringmode',
      e.target.value,
      `The ring now shows: ${e.target.selectedOptions[0].textContent}. Save to keep it.`,
    ),
  );
  $('ring-player').addEventListener('change', async (e) => {
    if (await ringCommand(`PLED ${e.target.value}`))
      ringMessage(
        e.target.value === '0'
          ? 'No player number. In "Player number" mode, only 12 o\'clock shows, dimly.'
          : `Player ${e.target.value} set for testing; choose "Player number" under Shows to see it on the ring.`,
      );
  });
  drawRssiGrid();
  $('btn-rssi-clear').addEventListener('click', () => {
    rssiSamples.length = 0;
    drawRssi();
    $('f-rssi-range').textContent = '–';
  });
  $('btn-rssi-csv').addEventListener('click', () => download(`pog-rssi-${fileStamp()}.csv`, rssiCsv(), 'text/csv'));
  $('hosts-body').addEventListener('click', hostAction);
  $('btn-hosts-refresh').addEventListener('click', () => refreshHosts());
  $('btn-allow-any').addEventListener('click', () => hostCommand('ALLOW -'));
  $('btn-ban-current').addEventListener('click', () =>
    hostCommand('BAN CURRENT', 'Ban the connected Bluetooth host? If it is running this WB, it is disconnected.'),
  );
  $('btn-ring-save').addEventListener('click', async () => {
    const reply = await send('SAVE').catch((e) => `ERR ${e.message}`);
    ringMessage(reply.startsWith('OK') ? 'Saved: the ring keeps this layout after a restart.' : `SAVE: ${reply}`);
    await refreshSettings().catch(() => {});
  });
  for (const [id, key] of [
    ['cal-dzinner', 'dzinner'],
    ['cal-dzouter', 'dzouter'],
    ['cal-curve', 'curve'],
    ['cal-dzmode', 'dzmode'],
  ]) {
    $(id).addEventListener('input', renderTuning);
    $(id).addEventListener('change', () => calCommand(`SET ${key} ${$(id).value}`, 'Applied. Press Save to keep it.'));
  }
  for (const key of ['invx', 'invy', 'swapxy']) {
    const box = $(`cal-${key}`);
    box.addEventListener('change', () =>
      calCommand(`SET ${key} ${box.checked ? 1 : 0}`, 'Applied. Press Save to keep it.'),
    );
  }
  const sendRaw = rawSender();
  const simInput = () => {
    $('o-simx').textContent = $('sim-x').value;
    $('o-simy').textContent = $('sim-y').value;
    sendRaw($('sim-x').value, $('sim-y').value);
  };
  $('sim-x').addEventListener('input', simInput);
  $('sim-y').addEventListener('input', simInput);
  $('btn-sim-centre').addEventListener('click', () => {
    $('sim-x').value = cal ? cal.x.centre : 2048;
    $('sim-y').value = cal ? cal.y.centre : 2048;
    simInput();
  });
  $('btn-sim-off').addEventListener('click', () => send('RAW OFF').catch(() => {}));

  setConnectedUi(false);
}

init();

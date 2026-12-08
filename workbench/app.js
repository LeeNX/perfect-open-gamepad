// Open Gamepad Workbench (WB): connects over Web Serial ("COM") or Web Bluetooth
// (NUS) and drives the firmware's console. See docs/command-set.md.

import { ConsoleClient, openSerial, openBluetooth, parseSettings, parseKeyValues } from './console-client.js';
import { parseCal, shape } from './stick-cal.js';

const $ = (id) => document.getElementById(id);
const BUTTON_COUNT = 5;
const POLL_COMMANDS = new Set(['STATE?', 'LINK?', 'STATS?', 'LEVEL?', 'RAW?', 'CAL?']);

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

// --- Log -------------------------------------------------------------------

function log(text, cls = '') {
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
  if (!$('show-polls').checked && (POLL_COMMANDS.has(word) || lastPollReply(word, dir, line))) return;
  log((dir === 'tx' ? '> ' : '') + line, dir === 'tx' ? 'tx' : line.startsWith('ERR') ? 'err' : '');
}

// Poll replies start with the polled name (STATE, LINK, STATS, LEVEL).
function lastPollReply(word, dir, line) {
  return dir === 'rx' && /^(STATE|LINK|STATS|LEVEL|RAW|CAL) /.test(line);
}

// --- Connection ------------------------------------------------------------

function setStatus(text, ok = false) {
  $('status').textContent = text;
  $('status').classList.toggle('ok', ok);
}

function setConnectedUi(connected) {
  $('btn-serial').hidden = connected;
  $('btn-ble').hidden = connected;
  $('btn-disconnect').hidden = !connected;
  if (!connected) {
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
    ])
      $(id).textContent = '–';
  }
}

async function connect(kind) {
  try {
    setStatus(kind === 'serial' ? "Choose the board's COM port…" : 'Choose "Open Gamepad" or "OpenPad"…');
    const handlers = {
      onText: (text) => client && client.feed(text),
      onClose: () => disconnected('Connection closed.'),
    };
    transport = kind === 'serial' ? await openSerial(handlers) : await openBluetooth(handlers);
    client = new ConsoleClient(transport, { onLog: (l) => log(l, l.startsWith('#') ? 'info' : ''), onTraffic });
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

    await refreshAll();
    setStatus(`Connected over ${kind === 'serial' ? 'USB serial (COM)' : 'Bluetooth (NUS)'}.`, true);
    pollEvery = kind === 'serial' ? 1 : 2;
    startPolling(kind === 'serial' ? 300 : 600);
  } catch (err) {
    if (err && err.name === 'NotFoundError') {
      setStatus('No device chosen.');
      return;
    }
    log(String(err && err.message ? err.message : err), 'err');
    await disconnect();
    setStatus('Could not connect: ' + (err && err.message ? err.message : err));
  }
}

async function disconnect() {
  stopPolling();
  const t = transport;
  const c = client;
  client = null;
  transport = null;
  if (c) await c.close().catch(() => {});
  else if (t) await t.close().catch(() => {});
  setConnectedUi(false);
}

function disconnected(reason) {
  if (!client) return;
  log(reason, 'info');
  disconnect().then(() => setStatus(reason));
}

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

async function send(cmd) {
  if (!client) throw new Error('Not connected');
  return client.command(cmd);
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
      ctl.disabled = !(client && level >= needed);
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
  $('settings-msg').textContent = loadedSettings.dirty === '1' ? 'There are applied changes not yet saved.' : '';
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

function showState(st) {
  const buttons = parseInt(st.buttons, 16) || 0;
  for (let i = 0; i < BUTTON_COUNT; i++) $(`ind-${i + 1}`).classList.toggle('on', Boolean(buttons & (1 << i)));
  const x = Number(st.x) || 0;
  const y = Number(st.y) || 0;
  $('stick-dot').style.left = `${50 + (x / 32767) * 42}%`;
  $('stick-dot').style.top = `${50 + (y / 32767) * 42}%`;
  $('f-src').textContent = st.src === 'serial' ? 'test controls' : 'wired inputs';
  $('f-x').textContent = x;
  $('f-y').textContent = y;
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
      if (pollTick % 8 === 0) {
        await refreshStats();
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

// --- Settings ------------------------------------------------------------------

async function applySettings(e) {
  e.preventDefault();
  const f = $('settings-form');
  if (!f.reportValidity()) return;
  const changes = [];
  for (const el of f.elements) {
    if (!el.name) continue;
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
  renderTuning();

  $('f-cal').textContent = cal.capturing
    ? 'capturing range…'
    : cal.valid
      ? `calibrated (X ${cal.x.min}/${cal.x.centre}/${cal.x.max}, Y ${cal.y.min}/${cal.y.centre}/${cal.y.max})`
      : 'not calibrated (defaults)';
  $('btn-cal-range').textContent = cal.capturing ? 'Finish range capture' : 'Start range capture';
  $('btn-cal-cancel').hidden = !cal.capturing;
}

function renderTuning() {
  if (!cal) return;
  const t = tuning();
  $('o-dzinner').textContent = `${(t.dzinner / 10).toFixed(1)} %`;
  $('o-dzouter').textContent = `${(t.dzouter / 10).toFixed(1)} %`;
  $('o-curve').textContent = `${t.curve}`;
  $('raw-dz-inner').setAttribute('points', zonePoints(t.dzinner / 1000, t.dzmode));
  $('raw-dz-outer').setAttribute('points', zonePoints(1 - t.dzouter / 1000, t.dzmode));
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

// --- Wiring --------------------------------------------------------------------

function init() {
  buildButtons();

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
    await send('RESET').catch(() => {});
    resetControls();
  });
  $('btn-gpio').addEventListener('click', async () => {
    await send('DEBUG OFF').catch(() => {});
    resetControls();
  });

  $('settings-form').addEventListener('submit', applySettings);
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
    const messages = {
      'ERR auth': 'Wrong PIN.',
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
  for (const [id, key] of [
    ['cal-dzinner', 'dzinner'],
    ['cal-dzouter', 'dzouter'],
    ['cal-curve', 'curve'],
    ['cal-dzmode', 'dzmode'],
  ]) {
    $(id).addEventListener('input', renderTuning);
    $(id).addEventListener('change', () => calCommand(`SET ${key} ${$(id).value}`, 'Applied. Press Save to keep it.'));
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

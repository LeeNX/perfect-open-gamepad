// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// A simulated board for the WB's demo mode (?demo): answers the console
// commands the WB uses, in the firmware's reply formats, with a stick moving
// by itself and a Bluetooth link whose signal wanders. Lets people try the WB
// without hardware, and makes screenshots repeatable
// (workbench/tools/screenshots.sh). No browser APIs, so it can be tested in
// Node. Keep the replies in step with firmware/poc-gamepad/src/debug_console.cpp
// and docs/command-set.md.

import { apply } from './stick-cal.js';

const BUTTONS = 6;
const RING_COUNT = 12;
const DEFAULT_SETTINGS = {
  ledpin: '48',
  ledbright: '32',
  ring: '1',
  ringoff: '0',
  ringrev: '0',
  ringmode: 'status',
  outmode: 'auto',
  blemode: 'generic',
  dzinner: '40',
  dzouter: '20',
  dzmode: 'radial',
  curve: '30',
  invx: '0',
  invy: '0',
  swapxy: '0',
  dbgdefault: '0',
  nus: '1',
  nusdefault: '1',
  pinctrl: 'unset',
  pinadmin: 'unset',
  blename: 'POG PoC',
};
const CAL = { x: { min: 420, centre: 2010, max: 3650 }, y: { min: 380, centre: 2075, max: 3700 } };
const SHA0 = '3f0c9a7e5b2d41c8a6e9f1b0d7c3a5e2f4b6d8a0c2e4f6a8b0d2c4e6f8a0b2c4';
const SHA1 = '9b1d3f5a7c9e1b3d5f7a9c1e3b5d7f9a1c3e5b7d9f1a3c5e7b9d1f3a5c7e9b1d';

export class DemoBoard {
  // now: a clock in ms (Date.now in the browser; a fake one in tests).
  constructor({ now = () => Date.now() } = {}) {
    this.now = now;
    this.start = now();
    this.settings = { ...DEFAULT_SETTINGS };
    this.cal = { valid: true, x: { ...CAL.x }, y: { ...CAL.y } };
    this.capture = null; // { x0, x1, y0, y1 } during a range capture
    this.dirty = false;
    this.serial = false; // DEBUG ON: test controls drive the output
    this.buttons = 0;
    this.axis = { x: 0, y: 0 };
    this.inject = null; // RAW <x> <y>
    this.ringTest = { index: -1, until: 0 };
    this.player = 0;
    // Bluetooth hosts: the first is "connected" (as RSSI? says).
    this.hosts = [
      { addr: '02:00:00:00:00:01', label: 'Desk PC', paired: true, connected: true },
      { addr: '02:00:00:00:00:02', label: 'Phone', paired: true, connected: false },
    ];
    this.allow = [];
    this.ban = [];
    this.playerNew = false;
    this.reports = 0;
  }

  uptime() {
    return this.now() - this.start;
  }

  // The stick as the ADC would read it: a slow, slightly wobbly circle that
  // pauses at rest now and then, with a little noise.
  rawStick() {
    if (this.inject) return { ...this.inject, src: 'inject' };
    const t = this.uptime() / 1000;
    const phase = t % 20;
    const noise = () => Math.round((Math.random() - 0.5) * 12);
    if (phase > 16) return { x: CAL.x.centre + noise(), y: CAL.y.centre + noise(), src: 'adc' };
    const a = (phase / 16) * 2 * Math.PI * 2;
    const r = 0.75 + 0.2 * Math.sin(t * 0.7);
    const x = CAL.x.centre + Math.sin(a) * r * (CAL.x.max - CAL.x.centre) + noise();
    const y = CAL.y.centre - Math.cos(a) * r * (CAL.y.centre - CAL.y.min) + noise();
    return { x: Math.round(x), y: Math.round(y), src: 'adc' };
  }

  calConfig() {
    const s = this.settings;
    return {
      x: this.cal.x,
      y: this.cal.y,
      dzinner: Number(s.dzinner),
      dzouter: Number(s.dzouter),
      dzmode: s.dzmode,
      curve: Number(s.curve),
      invx: s.invx === '1',
      invy: s.invy === '1',
      swapxy: s.swapxy === '1',
    };
  }

  // What is being sent to the host.
  state() {
    if (this.serial) return { buttons: this.buttons, ...this.axis };
    const raw = this.rawStick();
    const out = apply(raw.x, raw.y, this.calConfig());
    // Button 1 (BOOT) tapped every few seconds, so the lights show something.
    const t = this.uptime() / 1000;
    const buttons = t % 6 < 0.4 ? 1 : 0;
    return { buttons, x: out.x, y: out.y };
  }

  // One Bluetooth host, walked away and back over about two minutes.
  rssi() {
    const t = this.uptime() / 1000;
    const walk = 0.5 - 0.5 * Math.cos((t / 120) * 2 * Math.PI);
    return Math.round(-48 - walk * 36 + (Math.random() - 0.5) * 6);
  }

  settingsLine() {
    const s = this.settings;
    const order = Object.keys(DEFAULT_SETTINGS).filter((k) => k !== 'blename');
    return `SETTINGS ${order.map((k) => `${k}=${s[k]}`).join(' ')} dirty=${this.dirty ? 1 : 0} blename="${s.blename}"`;
  }

  set(key, value) {
    const k = key.toLowerCase();
    const s = this.settings;
    const int = (lo, hi) => /^\d+$/.test(value) && Number(value) >= lo && Number(value) <= hi;
    const bool = () => ['0', '1', 'on', 'off', 'true', 'false'].includes(value.toLowerCase());
    const asBool = () => (['1', 'on', 'true'].includes(value.toLowerCase()) ? '1' : '0');
    let reboot = false;
    if (k === 'ledpin') {
      if (!int(0, 48)) return 'ERR value';
      if ([19, 20, 35, 36, 37].includes(Number(value))) return 'ERR reserved';
      s.ledpin = String(Number(value));
    } else if (k === 'ledbright') {
      if (!int(1, 255)) return 'ERR value';
      s.ledbright = String(Number(value));
    } else if (['ring', 'ringrev', 'invx', 'invy', 'swapxy'].includes(k)) {
      if (!bool()) return 'ERR value';
      s[k] = asBool();
    } else if (k === 'ringoff') {
      if (!int(0, RING_COUNT - 1)) return 'ERR value';
      s.ringoff = String(Number(value));
    } else if (k === 'ringmode') {
      if (!['status', 'signal', 'player', 'off'].includes(value.toLowerCase())) return 'ERR value';
      s.ringmode = value.toLowerCase();
    } else if (k === 'outmode') {
      if (!['auto', 'usb', 'ble'].includes(value.toLowerCase())) return 'ERR value';
      s.outmode = value.toLowerCase();
    } else if (k === 'blemode') {
      if (!['generic', 'sinput'].includes(value.toLowerCase())) return 'ERR value';
      s.blemode = value.toLowerCase();
      reboot = true;
    } else if (k === 'dzinner' || k === 'dzouter') {
      if (!int(0, 500)) return 'ERR value';
      s[k] = String(Number(value));
    } else if (k === 'dzmode') {
      if (!['radial', 'axial'].includes(value.toLowerCase())) return 'ERR value';
      s.dzmode = value.toLowerCase();
    } else if (k === 'curve') {
      if (!int(0, 100)) return 'ERR value';
      s.curve = String(Number(value));
    } else if (k === 'nusdefault') {
      if (!int(0, 2)) return 'ERR value';
      s.nusdefault = String(Number(value));
    } else if (k === 'dbgdefault' || k === 'nus') {
      if (!bool()) return 'ERR value';
      s[k] = asBool();
      reboot = true;
    } else if (k === 'blename') {
      if (!value || value.length > 29 || value.includes('"')) return 'ERR value';
      s.blename = value;
      reboot = true;
    } else if (k === 'pinctrl' || k === 'pinadmin') {
      if (value === '-') s[k] = 'unset';
      else if (/^[A-Za-z0-9]{4,16}$/.test(value)) s[k] = 'set';
      else return 'ERR value';
    } else return 'ERR key';
    this.dirty = true;
    return reboot ? 'OK reboot' : 'OK';
  }

  calLine() {
    const c = this.cal;
    const s = this.settings;
    const axis = (a) => `${a.min}/${a.centre}/${a.max}`;
    let line =
      `CAL valid=${c.valid ? 1 : 0} x=${axis(c.x)} y=${axis(c.y)} dzinner=${s.dzinner} dzouter=${s.dzouter} ` +
      `dzmode=${s.dzmode} curve=${s.curve} invx=${s.invx} invy=${s.invy} swapxy=${s.swapxy}`;
    if (this.capture) {
      const p = this.capture;
      line += ` capture=range seen_x=${p.x0}/${p.x1} seen_y=${p.y0}/${p.y1}`;
    } else line += ' capture=idle';
    return line;
  }

  calCommand(args) {
    const sub = (args[0] || '').toUpperCase();
    if (sub === 'CENTRE') {
      const r = this.rawStick();
      this.cal.x.centre = r.x;
      this.cal.y.centre = r.y;
      this.cal.valid = true;
      this.dirty = true;
      return 'OK';
    }
    if (sub === 'RESET') {
      this.cal = { valid: false, x: { min: 0, centre: 2047, max: 4095 }, y: { min: 0, centre: 2047, max: 4095 } };
      this.dirty = true;
      return 'OK';
    }
    if (sub === 'RANGE') {
      const what = (args[1] || '').toUpperCase();
      if (what === 'START') {
        const r = this.rawStick();
        this.capture = { x0: r.x, x1: r.x, y0: r.y, y1: r.y };
        return 'OK';
      }
      if (!this.capture) return 'ERR notactive';
      if (what === 'CANCEL') {
        this.capture = null;
        return 'OK';
      }
      if (what === 'STOP') {
        const p = this.capture;
        // As the firmware: each side of each axis needs some travel.
        const enough = (lo, c, hi) => c - lo >= 100 && hi - c >= 100;
        if (!enough(p.x0, this.cal.x.centre, p.x1) || !enough(p.y0, this.cal.y.centre, p.y1)) return 'ERR range';
        this.capture = null;
        this.cal.x = { min: p.x0, centre: this.cal.x.centre, max: p.x1 };
        this.cal.y = { min: p.y0, centre: this.cal.y.centre, max: p.y1 };
        this.cal.valid = true;
        this.dirty = true;
        return 'OK';
      }
      return 'ERR args';
    }
    if (sub === 'SET' && args.length === 3) {
      const axis = (v) => {
        const [min, centre, max] = v.split('/').map(Number);
        return { min, centre, max };
      };
      this.cal = { valid: true, x: axis(args[1]), y: axis(args[2]) };
      this.dirty = true;
      return 'OK';
    }
    return 'ERR args';
  }

  // Called by the WB's poll: widen the range capture with the stick's travel.
  track() {
    if (!this.capture) return;
    const r = this.rawStick();
    const p = this.capture;
    p.x0 = Math.min(p.x0, r.x);
    p.x1 = Math.max(p.x1, r.x);
    p.y0 = Math.min(p.y0, r.y);
    p.y1 = Math.max(p.y1, r.y);
  }

  // Handle one command line; returns the reply lines.
  hostsLine() {
    const known = [...this.hosts];
    for (const a of [...this.allow, ...this.ban])
      if (!known.some((h) => h.addr === a)) known.push({ addr: a, label: '', paired: false, connected: false });
    const entries = known.map((h) => {
      const flags =
        (h.paired ? 'b' : '') +
          (h.connected ? 'c' : '') +
          (this.allow.includes(h.addr) ? 'a' : '') +
          (this.ban.includes(h.addr) ? 'x' : '') || '-';
      return `${h.addr}/${flags}/${h.connected ? this.rssi() : 'na'}/"${h.label}"`;
    });
    return `HOSTS count=${entries.length}${entries.map((e) => ` ${e}`).join('')}`;
  }

  hostList(c, args) {
    const ADDR = /^[0-9A-Fa-f]{2}(:[0-9A-Fa-f]{2}){5}$/;
    if (args.length !== 1) return 'ERR args';
    const v = args[0].toUpperCase();
    if (c === 'ALLOW') {
      const list = v === '-' ? [] : [...new Set(v.split(','))];
      if (!list.every((a) => ADDR.test(a))) return 'ERR args';
      if (list.length > 4) return 'ERR range';
      this.allow = list;
      return `OK allow=${this.allow.join(',') || '-'}`;
    }
    if (c === 'BAN' && v === '-') this.ban = [];
    else {
      const a = c === 'BAN' && v === 'CURRENT' ? '02:00:00:00:00:01' : v;
      if (!ADDR.test(a)) return 'ERR args';
      if (c === 'UNBAN') this.ban = this.ban.filter((x) => x !== a);
      else if (!this.ban.includes(a)) {
        if (this.ban.length >= 4) return 'ERR range';
        this.ban.push(a);
      }
    }
    return `OK ban=${this.ban.join(',') || '-'}`;
  }

  hostCommand(args, line) {
    const sub = (args[0] || '').toUpperCase();
    const addr = (args[1] || '').toUpperCase();
    if (!/^[0-9A-F]{2}(:[0-9A-F]{2}){5}$/.test(addr)) return 'ERR args';
    let h = this.hosts.find((x) => x.addr === addr);
    if (sub === 'LABEL' && args.length >= 3) {
      const text = line.trim().split(/\s+/).slice(3).join(' ');
      if (text === '-') {
        if (h) h.label = '';
        return 'OK';
      }
      if (text.length > 20 || text.includes('"')) return 'ERR value';
      if (!h) this.hosts.push((h = { addr, label: '', paired: false, connected: false }));
      h.label = text;
      return 'OK';
    }
    if (sub === 'FORGET' && args.length === 2) {
      if (!h) return 'ERR notfound';
      this.hosts = this.hosts.filter((x) => x !== h);
      return 'OK';
    }
    return 'ERR args';
  }

  handle(line) {
    const t = line.trim().split(/\s+/);
    const c = (t[0] || '').toUpperCase();
    const args = t.slice(1);
    this.track();
    this.reports += 3;
    const raw = this.rawStick();
    switch (c) {
      case '':
        return [];
      case 'PING':
        return ['PONG'];
      case 'LEVEL?':
        return ['LEVEL 3'];
      case 'AUTH':
        return ['OK level=3'];
      case 'LOGOUT':
        return ['OK'];
      case 'ID?':
        return [`ID poc-gamepad fw=demo buttons=${BUTTONS} axes=x,y built=Dec 12 2026 12:00:00`];
      case 'NAME?':
        return [`NAME ${this.settings.blename}`];
      case 'LINK?':
        return ['LINK usb=1 ble=1 active=USB'];
      case 'STATS?': {
        const temp = (44 + Math.random() * 2).toFixed(1);
        const heap = 126000 + Math.round(Math.random() * 800);
        return [
          `STATS up=${this.uptime()} reset=poweron temp=${temp} heap=${heap} heap_min=125800 conn=1 reports=${this.reports} rssi=${this.rssi()}`,
        ];
      }
      case 'FW?':
        return [
          'FW version=demo profile=pog/poc chip=esp32s3 slot=1 state=valid trial_ms=0 rollback=0 0=v0.0.1 1=demo',
        ];
      case 'SLOTS?':
        return [
          `SLOTS running=1 boot=1 count=2 0=${SHA0}/valid/arduino-lib-builder/v0.0.1 1=${SHA1}/valid/arduino-lib-builder/demo`,
        ];
      case 'OTA?':
        return ['OTA idle'];
      case 'OTA':
        return ['ERR demo'];
      case 'BOOT':
        return ['ERR demo'];
      case 'SETTINGS?':
        return [this.settingsLine()];
      case 'GET': {
        const k = (args[0] || '').toLowerCase();
        return k in this.settings ? [`VAL ${k} ${this.settings[k]}`] : ['ERR key'];
      }
      case 'SET':
        if (args.length < 2) return ['ERR args'];
        return [this.set(args[0], line.trim().split(/\s+/).slice(2).join(' '))];
      case 'SAVE':
        this.dirty = false;
        return ['OK'];
      case 'DEFAULTS':
        this.settings = { ...DEFAULT_SETTINGS };
        this.dirty = true;
        return ['OK'];
      case 'REBOOT':
      case 'FACTORYRESET':
        return ['ERR demo'];
      case 'STATE?': {
        const st = this.state();
        const hex = st.buttons.toString(16).padStart(2, '0');
        return [`STATE src=${this.serial ? 'serial' : 'gpio'} buttons=0x${hex} x=${st.x} y=${st.y}`];
      }
      case 'DEBUG':
        this.serial = (args[0] || '').toUpperCase() === 'ON';
        return ['OK'];
      case 'PRESS':
      case 'RELEASE': {
        const n = Number(args[0]);
        if (!(n >= 1 && n <= BUTTONS)) return ['ERR range'];
        this.serial = true;
        if (c === 'PRESS') this.buttons |= 1 << (n - 1);
        else this.buttons &= ~(1 << (n - 1));
        return ['OK'];
      }
      case 'AXIS': {
        const v = Number(args[1]);
        const a = (args[0] || '').toLowerCase();
        if (!['x', 'y'].includes(a)) return ['ERR axis'];
        if (!(v >= -32767 && v <= 32767)) return ['ERR range'];
        this.serial = true;
        this.axis[a] = v;
        return ['OK'];
      }
      case 'RESET':
        this.buttons = 0;
        this.axis = { x: 0, y: 0 };
        return ['OK'];
      case 'RAW?': {
        const o = apply(raw.x, raw.y, this.calConfig());
        return [`RAW src=${raw.src} x=${raw.x} y=${raw.y} cx=${o.x} cy=${o.y}`];
      }
      case 'RAW':
        if ((args[0] || '').toUpperCase() === 'OFF') this.inject = null;
        else if (args.length === 2) {
          this.inject = { x: Number(args[0]), y: Number(args[1]) };
          this.serial = false;
        } else return ['ERR args'];
        return ['OK'];
      case 'CAL?':
        return [this.calLine()];
      case 'CAL':
        return [this.calCommand(args)];
      case 'RING?': {
        const s = this.settings;
        const test = this.ringTest.index >= 0 && this.now() < this.ringTest.until ? this.ringTest.index : -1;
        return [`RING on=${s.ring} pin=21 count=${RING_COUNT} offset=${s.ringoff} rev=${s.ringrev} test=${test}`];
      }
      case 'RING': {
        if ((args[0] || '').toUpperCase() === 'OFF') {
          this.ringTest.index = -1;
          return ['OK'];
        }
        if (this.settings.ring !== '1') return ['ERR disabled'];
        const i = Number(args[0]);
        if (!Number.isInteger(i)) return ['ERR args'];
        if (i < 0 || i >= RING_COUNT) return ['ERR range'];
        this.ringTest = { index: i, until: this.now() + 15000 };
        return ['OK'];
      }
      case 'RSSI?': {
        const r = this.rssi();
        return [`RSSI weakest=${r} 02:00:00:00:00:01=${r}`];
      }
      case 'PLED?': {
        const line = `PLED recv=${this.playerNew ? 1 : 0} ${this.player}`;
        this.playerNew = false;
        return [line];
      }
      case 'HOSTS?':
        return [this.hostsLine()];
      case 'BAN?':
        return [`BAN ${this.ban.join(',') || '-'}`];
      case 'IDENT?':
        return [`IDENT stored=0 allow=${this.allow.join(',') || '-'} ban=${this.ban.join(',') || '-'}`];
      case 'ALLOW':
      case 'BAN':
      case 'UNBAN':
        return [this.hostList(c, args)];
      case 'HOST':
        return [this.hostCommand(args, line)];
      case 'RGB?':
        // No SInput host in the demo; the real board answers only in blemode sinput.
        return ['ERR disabled'];
      case 'PLED': {
        const n = Number(args[0]);
        if (!Number.isInteger(n)) return ['ERR args'];
        if (n < 0 || n > 4) return ['ERR range'];
        this.player = n;
        this.playerNew = true;
        return ['OK'];
      }
      case 'TEMP?':
        return [`TEMP ${(44 + Math.random() * 2).toFixed(1)}`];
      default:
        return ['ERR unknown'];
    }
  }
}

// A transport for ConsoleClient, like openSerial(): replies arrive a few
// milliseconds after each command, as from a board.
export function openDemo({ onText, onClose, board = new DemoBoard() }) {
  let open = true;
  setTimeout(() => onText('# POG PoC demo: a simulated board, no hardware\n'), 0);
  return {
    kind: 'demo',
    board,
    async write(text) {
      if (!open) throw new Error('closed');
      for (const line of text.split('\n')) {
        if (!line.trim()) continue;
        const replies = board.handle(line);
        setTimeout(() => open && onText(replies.map((r) => r + '\n').join('')), 5 + Math.random() * 10);
      }
    },
    async close() {
      if (!open) return;
      open = false;
      setTimeout(onClose, 0);
    },
  };
}

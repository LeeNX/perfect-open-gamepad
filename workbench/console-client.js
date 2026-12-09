// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// Line-based client for the Perfect Open Gamepad (POG) console (HIL-style serial protocol).
// Transport-independent: works over Web Serial, Web Bluetooth (NUS) or a test
// double. See docs/command-set.md for the command set.

import { OTA_SERVICE, OTA_DATA, AckQueue } from './ota-client.js';

export const NUS_SERVICE = '6e400001-b5a3-f393-e0a9-e50e24dcca9e';
export const NUS_RX = '6e400002-b5a3-f393-e0a9-e50e24dcca9e'; // we write here
export const NUS_TX = '6e400003-b5a3-f393-e0a9-e50e24dcca9e'; // device notifies here

// Which reply line answers a command. Anything else that arrives while a
// command is pending (boot messages, greetings, logs) is treated as a log.
export function replyMatcher(cmd) {
  const word = cmd.trim().split(/\s+/)[0].toUpperCase();
  const isErr = (l) => l.startsWith('ERR');
  if (word === 'PING') return (l) => l === 'PONG' || isErr(l);
  if (word === 'GET') return (l) => l.startsWith('VAL ') || isErr(l);
  if (word === 'PROTO?') return (l) => l.startsWith('proto ') || isErr(l);
  if (/^OTA\s+SUM\b/i.test(cmd.trim())) return (l) => l.startsWith('SUM ') || isErr(l);
  if (word.endsWith('?')) {
    const name = word.slice(0, -1) + ' ';
    return (l) => l.startsWith(name) || isErr(l);
  }
  return (l) => l === 'OK' || l.startsWith('OK ') || isErr(l);
}

export function isLogLine(line) {
  // "#" = firmware log, "[" = Arduino core log, "E (123) tag:" = ESP-IDF log,
  // ESP-ROM boot text, greetings.
  return (
    line === '' ||
    line.startsWith('#') ||
    line.startsWith('[') ||
    line.startsWith('hello ') ||
    /^[EWIDV] \(\d+\) /.test(line) ||
    /^(ESP-ROM|rst:|configsip|clk_drv|mode:|load:|entry |Build:|SPIWP)/.test(line)
  );
}

// Parse "SETTINGS k=v k=v ... blename="name with spaces"" into an object.
export function parseSettings(line) {
  const out = {};
  const body = line.replace(/^SETTINGS\s+/, '');
  const re = /(\w+)=("([^"]*)"|\S+)/g;
  let m;
  while ((m = re.exec(body))) out[m[1]] = m[3] !== undefined ? m[3] : m[2];
  return out;
}

// Parse "STATE src=gpio buttons=0x05 x=0 y=-127" style lines into an object.
export function parseKeyValues(line) {
  const out = {};
  for (const m of line.matchAll(/(\w+)=(\S+)/g)) out[m[1]] = m[2];
  return out;
}

// "SLOTS running=0 boot=0 count=2 0=<sha256>/<state>/<project>/<version> 1=empty"
export function parseSlots(line) {
  const kv = parseKeyValues(line);
  const slots = [];
  for (let i = 0; i < Number(kv.count || 0); i++) {
    const v = kv[String(i)];
    if (!v || v === 'empty') slots.push({ index: i, empty: true });
    else {
      const [sha, state] = v.split('/');
      slots.push({ index: i, empty: false, sha, state });
    }
  }
  return { running: Number(kv.running), boot: Number(kv.boot), slots };
}

export class ConsoleClient {
  // transport: { write(text): Promise, close(): Promise }; call feed() with
  // incoming text. onLog(line) receives log lines; onClose() on disconnect.
  // timeoutMs: how long a command waits for its reply unless it says otherwise.
  constructor(transport, { onLog = () => {}, onTraffic = () => {}, timeoutMs = 2500 } = {}) {
    this.transport = transport;
    this.timeoutMs = timeoutMs;
    this.onLog = onLog;
    this.onTraffic = onTraffic;
    this.buffer = '';
    this.queue = [];
    this.pending = null;
  }

  feed(text) {
    // NUL bytes are never part of the protocol; older firmware sent one after
    // its Bluetooth greeting, which hid the next reply.
    this.buffer += text.replaceAll('\0', '');
    let i;
    while ((i = this.buffer.indexOf('\n')) >= 0) {
      const line = this.buffer.slice(0, i).replace(/\r$/, '');
      this.buffer = this.buffer.slice(i + 1);
      this.handleLine(line);
    }
  }

  handleLine(line) {
    if (this.pending && !isLogLine(line) && this.pending.match(line)) {
      const p = this.pending;
      this.pending = null;
      clearTimeout(p.timer);
      this.onTraffic('rx', line);
      p.resolve(line);
      this.pump();
      return;
    }
    if (line !== '') this.onLog(line);
  }

  // Send one command and resolve with its reply line. Commands are sent one
  // at a time, in order.
  command(cmd, timeoutMs = this.timeoutMs) {
    return new Promise((resolve, reject) => {
      this.queue.push({ cmd, timeoutMs, resolve, reject, match: replyMatcher(cmd) });
      this.pump();
    });
  }

  pump() {
    if (this.pending || this.queue.length === 0) return;
    const p = this.queue.shift();
    this.pending = p;
    p.timer = setTimeout(() => {
      if (this.pending === p) {
        this.pending = null;
        p.reject(new Error(`timeout: ${p.cmd}`));
        this.pump();
      }
    }, p.timeoutMs);
    this.onTraffic('tx', p.cmd);
    this.transport.write(p.cmd + '\n').catch((err) => {
      if (this.pending === p) {
        clearTimeout(p.timer);
        this.pending = null;
        p.reject(err);
        this.pump();
      }
    });
  }

  failAll(err) {
    const all = this.pending ? [this.pending, ...this.queue] : [...this.queue];
    this.pending = null;
    this.queue = [];
    for (const p of all) {
      clearTimeout(p.timer);
      p.reject(err);
    }
  }

  async close() {
    this.failAll(new Error('closed'));
    await this.transport.close();
  }
}

// --- Browser transports ---------------------------------------------------

// Web Serial: the board's "COM" (CH340) port. Note that opening the port
// resets the board on many hosts; wait for it to boot before sending.
export async function openSerial({ onText, onClose }) {
  const port = await navigator.serial.requestPort();
  await port.open({ baudRate: 115200 });
  try {
    await port.setSignals({ dataTerminalReady: false, requestToSend: false });
  } catch {
    /* optional */
  }
  const encoder = new TextEncoder();
  const decoder = new TextDecoder();
  const reader = port.readable.getReader();
  let open = true;
  (async () => {
    try {
      while (open) {
        const { value, done } = await reader.read();
        if (done) break;
        onText(decoder.decode(value, { stream: true }));
      }
    } catch {
      /* port lost */
    }
    open = false;
    onClose();
  })();
  return {
    kind: 'serial',
    async write(text) {
      const writer = port.writable.getWriter();
      try {
        await writer.write(encoder.encode(text));
      } finally {
        writer.releaseLock();
      }
    },
    async close() {
      open = false;
      try {
        await reader.cancel();
      } catch {
        /* ignore */
      }
      try {
        reader.releaseLock();
      } catch {
        /* ignore */
      }
      try {
        await port.close();
      } catch {
        /* ignore */
      }
    },
  };
}

// Web Bluetooth: the Nordic UART Service console, plus the firmware update
// data service when the board has it. Pass `device` (a previous transport's
// .device) to reconnect without asking the user to choose again.
export async function openBluetooth({ onText, onClose, device: known = null }) {
  const device =
    known ||
    (await navigator.bluetooth.requestDevice({
      filters: [{ services: [NUS_SERVICE] }, { namePrefix: 'POG' }],
      optionalServices: [NUS_SERVICE, OTA_SERVICE],
    }));
  const onDisconnect = () => {
    device.removeEventListener('gattserverdisconnected', onDisconnect);
    onClose();
  };
  device.addEventListener('gattserverdisconnected', onDisconnect);
  const server = await device.gatt.connect();
  const service = await server.getPrimaryService(NUS_SERVICE);
  const rx = await service.getCharacteristic(NUS_RX);
  const tx = await service.getCharacteristic(NUS_TX);
  const decoder = new TextDecoder();
  tx.addEventListener('characteristicvaluechanged', (e) => onText(decoder.decode(e.target.value, { stream: true })));
  await tx.startNotifications();
  const encoder = new TextEncoder();
  let chain = Promise.resolve();

  // Firmware update data path (see ota-client.js), if the firmware has it.
  let dataPath = null;
  try {
    const ota = await (await server.getPrimaryService(OTA_SERVICE)).getCharacteristic(OTA_DATA);
    const acks = new AckQueue();
    ota.addEventListener('characteristicvaluechanged', (e) => acks.push(e.target.value));
    await ota.startNotifications();
    dataPath = {
      write: (bytes) => ota.writeValueWithoutResponse(bytes),
      nextAck: (ms) => acks.next(ms),
      clearAcks: () => acks.clear(),
    };
  } catch {
    /* older firmware: updates use the console instead */
  }

  return {
    kind: 'ble',
    name: device.name,
    device,
    dataPath,
    write(text) {
      // Serialise writes and split into 20-byte chunks (the minimum BLE MTU).
      const bytes = encoder.encode(text);
      chain = chain.then(async () => {
        for (let i = 0; i < bytes.length; i += 20) await rx.writeValueWithResponse(bytes.slice(i, i + 20));
      });
      return chain;
    },
    async close() {
      try {
        await tx.stopNotifications();
      } catch {
        /* ignore */
      }
      if (device.gatt.connected) device.gatt.disconnect();
    },
  };
}

// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// Bluetooth hosts as the board reports them (HOSTS?), for the Hosts card.

// HOSTS count=<n> <addr>/<flags>/<rssi|na>/"<label>" ...
// Flags: b paired, c connected, a on the allow list, x banned; "-" for none.
// Returns null for anything else (e.g. firmware without HOSTS?).
export function parseHosts(reply) {
  const m = /^HOSTS count=(\d+)/.exec(reply || '');
  if (!m) return null;
  const hosts = [];
  const entry = /([0-9A-Fa-f:]{17})\/([bcax-]+)\/(-?\d+|na)\/"([^"]*)"/g;
  for (const e of reply.matchAll(entry)) {
    const flags = e[2];
    hosts.push({
      addr: e[1].toUpperCase(),
      paired: flags.includes('b'),
      connected: flags.includes('c'),
      allowed: flags.includes('a'),
      banned: flags.includes('x'),
      rssi: e[3] === 'na' ? null : Number(e[3]),
      label: e[4],
    });
  }
  return hosts;
}

// What a host's row says about it, in words.
export function hostState(h) {
  const parts = [];
  if (h.connected) parts.push(h.rssi === null ? 'connected' : `connected, ${h.rssi} dBm`);
  if (h.paired) parts.push('paired');
  if (h.allowed) parts.push('allowed');
  if (h.banned) parts.push('banned');
  return parts.join(', ') || 'remembered';
}

// Labels as the firmware takes them: 1-20 printable characters, no '"'.
export function validLabel(s) {
  return s.length >= 1 && s.length <= 20 && /^[\x20-\x7e]+$/.test(s) && !s.includes('"') && s.trim() !== '';
}

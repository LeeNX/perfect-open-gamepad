// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <Arduino.h>

// Bluetooth hosts: which may connect (allow list), which are kept off (ban
// list), labels, and forgetting one host's pairing. The allow and ban lists
// work as the HIL's ALLOW and BAN (docs/command-set.md); both are stored in
// NVS, up to 4 addresses each, by identity address, so a host with changing
// private addresses is matched once it has paired.
//
// - Allow list: only these hosts may connect, through the controller's accept
//   list and an advertising connect filter. Applied only while no host is
//   connected (a list changed with a host connected didn't take, on the HIL);
//   until then advertising stays off and a connected host the list leaves out
//   is disconnected.
// - Ban list: a banned host is disconnected as soon as it connects, and its
//   pairing deleted.
//
// The Bluetooth console (NUS) shares the link: an allow list or ban that
// leaves out the host running the console disconnects the console too.

void hostsBegin();             // after the BLE stack is up: load the lists
void hostsPoll(uint32_t now);  // from loop(): ban and allow checks, apply a changed allow list

// Console commands. Each returns nullptr on success, else an error token for
// "ERR <token>". The *Text functions write a list as the HIL prints it:
// addresses separated by commas, or "-".
const char *hostsAllow(const char *list);  // ALLOW <addr>[,<addr>...] | ALLOW -
const char *hostsBan(const char *arg);     // BAN <addr> | BAN CURRENT | BAN -
const char *hostsUnban(const char *addr);  // UNBAN <addr>
void hostsAllowText(char *out, size_t len);
void hostsBanText(char *out, size_t len);

// HOST LABEL <addr> <text> | HOST LABEL <addr> -   a name for a host, shown
// in HOSTS? and the WB (up to 20 characters, no '"'); kept until removed.
const char *hostsLabel(const char *addr, const char *label);

// HOST FORGET <addr>: disconnect the host if connected, delete its pairing and
// its label. The host has to forget the board too before pairing again.
const char *hostsForget(const char *addr);

// Delete every pairing (CLEARBONDS, FACTORYRESET). The controller won't change
// its address resolving list while advertising, so advertising stops for it.
bool hostsClearBonds();

// HOSTS count=<n> <addr>/<flags>/<rssi|na>/"<label>" ...
// Every host the board knows: paired, connected, on a list or labelled.
// Flags: b paired (bonded), c connected, a on the allow list, x banned; "-"
// for none.
void hostsDescribe(Print &out);

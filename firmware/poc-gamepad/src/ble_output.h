// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "gamepad_state.h"

// BLE HID gamepad output (ESP32-BLE-Gamepad on NimBLE).
void bleOutputBegin();
bool bleOutputConnected();
void bleOutputSend(const GamepadState &state);

// Signal strength of the Bluetooth links, as this board receives each host
// (HCI Read RSSI, from the controller's last packets on the link), in dBm.
// The NUS console (e.g. a WB on a phone) is a link too.
constexpr int kRssiNone = -128;  // no link, or not available

struct BlePeerRssi {
    char addr[18];  // the peer's identity address
    int rssi;       // dBm, or kRssiNone
};

void bleOutputPoll(uint32_t nowMs);                   // reads every link's RSSI twice a second
size_t bleOutputPeers(BlePeerRssi *out, size_t max);  // from the last read
int bleOutputRssi();                                  // first link's, as the HIL's STATS? rssi
int bleOutputWeakestRssi();                           // weakest link, smoothed, for the LED ring

// SInput (blemode sinput): the RGB colour the host last sent, and whether it
// is new since the last call (as the HIL's RGB?). False when not in SInput
// mode. The host's player number goes straight to statusLedSetPlayer().
bool bleOutputSInput();
bool bleOutputHostRgb(uint8_t rgb[3], bool &received);

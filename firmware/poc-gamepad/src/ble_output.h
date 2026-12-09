// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "gamepad_state.h"

// BLE HID gamepad output (ESP32-BLE-Gamepad on NimBLE).
void bleOutputBegin();
bool bleOutputConnected();
void bleOutputSend(const GamepadState &state);

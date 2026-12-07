#pragma once

#include "gamepad_state.h"

// BLE HID gamepad output (ESP32-BLE-Gamepad on NimBLE).
void bleOutputBegin();
bool bleOutputConnected();
void bleOutputSend(const GamepadState &state);

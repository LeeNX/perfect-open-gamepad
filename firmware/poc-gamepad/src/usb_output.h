#pragma once

#include "gamepad_state.h"

// USB HID gamepad output on the ESP32-S3 native USB port ("USB" on the board),
// using the Arduino core's TinyUSB-based USBHIDGamepad.
void usbOutputBegin();
bool usbOutputMounted();
void usbOutputSend(const GamepadState &state);

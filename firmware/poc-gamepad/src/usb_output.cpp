// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "usb_output.h"

#include <Arduino.h>
#include <USB.h>
#include <USBHIDGamepad.h>

namespace {

USBHIDGamepad usbGamepad;
volatile bool mounted = false;

void onUsbEvent(void *, esp_event_base_t base, int32_t id, void *) {
    if (base != ARDUINO_USB_EVENTS) {
        return;
    }
    switch (id) {
        case ARDUINO_USB_STARTED_EVENT:
        case ARDUINO_USB_RESUME_EVENT: mounted = true; break;
        case ARDUINO_USB_STOPPED_EVENT:
        case ARDUINO_USB_SUSPEND_EVENT: mounted = false; break;
        default: break;
    }
}

// USBHIDGamepad axes are -127..127.
int8_t toUsbAxis(int16_t v) { return static_cast<int8_t>(v / 258); }

}  // namespace

void usbOutputBegin() {
    USB.onEvent(onUsbEvent);
    USB.manufacturerName("Perfect Open Gamepad");
    USB.productName("POG PoC");
    usbGamepad.begin();
    USB.begin();
}

bool usbOutputMounted() { return mounted; }

void usbOutputSend(const GamepadState &state) {
    if (!mounted) {
        return;
    }
    // x, y, z, rz, rx, ry, hat, buttons
    usbGamepad.send(toUsbAxis(state.lx), toUsbAxis(state.ly), 0, 0, 0, 0, HAT_CENTER, state.buttons);
}

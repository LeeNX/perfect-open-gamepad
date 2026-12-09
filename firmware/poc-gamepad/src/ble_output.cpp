// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ble_output.h"

#include <BleGamepad.h>

#include "nus_console.h"
#include "settings.h"

namespace {

// Created in bleOutputBegin() so the name can come from settings. With NUS
// compiled in, advertising is held back until nusConsoleBegin() starts it.
BleGamepad *bleGamepad = nullptr;

// The library's axis range is configured as 0..32767 below.
int16_t toBleAxis(int16_t v) { return static_cast<int16_t>((static_cast<int32_t>(v) + 32767) / 2); }

}  // namespace

void bleOutputBegin() {
    BleGamepadConfiguration config;
    config.setAutoReport(false);
    config.setControllerType(CONTROLLER_TYPE_GAMEPAD);
    config.setButtonCount(kButtonCount);
    config.setHatSwitchCount(0);
    // X and Y only: x, y, z, rx, ry, rz, slider1, slider2
    config.setWhichAxes(true, true, false, false, false, false, false, false);
    config.setAxesMin(0);
    config.setAxesMax(32767);
    bleGamepad = new BleGamepad(settings().bleName, "Perfect Open Gamepad", 100, POC_NUS_ENABLED);
    bleGamepad->begin(&config);
}

bool bleOutputConnected() { return bleGamepad && bleGamepad->isConnected(); }

void bleOutputSend(const GamepadState &state) {
    if (!bleOutputConnected()) {
        return;
    }
    for (uint8_t i = 0; i < kButtonCount; ++i) {
        if (state.buttons & (1UL << i)) {
            bleGamepad->press(i + 1);
        } else {
            bleGamepad->release(i + 1);
        }
    }
    bleGamepad->setLeftThumb(toBleAxis(state.lx), toBleAxis(state.ly));
    bleGamepad->sendReport();
}

#include "ble_output.h"

#include <BleGamepad.h>

#include "nus_console.h"

namespace {

// With NUS enabled, hold back advertising until the NUS service has
// registered; nusConsoleBegin() then advertises both together.
BleGamepad bleGamepad("Open Gamepad PoC", "Open Gamepad", 100, POC_NUS_ENABLED);

// The library's axis range is configured as 0..32767 below.
int16_t toBleAxis(int16_t v) {
    return static_cast<int16_t>((static_cast<int32_t>(v) + 32767) / 2);
}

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
    bleGamepad.begin(&config);
}

bool bleOutputConnected() { return bleGamepad.isConnected(); }

void bleOutputSend(const GamepadState &state) {
    if (!bleGamepad.isConnected()) {
        return;
    }
    for (uint8_t i = 0; i < kButtonCount; ++i) {
        if (state.buttons & (1UL << i)) {
            bleGamepad.press(i + 1);
        } else {
            bleGamepad.release(i + 1);
        }
    }
    bleGamepad.setLeftThumb(toBleAxis(state.lx), toBleAxis(state.ly));
    bleGamepad.sendReport();
}

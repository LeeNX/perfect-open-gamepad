#pragma once

#include <stdint.h>

// Logical controller state, independent of how inputs are read or how
// reports are sent. Input backends fill it; BLE and USB outputs consume it.
struct GamepadState {
    uint32_t buttons = 0;  // bit n = button n + 1
    int16_t lx = 0;        // left stick X, -32767..32767, 0 = centre
    int16_t ly = 0;        // left stick Y, -32767..32767, 0 = centre

    bool operator==(const GamepadState &o) const {
        return buttons == o.buttons && lx == o.lx && ly == o.ly;
    }
    bool operator!=(const GamepadState &o) const { return !(*this == o); }
};

constexpr uint8_t kButtonCount = 5;

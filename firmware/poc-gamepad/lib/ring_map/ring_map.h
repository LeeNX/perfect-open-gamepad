// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <stdint.h>

// Where things show on an LED ring, as a clock face. No Arduino dependencies,
// so it can be unit tested on the host (pio test -e native).
//
// "Positions" count clockwise from 12 o'clock, 0..count-1, as the user sees
// them. "Indexes" are the LEDs' places on the ring's data chain (0 = first LED
// after DI). The two differ by the ring's mounting:
//   offset  : the index of the LED at 12 o'clock
//   reverse : the chain runs anticlockwise as seen from the front
namespace ringmap {

struct Layout {
    uint8_t count;
    uint8_t offset;
    bool reverse;
};

// LED index for a clock position. Positions outside 0..count-1 wrap.
int indexFor(const Layout &l, int position);

// Clock position nearest the stick direction (HID axes: X right, Y down), or
// -1 when the stick is within `threshold` of the centre.
int stickPosition(int32_t x, int32_t y, uint8_t count, int32_t threshold);

}  // namespace ringmap

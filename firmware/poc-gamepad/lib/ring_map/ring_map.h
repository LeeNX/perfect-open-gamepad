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

// Signal-strength display: how many LEDs of the arc to light for an RSSI in
// dBm, 1 at kSignalWeakDbm or below up to `count` at kSignalStrongDbm or
// above; 0 when there is no link (rssi <= kSignalNone).
constexpr int kSignalNone = -128;
constexpr int kSignalWeakDbm = -90;
constexpr int kSignalStrongDbm = -40;
int signalLeds(int rssi, uint8_t count);

// Colour band for an RSSI: 0 good (>= -65 dBm), 1 fair (>= -78), 2 weak.
int signalBand(int rssi);

// Player-number display: whether the LED at `position` is lit for player
// `player` (1-4 LEDs at 12, 3, 6 and 9 o'clock; 0 = none lit).
bool playerLit(int position, uint8_t count, uint8_t player);

// Progress display: LEDs of the arc to light for done/total, rounded down so
// the last LED lights only when done >= total; 0 when total is 0.
int progressLeds(uint32_t done, uint32_t total, uint8_t count);

// A "still working" LED running clockwise: its position at time nowMs, one
// step every stepMs.
int runnerPosition(uint32_t nowMs, uint32_t stepMs, uint8_t count);

// One last lap once a job is complete: the runner's position sinceMs after
// it completed, from 0 clockwise, one step every stepMs; -1 once round.
int finalLapPosition(uint32_t sinceMs, uint32_t stepMs, uint8_t count);

}  // namespace ringmap

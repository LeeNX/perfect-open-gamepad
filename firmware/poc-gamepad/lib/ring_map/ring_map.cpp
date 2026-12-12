// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ring_map.h"

#include <math.h>

namespace ringmap {

int indexFor(const Layout &l, int position) {
    if (l.count == 0) return 0;
    int n = l.count;
    int p = ((position % n) + n) % n;
    if (l.reverse) p = (n - p) % n;
    return (p + l.offset) % n;
}

int stickPosition(int32_t x, int32_t y, uint8_t count, int32_t threshold) {
    if (count == 0) return -1;
    int64_t mag2 = static_cast<int64_t>(x) * x + static_cast<int64_t>(y) * y;
    if (mag2 <= static_cast<int64_t>(threshold) * threshold) return -1;
    // HID Y is positive downwards; angle 0 = up, increasing clockwise.
    const double twoPi = 2.0 * M_PI;
    double angle = atan2(static_cast<double>(x), static_cast<double>(-y));
    if (angle < 0) angle += twoPi;
    int p = static_cast<int>(lround(angle / twoPi * count));
    return p % count;
}

int signalLeds(int rssi, uint8_t count) {
    if (count == 0 || rssi <= kSignalNone) return 0;
    if (rssi <= kSignalWeakDbm) return 1;
    if (rssi >= kSignalStrongDbm) return count;
    // Linear in dB between the two ends, rounded to the nearest LED.
    double f = static_cast<double>(rssi - kSignalWeakDbm) / (kSignalStrongDbm - kSignalWeakDbm);
    int n = 1 + static_cast<int>(lround(f * (count - 1)));
    return n < 1 ? 1 : (n > count ? count : n);
}

int signalBand(int rssi) {
    if (rssi >= -65) return 0;
    if (rssi >= -78) return 1;
    return 2;
}

bool playerLit(int position, uint8_t count, uint8_t player) {
    if (count < 4 || player == 0 || count % 4 != 0) return false;
    int quarter = count / 4;
    if (position % quarter != 0) return false;
    return position / quarter < player;
}

int progressLeds(uint32_t done, uint32_t total, uint8_t count) {
    if (total == 0 || count == 0) return 0;
    if (done >= total) return count;
    // Rounded down, so the last LED lights only when it is all there.
    return static_cast<int>(static_cast<uint64_t>(done) * count / total);
}

int finalLapPosition(uint32_t sinceMs, uint32_t stepMs, uint8_t count) {
    if (count == 0 || stepMs == 0) return -1;
    uint32_t step = sinceMs / stepMs;
    return step < count ? static_cast<int>(step) : -1;
}

int runnerPosition(uint32_t nowMs, uint32_t stepMs, uint8_t count) {
    if (count == 0 || stepMs == 0) return 0;
    return static_cast<int>((nowMs / stepMs) % count);
}

}  // namespace ringmap

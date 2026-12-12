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

}  // namespace ringmap

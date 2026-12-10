// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "stick_cal.h"

#include <math.h>

namespace stickcal {

namespace {

float clamp1(float v) { return v > 1.0f ? 1.0f : (v < -1.0f ? -1.0f : v); }

// Map a magnitude 0..1 through the dead zones and curve.
float shape(float m, float inner, float outer, float k) {
    if (m <= inner) return 0.0f;
    float span = 1.0f - inner - outer;
    float s = span > 0.0f ? (m - inner) / span : 1.0f;
    if (s > 1.0f) s = 1.0f;
    return (1.0f - k) * s + k * s * s * s;
}

int16_t toOut(float v) {
    long o = lroundf(clamp1(v) * kOutMax);
    return static_cast<int16_t>(o);
}

}  // namespace

Config defaults(int32_t adcMax) {
    Config c{};
    c.x = {0, adcMax / 2, adcMax};
    c.y = {0, adcMax / 2, adcMax};
    c.innerPermille = 40;  // 4 %
    c.outerPermille = 20;  // last 2 % saturates
    c.mode = DeadzoneMode::Radial;
    c.curve = 0;
    c.swapXY = false;
    c.invertX = false;
    c.invertY = false;
    return c;
}

bool axisValid(const AxisCal &a, int32_t minSpan) {
    return a.min < a.centre && a.centre < a.max && (a.centre - a.min) >= minSpan && (a.max - a.centre) >= minSpan;
}

bool parseAxis(const char *text, AxisCal &out, int32_t adcMax) {
    if (!text) return false;
    int32_t v[3];
    const char *p = text;
    for (int i = 0; i < 3; ++i) {
        if (*p < '0' || *p > '9') return false;
        int32_t n = 0;
        while (*p >= '0' && *p <= '9') {
            n = n * 10 + (*p++ - '0');
            if (n > adcMax) return false;
        }
        v[i] = n;
        if (i < 2 && *p++ != '/') return false;
    }
    if (*p != '\0') return false;
    AxisCal a{v[0], v[1], v[2]};
    if (!axisValid(a)) return false;
    out = a;
    return true;
}

float normalise(int32_t raw, const AxisCal &a) {
    int32_t d = raw - a.centre;
    if (d == 0) return 0.0f;
    int32_t span = d > 0 ? (a.max - a.centre) : (a.centre - a.min);
    if (span <= 0) return 0.0f;
    return clamp1(static_cast<float>(d) / static_cast<float>(span));
}

Output apply(int32_t rawX, int32_t rawY, const Config &cfg) {
    float nx = normalise(rawX, cfg.x);
    float ny = normalise(rawY, cfg.y);
    if (cfg.swapXY) {
        float t = nx;
        nx = ny;
        ny = t;
    }
    if (cfg.invertX) nx = -nx;
    if (cfg.invertY) ny = -ny;
    float inner = (cfg.innerPermille > 500 ? 500 : cfg.innerPermille) / 1000.0f;
    float outer = (cfg.outerPermille > 500 ? 500 : cfg.outerPermille) / 1000.0f;
    float k = (cfg.curve > 100 ? 100 : cfg.curve) / 100.0f;

    if (cfg.mode == DeadzoneMode::Axial) {
        float sx = shape(fabsf(nx), inner, outer, k);
        float sy = shape(fabsf(ny), inner, outer, k);
        return {toOut(nx < 0 ? -sx : sx), toOut(ny < 0 ? -sy : sy)};
    }

    // Radial: shape the distance from centre and keep the direction. The
    // normalised square can exceed 1 on diagonals; shape() saturates it.
    float r = sqrtf(nx * nx + ny * ny);
    if (r <= 0.0f) return {0, 0};
    float scale = shape(r > 1.0f ? 1.0f : r, inner, outer, k) / r;
    float ox = nx * scale;
    float oy = ny * scale;
    // Keep the output inside the unit circle so diagonals don't exceed full scale.
    float len = sqrtf(ox * ox + oy * oy);
    if (len > 1.0f) {
        ox /= len;
        oy /= len;
    }
    return {toOut(ox), toOut(oy)};
}

}  // namespace stickcal

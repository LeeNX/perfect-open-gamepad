// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

// Stick calibration maths: raw ADC readings to calibrated stick output.
//
// Plain C++ with no Arduino dependencies, so it builds for the board and for
// host unit tests (pio test -e native).
//
// Pipeline, per reading:
//   1. Normalise each axis around its calibrated centre to -1..1, using the
//      calibrated min and max separately for each side, so an off-centre or
//      asymmetric stick still reaches full deflection in both directions.
//      Then, if set, swap the axes (the X reading drives the Y output and the
//      other way round), and reverse X and/or Y (after the swap, so they act
//      on the output axes).
//   2. Dead zones, radial (on the stick's distance from centre) or axial
//      (per axis): inside the inner dead zone the output is 0; the outer dead
//      zone saturates the last part of travel to full deflection. The range
//      between them is rescaled to 0..1, so there is no jump at the edge.
//   3. Response curve: expo blend out = (1 - k) * m + k * m^3, k = curve/100.
//   4. Scale to -32767..32767.

#include <stdint.h>

namespace stickcal {

constexpr int32_t kOutMax = 32767;

struct AxisCal {
    int32_t min;     // raw reading at full deflection, negative side
    int32_t centre;  // raw reading at rest
    int32_t max;     // raw reading at full deflection, positive side
};

enum class DeadzoneMode : uint8_t { Radial, Axial };

struct Config {
    AxisCal x;
    AxisCal y;
    uint16_t innerPermille;  // 0..500: inner dead zone, per mille of full deflection
    uint16_t outerPermille;  // 0..500: outer saturation zone, per mille
    DeadzoneMode mode;
    uint8_t curve;  // 0..100: expo amount; 0 = linear
    bool swapXY;    // X reading drives the Y output and Y drives X
    bool invertX;   // reverse the X output
    bool invertY;   // reverse the Y output
};

struct Output {
    int16_t x;
    int16_t y;
};

// Defaults for a 12-bit ADC (0..4095) with no calibration yet.
Config defaults(int32_t adcMax = 4095);

// True if an axis calibration is usable: min < centre < max with enough
// travel on each side to be meaningful.
bool axisValid(const AxisCal &a, int32_t minSpan = 100);

// Parse "<min>/<centre>/<max>" (the CAL? format) into an axis calibration.
// False unless all three are whole numbers in 0..adcMax and the result is
// axisValid(), so a restored calibration is never one capture would refuse.
bool parseAxis(const char *text, AxisCal &out, int32_t adcMax = 4095);

// Normalise one raw reading to -1..1 using an axis calibration.
float normalise(int32_t raw, const AxisCal &a);

// Full pipeline.
Output apply(int32_t rawX, int32_t rawY, const Config &cfg);

}  // namespace stickcal

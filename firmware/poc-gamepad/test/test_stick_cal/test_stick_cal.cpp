// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// Host unit tests for the stick calibration maths: pio test -e native

#include <math.h>
#include <stdlib.h>
#include <unity.h>

#include "stick_cal.h"

using namespace stickcal;

static Config linearNoDeadzone() {
    Config c = defaults();
    c.innerPermille = 0;
    c.outerPermille = 0;
    c.curve = 0;
    return c;
}

void setUp() {}
void tearDown() {}

void test_centre_is_zero() {
    Config c = defaults();
    Output o = apply(c.x.centre, c.y.centre, c);
    TEST_ASSERT_EQUAL_INT16(0, o.x);
    TEST_ASSERT_EQUAL_INT16(0, o.y);
}

void test_full_deflection_each_direction_axial() {
    Config c = linearNoDeadzone();
    c.mode = DeadzoneMode::Axial;
    TEST_ASSERT_EQUAL_INT16(32767, apply(4095, c.y.centre, c).x);
    TEST_ASSERT_EQUAL_INT16(-32767, apply(0, c.y.centre, c).x);
    TEST_ASSERT_EQUAL_INT16(32767, apply(c.x.centre, 4095, c).y);
    TEST_ASSERT_EQUAL_INT16(-32767, apply(c.x.centre, 0, c).y);
}

void test_asymmetric_calibration_reaches_full_scale() {
    // Off-centre stick that only travels 900..3100 with rest at 2200.
    Config c = linearNoDeadzone();
    c.mode = DeadzoneMode::Axial;
    c.x = {900, 2200, 3100};
    TEST_ASSERT_EQUAL_INT16(32767, apply(3100, c.y.centre, c).x);
    TEST_ASSERT_EQUAL_INT16(-32767, apply(900, c.y.centre, c).x);
    // Halfway on each side maps to about half scale despite different spans.
    TEST_ASSERT_INT16_WITHIN(40, 16384, apply(2650, c.y.centre, c).x);
    TEST_ASSERT_INT16_WITHIN(40, -16384, apply(1550, c.y.centre, c).x);
}

void test_beyond_calibrated_range_clamps() {
    Config c = linearNoDeadzone();
    c.mode = DeadzoneMode::Axial;
    c.x = {900, 2200, 3100};
    TEST_ASSERT_EQUAL_INT16(32767, apply(4095, c.y.centre, c).x);
    TEST_ASSERT_EQUAL_INT16(-32767, apply(0, c.y.centre, c).x);
}

void test_inner_deadzone_zeroes_small_movement() {
    Config c = defaults();                                          // 4 % inner
    int32_t small = c.x.centre + (c.x.max - c.x.centre) * 3 / 100;  // 3 %
    Output o = apply(small, c.y.centre, c);
    TEST_ASSERT_EQUAL_INT16(0, o.x);
    TEST_ASSERT_EQUAL_INT16(0, o.y);
}

void test_no_jump_at_deadzone_edge() {
    // Just outside the inner dead zone, output should be small, not a jump.
    Config c = defaults();
    c.outerPermille = 0;
    int32_t justOut = c.x.centre + (c.x.max - c.x.centre) * 5 / 100;  // 5 % vs 4 % dead zone
    Output o = apply(justOut, c.y.centre, c);
    TEST_ASSERT_TRUE(o.x > 0);
    TEST_ASSERT_TRUE(o.x < 32767 / 50);  // under 2 % of full scale
}

void test_outer_deadzone_saturates() {
    Config c = defaults();  // 2 % outer
    int32_t nearlyFull = c.x.centre + (c.x.max - c.x.centre) * 99 / 100;
    TEST_ASSERT_EQUAL_INT16(32767, apply(nearlyFull, c.y.centre, c).x);
}

void test_radial_diagonal_stays_inside_circle() {
    Config c = linearNoDeadzone();
    c.mode = DeadzoneMode::Radial;
    Output o = apply(4095, 4095, c);  // corner of the square gate
    double len = sqrt(static_cast<double>(o.x) * o.x + static_cast<double>(o.y) * o.y);
    TEST_ASSERT_TRUE(len <= 32767.5);
    TEST_ASSERT_INT16_WITHIN(2, o.x, o.y);  // direction preserved (45 degrees)
}

void test_radial_deadzone_uses_distance() {
    // 3 % on each axis is 4.2 % from centre: outside a 4 % radial dead zone,
    // but inside a 4 % axial one.
    Config c = defaults();
    int32_t x = c.x.centre + (c.x.max - c.x.centre) * 3 / 100;
    int32_t y = c.y.centre + (c.y.max - c.y.centre) * 3 / 100;
    c.mode = DeadzoneMode::Radial;
    Output radial = apply(x, y, c);
    TEST_ASSERT_TRUE(radial.x > 0 && radial.y > 0);
    c.mode = DeadzoneMode::Axial;
    Output axial = apply(x, y, c);
    TEST_ASSERT_EQUAL_INT16(0, axial.x);
    TEST_ASSERT_EQUAL_INT16(0, axial.y);
}

void test_curve_softens_middle_keeps_ends() {
    Config c = linearNoDeadzone();
    c.mode = DeadzoneMode::Axial;
    int32_t half = c.x.centre + (c.x.max - c.x.centre) / 2;
    int16_t linear = apply(half, c.y.centre, c).x;
    c.curve = 100;  // pure cubic
    int16_t curved = apply(half, c.y.centre, c).x;
    TEST_ASSERT_TRUE(curved < linear);
    TEST_ASSERT_INT16_WITHIN(60, 32767 / 8, curved);  // 0.5^3 = 0.125
    TEST_ASSERT_EQUAL_INT16(32767, apply(4095, c.y.centre, c).x);
}

void test_output_is_monotonic() {
    Config c = defaults();
    c.curve = 50;
    int16_t prev = -32768;
    for (int32_t raw = 0; raw <= 4095; raw += 7) {
        int16_t v = apply(raw, c.y.centre, c).x;
        TEST_ASSERT_TRUE(v >= prev);
        prev = v;
    }
}

void test_axis_valid() {
    TEST_ASSERT_TRUE(axisValid({0, 2048, 4095}));
    TEST_ASSERT_FALSE(axisValid({2048, 2048, 4095}));  // no negative travel
    TEST_ASSERT_FALSE(axisValid({2000, 2048, 4095}));  // too little negative travel
    TEST_ASSERT_FALSE(axisValid({4095, 2048, 0}));     // reversed
}

void test_parse_axis() {
    stickcal::AxisCal a{};
    TEST_ASSERT_TRUE(stickcal::parseAxis("150/2048/3950", a));
    TEST_ASSERT_EQUAL_INT32(150, a.min);
    TEST_ASSERT_EQUAL_INT32(2048, a.centre);
    TEST_ASSERT_EQUAL_INT32(3950, a.max);
    stickcal::AxisCal untouched{1, 2, 3};
    const char *bad[] = {"",
                         "1/2",
                         "1/2/3/4",
                         "150/2048/3950x",
                         "-1/2048/3950",
                         "150/2048/4096",
                         "150 /2048/3950",
                         "2048/150/3950",
                         "2000/2048/2100",
                         "a/b/c"};
    for (const char *s : bad) {
        TEST_ASSERT_FALSE_MESSAGE(stickcal::parseAxis(s, untouched), s);
        TEST_ASSERT_EQUAL_INT32(1, untouched.min);
    }
    TEST_ASSERT_FALSE(stickcal::parseAxis(nullptr, untouched));
}

void test_invert_reverses_one_axis() {
    Config c = linearNoDeadzone();
    c.mode = DeadzoneMode::Axial;
    c.invertX = true;
    TEST_ASSERT_EQUAL_INT16(-32767, apply(4095, c.y.centre, c).x);
    TEST_ASSERT_EQUAL_INT16(32767, apply(0, c.y.centre, c).x);
    TEST_ASSERT_EQUAL_INT16(32767, apply(c.x.centre, 4095, c).y);  // Y untouched
    c.invertX = false;
    c.invertY = true;
    TEST_ASSERT_EQUAL_INT16(-32767, apply(c.x.centre, 4095, c).y);
    TEST_ASSERT_EQUAL_INT16(32767, apply(4095, c.y.centre, c).x);  // X untouched
    TEST_ASSERT_EQUAL_INT16(0, apply(c.x.centre, c.y.centre, c).y);
}

void test_swap_then_invert() {
    Config c = linearNoDeadzone();
    c.mode = DeadzoneMode::Axial;
    c.swapXY = true;
    // The X reading drives the Y output, and the other way round.
    Output o = apply(4095, c.y.centre, c);
    TEST_ASSERT_EQUAL_INT16(0, o.x);
    TEST_ASSERT_EQUAL_INT16(32767, o.y);
    o = apply(c.x.centre, 0, c);
    TEST_ASSERT_EQUAL_INT16(-32767, o.x);
    TEST_ASSERT_EQUAL_INT16(0, o.y);
    // Inverting acts on the output axis, after the swap.
    c.invertY = true;
    TEST_ASSERT_EQUAL_INT16(-32767, apply(4095, c.y.centre, c).y);
}

void test_swap_uses_each_axis_calibration() {
    // An asymmetric X calibration still reaches full scale when X is routed to Y.
    Config c = linearNoDeadzone();
    c.mode = DeadzoneMode::Axial;
    c.x = {1000, 1500, 3000};
    c.swapXY = true;
    TEST_ASSERT_EQUAL_INT16(-32767, apply(1000, c.y.centre, c).y);
    TEST_ASSERT_EQUAL_INT16(32767, apply(3000, c.y.centre, c).y);
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_centre_is_zero);
    RUN_TEST(test_full_deflection_each_direction_axial);
    RUN_TEST(test_asymmetric_calibration_reaches_full_scale);
    RUN_TEST(test_beyond_calibrated_range_clamps);
    RUN_TEST(test_inner_deadzone_zeroes_small_movement);
    RUN_TEST(test_no_jump_at_deadzone_edge);
    RUN_TEST(test_outer_deadzone_saturates);
    RUN_TEST(test_radial_diagonal_stays_inside_circle);
    RUN_TEST(test_radial_deadzone_uses_distance);
    RUN_TEST(test_curve_softens_middle_keeps_ends);
    RUN_TEST(test_output_is_monotonic);
    RUN_TEST(test_axis_valid);
    RUN_TEST(test_parse_axis);
    RUN_TEST(test_invert_reverses_one_axis);
    RUN_TEST(test_swap_then_invert);
    RUN_TEST(test_swap_uses_each_axis_calibration);
    return UNITY_END();
}

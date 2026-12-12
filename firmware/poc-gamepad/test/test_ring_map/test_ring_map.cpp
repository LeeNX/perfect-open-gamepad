// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// Host unit tests for the LED ring layout maths: pio test -e native

#include <unity.h>

#include "ring_map.h"

using namespace ringmap;

void setUp() {}
void tearDown() {}

void test_no_offset_is_identity() {
    Layout l{12, 0, false};
    for (int p = 0; p < 12; ++p) TEST_ASSERT_EQUAL_INT(p, indexFor(l, p));
}

void test_offset_moves_twelve_oclock() {
    Layout l{12, 5, false};
    TEST_ASSERT_EQUAL_INT(5, indexFor(l, 0));
    TEST_ASSERT_EQUAL_INT(8, indexFor(l, 3));
    TEST_ASSERT_EQUAL_INT(4, indexFor(l, 11));  // wraps
}

void test_reverse_runs_anticlockwise() {
    Layout l{12, 0, true};
    TEST_ASSERT_EQUAL_INT(0, indexFor(l, 0));
    TEST_ASSERT_EQUAL_INT(9, indexFor(l, 3));  // 3 o'clock is 3 LEDs back along the chain
    TEST_ASSERT_EQUAL_INT(1, indexFor(l, 11));
}

void test_reverse_with_offset() {
    Layout l{12, 5, true};
    TEST_ASSERT_EQUAL_INT(5, indexFor(l, 0));
    TEST_ASSERT_EQUAL_INT(2, indexFor(l, 3));
    TEST_ASSERT_EQUAL_INT(6, indexFor(l, 11));
}

void test_positions_wrap() {
    Layout l{12, 0, false};
    TEST_ASSERT_EQUAL_INT(0, indexFor(l, 12));
    TEST_ASSERT_EQUAL_INT(11, indexFor(l, -1));
}

void test_each_position_is_one_led() {
    for (int rev = 0; rev < 2; ++rev) {
        for (uint8_t off = 0; off < 12; ++off) {
            Layout l{12, off, rev == 1};
            bool seen[12] = {};
            for (int p = 0; p < 12; ++p) seen[indexFor(l, p)] = true;
            for (bool s : seen) TEST_ASSERT_TRUE(s);
        }
    }
}

void test_stick_directions() {
    const int32_t full = 32767;
    TEST_ASSERT_EQUAL_INT(0, stickPosition(0, -full, 12, 8000));     // up
    TEST_ASSERT_EQUAL_INT(3, stickPosition(full, 0, 12, 8000));      // right
    TEST_ASSERT_EQUAL_INT(6, stickPosition(0, full, 12, 8000));      // down
    TEST_ASSERT_EQUAL_INT(9, stickPosition(-full, 0, 12, 8000));     // left
    TEST_ASSERT_EQUAL_INT(0, stickPosition(-100, -full, 12, 8000));  // just left of up
}

void test_stick_at_rest_shows_nothing() {
    TEST_ASSERT_EQUAL_INT(-1, stickPosition(0, 0, 12, 8000));
    TEST_ASSERT_EQUAL_INT(-1, stickPosition(5000, 5000, 12, 8000));
    TEST_ASSERT_EQUAL_INT(-1, stickPosition(32767, 0, 0, 8000));
}

int main(int, char **) {
    UNITY_BEGIN();
    RUN_TEST(test_no_offset_is_identity);
    RUN_TEST(test_offset_moves_twelve_oclock);
    RUN_TEST(test_reverse_runs_anticlockwise);
    RUN_TEST(test_reverse_with_offset);
    RUN_TEST(test_positions_wrap);
    RUN_TEST(test_each_position_is_one_led);
    RUN_TEST(test_stick_directions);
    RUN_TEST(test_stick_at_rest_shows_nothing);
    return UNITY_END();
}

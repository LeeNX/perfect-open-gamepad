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

void test_signal_leds() {
    TEST_ASSERT_EQUAL_INT(0, signalLeds(kSignalNone, 12));
    TEST_ASSERT_EQUAL_INT(1, signalLeds(-100, 12));
    TEST_ASSERT_EQUAL_INT(1, signalLeds(-90, 12));
    TEST_ASSERT_EQUAL_INT(12, signalLeds(-40, 12));
    TEST_ASSERT_EQUAL_INT(12, signalLeds(-20, 12));
    TEST_ASSERT_EQUAL_INT(7, signalLeds(-65, 12));  // half way: 1 + 5.5 rounded
    for (int r = -95; r < -35; ++r) TEST_ASSERT_TRUE(signalLeds(r, 12) <= signalLeds(r + 1, 12));
}

void test_signal_band() {
    TEST_ASSERT_EQUAL_INT(0, signalBand(-50));
    TEST_ASSERT_EQUAL_INT(0, signalBand(-65));
    TEST_ASSERT_EQUAL_INT(1, signalBand(-70));
    TEST_ASSERT_EQUAL_INT(2, signalBand(-85));
}

void test_player_positions() {
    // Player 2 on a 12-LED ring: 12 and 3 o'clock.
    TEST_ASSERT_TRUE(playerLit(0, 12, 2));
    TEST_ASSERT_TRUE(playerLit(3, 12, 2));
    TEST_ASSERT_FALSE(playerLit(6, 12, 2));
    TEST_ASSERT_FALSE(playerLit(1, 12, 2));
    // Player 4: all four quarters; none: nothing.
    int lit = 0;
    for (int p = 0; p < 12; ++p) lit += playerLit(p, 12, 4);
    TEST_ASSERT_EQUAL_INT(4, lit);
    for (int p = 0; p < 12; ++p) TEST_ASSERT_FALSE(playerLit(p, 12, 0));
}

void test_progress_leds() {
    TEST_ASSERT_EQUAL_INT(0, progressLeds(0, 735520, 12));
    TEST_ASSERT_EQUAL_INT(0, progressLeds(735520 / 12 - 1, 735520, 12));  // a whole twelfth first
    TEST_ASSERT_EQUAL_INT(1, progressLeds(735520 / 12 + 1, 735520, 12));
    TEST_ASSERT_EQUAL_INT(6, progressLeds(735520 / 2, 735520, 12));
    TEST_ASSERT_EQUAL_INT(11, progressLeds(735519, 735520, 12));  // the last LED waits for the last byte
    TEST_ASSERT_EQUAL_INT(12, progressLeds(735520, 735520, 12));
    TEST_ASSERT_EQUAL_INT(0, progressLeds(10, 0, 12));
}

void test_final_lap_goes_round_once() {
    TEST_ASSERT_EQUAL_INT(0, finalLapPosition(0, 80, 12));
    TEST_ASSERT_EQUAL_INT(5, finalLapPosition(5 * 80 + 10, 80, 12));
    TEST_ASSERT_EQUAL_INT(11, finalLapPosition(12 * 80 - 1, 80, 12));
    TEST_ASSERT_EQUAL_INT(-1, finalLapPosition(12 * 80, 80, 12));
    TEST_ASSERT_EQUAL_INT(-1, finalLapPosition(100000, 80, 12));
    TEST_ASSERT_EQUAL_INT(-1, finalLapPosition(0, 0, 12));
}

void test_runner_moves_and_wraps() {
    TEST_ASSERT_EQUAL_INT(0, runnerPosition(0, 80, 12));
    TEST_ASSERT_EQUAL_INT(1, runnerPosition(80, 80, 12));
    TEST_ASSERT_EQUAL_INT(0, runnerPosition(80 * 12, 80, 12));
    TEST_ASSERT_EQUAL_INT(0, runnerPosition(1000, 0, 12));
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
    RUN_TEST(test_signal_leds);
    RUN_TEST(test_signal_band);
    RUN_TEST(test_player_positions);
    RUN_TEST(test_progress_leds);
    RUN_TEST(test_runner_moves_and_wraps);
    RUN_TEST(test_final_lap_goes_round_once);
    return UNITY_END();
}

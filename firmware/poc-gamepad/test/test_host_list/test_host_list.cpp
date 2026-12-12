// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// Host unit tests for the allow and ban lists and host labels: pio test -e native

#include <string.h>
#include <unity.h>

#include "host_list.h"

using namespace hostlist;

void setUp() {}
void tearDown() {}

void test_valid_addresses() {
    TEST_ASSERT_TRUE(validAddr("C8:89:F3:D9:22:16"));
    TEST_ASSERT_TRUE(validAddr("c8:89:f3:d9:22:16"));
    TEST_ASSERT_FALSE(validAddr("C8:89:F3:D9:22"));
    TEST_ASSERT_FALSE(validAddr("C8-89-F3-D9-22-16"));
    TEST_ASSERT_FALSE(validAddr("G8:89:F3:D9:22:16"));
    TEST_ASSERT_FALSE(validAddr("C8:89:F3:D9:22:16:"));
    TEST_ASSERT_FALSE(validAddr(""));
    TEST_ASSERT_FALSE(validAddr(nullptr));
}

void test_compare_ignores_case() {
    TEST_ASSERT_TRUE(sameAddr("c8:89:f3:d9:22:16", "C8:89:F3:D9:22:16"));
    TEST_ASSERT_FALSE(sameAddr("c8:89:f3:d9:22:16", "C8:89:F3:D9:22:17"));
}

void test_parse_list() {
    List l;
    TEST_ASSERT_TRUE(parseList("c8:89:f3:d9:22:16,34:94:54:35:1D:F6", l) == ParseResult::Ok);
    TEST_ASSERT_EQUAL(2, l.count);
    TEST_ASSERT_EQUAL_STRING("C8:89:F3:D9:22:16", l.addr[0]);  // kept upper case
    char text[80];
    format(l, text, sizeof text);
    TEST_ASSERT_EQUAL_STRING("C8:89:F3:D9:22:16,34:94:54:35:1D:F6", text);

    TEST_ASSERT_TRUE(parseList("-", l) == ParseResult::Ok);
    TEST_ASSERT_EQUAL(0, l.count);
    format(l, text, sizeof text);
    TEST_ASSERT_EQUAL_STRING("-", text);
}

void test_parse_list_rejects_bad_input_and_keeps_the_old_list() {
    List l;
    parseList("C8:89:F3:D9:22:16", l);
    TEST_ASSERT_TRUE(parseList("C8:89:F3:D9:22:16,", l) == ParseResult::BadArgs);  // empty last address
    TEST_ASSERT_TRUE(parseList("C8:89:F3:D9:22", l) == ParseResult::BadArgs);
    TEST_ASSERT_TRUE(parseList("01:00:00:00:00:01,01:00:00:00:00:02,01:00:00:00:00:03,01:00:00:00:00:04,"
                               "01:00:00:00:00:05",
                               l) == ParseResult::TooMany);
    TEST_ASSERT_EQUAL(1, l.count);
    TEST_ASSERT_EQUAL_STRING("C8:89:F3:D9:22:16", l.addr[0]);
}

void test_parse_list_drops_repeats() {
    List l;
    TEST_ASSERT_TRUE(parseList("C8:89:F3:D9:22:16,c8:89:f3:d9:22:16", l) == ParseResult::Ok);
    TEST_ASSERT_EQUAL(1, l.count);
}

void test_add_and_remove() {
    List l;
    TEST_ASSERT_TRUE(add(l, "01:00:00:00:00:01"));
    TEST_ASSERT_TRUE(add(l, "01:00:00:00:00:01"));  // already there
    TEST_ASSERT_EQUAL(1, l.count);
    add(l, "01:00:00:00:00:02");
    add(l, "01:00:00:00:00:03");
    add(l, "01:00:00:00:00:04");
    TEST_ASSERT_FALSE(add(l, "01:00:00:00:00:05"));  // full
    TEST_ASSERT_TRUE(remove(l, "01:00:00:00:00:02"));
    TEST_ASSERT_FALSE(remove(l, "01:00:00:00:00:02"));
    TEST_ASSERT_EQUAL(3, l.count);
    TEST_ASSERT_EQUAL_STRING("01:00:00:00:00:03", l.addr[1]);  // order kept
    TEST_ASSERT_TRUE(contains(l, "01:00:00:00:00:04"));
}

void test_labels() {
    TEST_ASSERT_TRUE(validLabel("Mac"));
    TEST_ASSERT_TRUE(validLabel("Living room PC"));
    TEST_ASSERT_TRUE(validLabel("12345678901234567890"));
    TEST_ASSERT_FALSE(validLabel("123456789012345678901"));  // too long
    TEST_ASSERT_FALSE(validLabel(""));
    TEST_ASSERT_FALSE(validLabel("   "));
    TEST_ASSERT_FALSE(validLabel("say \"hi\""));
    TEST_ASSERT_FALSE(validLabel("tab\there"));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_valid_addresses);
    RUN_TEST(test_compare_ignores_case);
    RUN_TEST(test_parse_list);
    RUN_TEST(test_parse_list_rejects_bad_input_and_keeps_the_old_list);
    RUN_TEST(test_parse_list_drops_repeats);
    RUN_TEST(test_add_and_remove);
    RUN_TEST(test_labels);
    return UNITY_END();
}

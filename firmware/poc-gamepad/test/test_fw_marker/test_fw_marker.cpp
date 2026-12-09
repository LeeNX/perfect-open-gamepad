// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include <string.h>
#include <unity.h>

#include <string>
#include <vector>

#include "fw_marker.h"

using fwmarker::Marker;
using fwmarker::Scanner;

void setUp() {}
void tearDown() {}

namespace {

// An image-like buffer: filler, then the given text with its NUL, then filler.
std::vector<uint8_t> image(const std::string &text, size_t before = 1000, size_t after = 1000) {
    std::vector<uint8_t> v(before, 0xA5);
    v.insert(v.end(), text.begin(), text.end());
    v.push_back(0);
    v.insert(v.end(), after, 0x5A);
    return v;
}

void feedInPieces(Scanner &s, const std::vector<uint8_t> &v, size_t piece) {
    for (size_t i = 0; i < v.size(); i += piece) s.feed(v.data() + i, v.size() - i < piece ? v.size() - i : piece);
}

}  // namespace

void test_parse_body() {
    Marker m;
    const char *b = "pog/poc:esp32s3:v0.1-3-gabc1234";
    TEST_ASSERT_TRUE(fwmarker::parseBody(b, strlen(b) + 1, m));
    TEST_ASSERT_EQUAL_STRING("pog/poc", m.profile);
    TEST_ASSERT_EQUAL_STRING("esp32s3", m.chip);
    TEST_ASSERT_EQUAL_STRING("v0.1-3-gabc1234", m.version);
}

void test_parse_rejects_bad_bodies() {
    Marker m;
    const char *bad[] = {"", "a:b", "a::c", ":b:c", "a:b:", "a:b:c:d", "a b:c:d", "a:b:c\x01"};
    for (const char *b : bad) TEST_ASSERT_FALSE_MESSAGE(fwmarker::parseBody(b, strlen(b) + 1, m), b);
    std::string longField(fwmarker::kFieldMax + 1, 'x');
    std::string b = "p:" + longField + ":v";
    TEST_ASSERT_FALSE(fwmarker::parseBody(b.c_str(), b.size() + 1, m));
}

void test_finds_marker_in_one_piece() {
    Scanner s;
    auto v = image("POGFW1:pog/poc:esp32s3:abc1234");
    s.feed(v.data(), v.size());
    TEST_ASSERT_TRUE(s.found());
    TEST_ASSERT_EQUAL_STRING("abc1234", s.marker().version);
}

void test_finds_marker_split_across_pieces() {
    auto v = image("POGFW1:pog/poc:esp32s3:abc1234", 997, 50);
    for (size_t piece : {1u, 3u, 7u, 64u, 384u, 1001u}) {
        Scanner s;
        feedInPieces(s, v, piece);
        TEST_ASSERT_TRUE_MESSAGE(s.found(), std::to_string(piece).c_str());
        TEST_ASSERT_EQUAL_STRING("pog/poc", s.marker().profile);
    }
}

void test_skips_bare_prefix_constant() {
    // The scanner's own prefix constant is in every image, followed by NUL.
    std::vector<uint8_t> v = image("POGFW1:", 100, 10);
    auto m = image("POGFW1:pog/poc:esp32s3:v2", 10, 10);
    v.insert(v.end(), m.begin(), m.end());
    Scanner s;
    feedInPieces(s, v, 16);
    TEST_ASSERT_TRUE(s.found());
    TEST_ASSERT_EQUAL_STRING("v2", s.marker().version);
}

void test_no_marker() {
    Scanner s;
    auto v = image("not a marker", 5000, 5000);
    feedInPieces(s, v, 384);
    TEST_ASSERT_FALSE(s.found());
}

void test_first_valid_marker_wins_and_reset() {
    auto a = image("POGFW1:p:c:first", 10, 10);
    auto b = image("POGFW1:p:c:second", 10, 10);
    a.insert(a.end(), b.begin(), b.end());
    Scanner s;
    s.feed(a.data(), a.size());
    TEST_ASSERT_EQUAL_STRING("first", s.marker().version);
    s.reset();
    TEST_ASSERT_FALSE(s.found());
    s.feed(b.data(), b.size());
    TEST_ASSERT_EQUAL_STRING("second", s.marker().version);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_parse_body);
    RUN_TEST(test_parse_rejects_bad_bodies);
    RUN_TEST(test_finds_marker_in_one_piece);
    RUN_TEST(test_finds_marker_split_across_pieces);
    RUN_TEST(test_skips_bare_prefix_constant);
    RUN_TEST(test_no_marker);
    RUN_TEST(test_first_valid_marker_wins_and_reset);
    return UNITY_END();
}

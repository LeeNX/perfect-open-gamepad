// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <stddef.h>
#include <stdint.h>

// Firmware identity marker: a string embedded in every firmware image,
//
//   POGFW1:<profile>:<chip>:<version>
//
// e.g. "POGFW1:pog/poc:esp32s3:v0.1-3-gabc1234". The update code
// looks for it in an incoming image and refuses an image without a marker for
// this profile and chip. ESP-IDF's own app description can't do this job: in an
// Arduino build it names the Arduino core, the same for every sketch.
//
// No Arduino dependencies, so it is unit-tested on the host (test/test_fw_marker).

namespace fwmarker {

constexpr char kPrefix[] = "POGFW1:";
constexpr size_t kPrefixLen = sizeof kPrefix - 1;
constexpr size_t kFieldMax = 40;  // longest profile, chip or version
constexpr size_t kBodyMax = 3 * kFieldMax + 2;

struct Marker {
    char profile[kFieldMax + 1];
    char chip[kFieldMax + 1];
    char version[kFieldMax + 1];
};

// Parse the part after the prefix ("<profile>:<chip>:<version>", NUL or
// length-terminated). False unless all three fields are non-empty, printable
// and no longer than kFieldMax.
bool parseBody(const char *body, size_t len, Marker &out);

// Finds the first valid marker in data fed in arbitrary pieces, including a
// marker split across pieces. Prefix matches that don't parse (such as the
// prefix constant itself) are skipped.
class Scanner {
public:
    void reset();
    void feed(const uint8_t *data, size_t len);
    bool found() const { return found_; }
    const Marker &marker() const { return marker_; }

private:
    static constexpr size_t kKeep = kPrefixLen + kBodyMax;  // bytes kept between pieces
    void scan(const uint8_t *buf, size_t len, bool final);
    uint8_t tail_[kKeep] = {};
    size_t tailLen_ = 0;
    bool found_ = false;
    Marker marker_ = {};
};

}  // namespace fwmarker

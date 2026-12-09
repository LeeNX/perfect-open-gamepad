// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "fw_marker.h"

#include <string.h>

namespace fwmarker {

namespace {

bool fieldOk(const char *s, size_t n) {
    if (n == 0 || n > kFieldMax) return false;
    for (size_t i = 0; i < n; ++i) {
        unsigned char ch = static_cast<unsigned char>(s[i]);
        if (ch < 0x21 || ch > 0x7e) return false;
    }
    return true;
}

void copyField(char *dst, const char *src, size_t n) {
    memcpy(dst, src, n);
    dst[n] = '\0';
}

}  // namespace

bool parseBody(const char *body, size_t len, Marker &out) {
    size_t end = 0;
    while (end < len && body[end]) ++end;
    const char *c1 = static_cast<const char *>(memchr(body, ':', end));
    if (!c1) return false;
    const char *c2 = static_cast<const char *>(memchr(c1 + 1, ':', end - (c1 + 1 - body)));
    if (!c2) return false;
    size_t n0 = c1 - body;
    size_t n1 = c2 - (c1 + 1);
    size_t n2 = end - (c2 + 1 - body);
    if (!fieldOk(body, n0) || !fieldOk(c1 + 1, n1) || !fieldOk(c2 + 1, n2)) return false;
    if (memchr(c2 + 1, ':', n2)) return false;
    copyField(out.profile, body, n0);
    copyField(out.chip, c1 + 1, n1);
    copyField(out.version, c2 + 1, n2);
    return true;
}

void Scanner::reset() {
    tailLen_ = 0;
    found_ = false;
    marker_ = {};
}

void Scanner::scan(const uint8_t *buf, size_t len, bool final) {
    for (size_t i = 0; !found_ && i + kPrefixLen <= len; ++i) {
        if (memcmp(buf + i, kPrefix, kPrefixLen) != 0) continue;
        const char *body = reinterpret_cast<const char *>(buf + i + kPrefixLen);
        size_t avail = len - i - kPrefixLen;
        size_t limit = avail < kBodyMax + 1 ? avail : kBodyMax + 1;
        // Wait for more data unless the body's terminator is already here.
        if (!memchr(body, '\0', limit) && avail <= kBodyMax && !final) return;
        Marker m;
        if (parseBody(body, limit, m)) {
            marker_ = m;
            found_ = true;
        }
    }
}

void Scanner::feed(const uint8_t *data, size_t len) {
    if (found_ || len == 0) return;
    // Scan the kept tail plus the new piece, then keep the last kKeep bytes.
    uint8_t window[kKeep + 512];
    while (len > 0 && !found_) {
        size_t take = len < 512 ? len : 512;
        memcpy(window, tail_, tailLen_);
        memcpy(window + tailLen_, data, take);
        size_t total = tailLen_ + take;
        scan(window, total, false);
        size_t keep = total < kKeep ? total : kKeep;
        memcpy(tail_, window + total - keep, keep);
        tailLen_ = keep;
        data += take;
        len -= take;
    }
}

}  // namespace fwmarker

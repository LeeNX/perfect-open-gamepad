// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "host_list.h"

#include <ctype.h>
#include <string.h>

namespace hostlist {

bool validAddr(const char *s) {
    if (!s || strlen(s) != kAddrLen) return false;
    for (size_t i = 0; i < kAddrLen; ++i) {
        bool colon = i % 3 == 2;
        if (colon ? s[i] != ':' : !isxdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    return true;
}

void normalise(const char *src, char *dst) {
    size_t i = 0;
    for (; i < kAddrLen && src[i]; ++i) dst[i] = static_cast<char>(toupper(static_cast<unsigned char>(src[i])));
    dst[i] = '\0';
}

bool sameAddr(const char *a, const char *b) {
    for (size_t i = 0;; ++i) {
        if (toupper(static_cast<unsigned char>(a[i])) != toupper(static_cast<unsigned char>(b[i]))) return false;
        if (!a[i]) return true;
    }
}

bool contains(const List &l, const char *addr) {
    for (size_t i = 0; i < l.count; ++i)
        if (sameAddr(l.addr[i], addr)) return true;
    return false;
}

ParseResult parseList(const char *text, List &out) {
    List l;
    if (!text || !*text || !strcmp(text, "-")) {
        out = l;
        return ParseResult::Ok;
    }
    const char *p = text;
    for (;;) {
        const char *comma = strchr(p, ',');
        size_t len = comma ? static_cast<size_t>(comma - p) : strlen(p);
        if (len != kAddrLen) return ParseResult::BadArgs;
        Addr a;
        memcpy(a, p, kAddrLen);
        a[kAddrLen] = '\0';
        if (!validAddr(a)) return ParseResult::BadArgs;
        if (!contains(l, a)) {
            if (l.count >= kListMax) return ParseResult::TooMany;
            normalise(a, l.addr[l.count++]);
        }
        if (!comma) break;
        p = comma + 1;
    }
    out = l;
    return ParseResult::Ok;
}

void format(const List &l, char *out, size_t outLen) {
    if (!outLen) return;
    out[0] = '\0';
    if (l.count == 0) {
        strncpy(out, "-", outLen - 1);
        out[outLen - 1] = '\0';
        return;
    }
    size_t used = 0;
    for (size_t i = 0; i < l.count; ++i) {
        size_t need = kAddrLen + (i ? 1 : 0);
        if (used + need + 1 > outLen) break;
        if (i) out[used++] = ',';
        memcpy(out + used, l.addr[i], kAddrLen);
        used += kAddrLen;
        out[used] = '\0';
    }
}

bool add(List &l, const char *addr) {
    if (contains(l, addr)) return true;
    if (l.count >= kListMax) return false;
    normalise(addr, l.addr[l.count++]);
    return true;
}

bool remove(List &l, const char *addr) {
    for (size_t i = 0; i < l.count; ++i) {
        if (!sameAddr(l.addr[i], addr)) continue;
        for (size_t k = i + 1; k < l.count; ++k) memcpy(l.addr[k - 1], l.addr[k], sizeof(Addr));
        --l.count;
        return true;
    }
    return false;
}

bool validLabel(const char *s) {
    size_t len = s ? strlen(s) : 0;
    if (len == 0 || len > kLabelMax) return false;
    bool visible = false;
    for (size_t i = 0; i < len; ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x20 || c > 0x7e || c == '"') return false;
        if (c != ' ') visible = true;
    }
    return visible;
}

}  // namespace hostlist

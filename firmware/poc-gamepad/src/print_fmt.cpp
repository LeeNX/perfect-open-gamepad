// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "print_fmt.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

size_t printTo(Print &out, const char *fmt, ...) {
    char small[128];
    va_list args;
    va_start(args, fmt);
    va_list copy;
    va_copy(copy, args);
    int len = vsnprintf(small, sizeof small, fmt, copy);
    va_end(copy);
    size_t written = 0;
    if (len < 0) {
        written = 0;
    } else if (static_cast<size_t>(len) < sizeof small) {
        written = out.write(reinterpret_cast<const uint8_t *>(small), len);
    } else {
        // Long lines (SETTINGS?, SLOTS?) don't fit on the stack buffer.
        char *big = static_cast<char *>(malloc(len + 1));
        if (big) {
            vsnprintf(big, len + 1, fmt, args);
            written = out.write(reinterpret_cast<const uint8_t *>(big), len);
            free(big);
        }
    }
    va_end(args);
    return written;
}

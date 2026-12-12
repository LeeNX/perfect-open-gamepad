// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <Print.h>

// printf to any Print (Serial, a console channel), like Print::printf, but
// with the compiler's format checking: Print::printf has no format attribute,
// so a missing or wrong argument compiled silently and crashed on the board
// (SETTINGS? did, once). With -Werror=format (platformio.ini) a mismatch here
// fails the build. Use this instead of ->printf / .printf.
size_t printTo(Print &out, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

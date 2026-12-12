// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <stddef.h>

// Bluetooth host addresses and labels, for the allow and ban lists and the
// hosts list (src/hosts.h). No Arduino dependencies, so it can be unit tested
// on the host (pio test -e native).
//
// Addresses are written "AA:BB:CC:DD:EE:FF" and compared without regard to
// case. Lists are kept upper case, as the HIL's ALLOW and BAN print them.

namespace hostlist {

constexpr size_t kAddrLen = 17;   // "AA:BB:CC:DD:EE:FF"
constexpr size_t kListMax = 4;    // addresses in the allow list, and in the ban list (as the HIL)
constexpr size_t kLabelMax = 20;  // characters in a host's label

using Addr = char[kAddrLen + 1];

// Whether s is six two-digit hex bytes separated by colons.
bool validAddr(const char *s);

// Copies an address in upper case. dst holds kAddrLen + 1.
void normalise(const char *src, char *dst);

bool sameAddr(const char *a, const char *b);

struct List {
    Addr addr[kListMax] = {};
    size_t count = 0;
};

bool contains(const List &l, const char *addr);

enum class ParseResult { Ok, BadArgs, TooMany };

// "-" or "" for none, else up to kListMax addresses separated by commas, as
// the HIL's ALLOW takes them. out is unchanged unless the result is Ok.
ParseResult parseList(const char *text, List &out);

// The list as text: addresses separated by commas, or "-" when empty.
void format(const List &l, char *out, size_t outLen);

// Adds (if not there) or removes an address. add returns false when the list
// is full; remove returns false when it wasn't there.
bool add(List &l, const char *addr);
bool remove(List &l, const char *addr);

// A label is 1..kLabelMax printable ASCII characters, without '"' (labels are
// shown quoted), and not just spaces.
bool validLabel(const char *s);

}  // namespace hostlist

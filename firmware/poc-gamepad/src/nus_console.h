// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

// BLE serial console over the Nordic UART Service (NUS), using
// NuS-NimBLE-Serial (https://github.com/afpineda/NuS-NimBLE-Serial, CC BY 4.0).
//
// It carries the same commands as the "COM" debug console, so the gamepad can
// be monitored and driven wirelessly, e.g. when running from a power bank.
// Connect with any BLE UART terminal (nRF Connect, "Serial Bluetooth
// Terminal", etc.). On subscribe, the device sends "hello <profile-id> <version>"
// (see debug_console.h), following ESP32-BLE-Gamepad's NuS wire contract.
//
// Enabled with POC_NUS_ENABLED=1 (the default). It must be started after the
// BLE gamepad, which then holds back advertising until NUS has registered.

#ifndef POC_NUS_ENABLED
#define POC_NUS_ENABLED 1
#endif

// enabled = the "nus" setting. When false (or POC_NUS_ENABLED=0), only the
// gamepad is advertised.
void nusConsoleBegin(bool enabled);
void nusConsolePoll();

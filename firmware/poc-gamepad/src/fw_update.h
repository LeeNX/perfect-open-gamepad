// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <Arduino.h>

// Firmware identity, updates over the console, and the trial that decides
// whether a new firmware is kept. See docs/firmware-updates.md.
//
// Updates: the image is written into the OTA slot that isn't running, checked
// (size, SHA-256, a valid ESP32-S3 app, and this firmware's identity marker),
// then selected for the next boot. The running firmware is untouched until the
// new one has passed its trial.
//
// Trial: a newly installed (or newly selected, BOOT) firmware starts "pending".
// It is kept once it has run for kTrialMs with the loop watchdog on. If it
// crashes, hangs (watchdog) or restarts before then, the bootloader returns to
// the previous slot by itself; the old firmware then reports "rollback" in FW?.
// While a firmware is on trial, updates are refused: the other slot holds the
// fallback and must not be overwritten.

#define POC_PROFILE_ID "pog/poc"
#define POC_CHIP "esp32s3"

constexpr uint32_t kTrialMs = 15000;
constexpr size_t kOtaChunkMax = 384;  // decoded bytes per OTA DATA line (512 base64 characters)

const char *fwVersion();

void fwBegin();             // at the end of setup(): trial, rollback detection, version record
void fwPoll(uint32_t now);  // from loop(): trial timer, abandoned-update timeout

// FW version=<v> profile=<p> chip=<c> slot=<n> state=<s> trial_ms=<n> rollback=0|1 <i>=<version>|unknown ...
void fwDescribe(Print &out);

// Console commands. Each returns nullptr on success, else an error token for "ERR <token>".
// overBluetooth: sent over the Bluetooth console (NUS) rather than the COM
// serial port, which the LED ring shows in blue rather than green.
const char *otaBegin(uint32_t size, const char *sha256Hex, bool overBluetooth);  // OTA BEGIN <size> <sha256>
const char *otaData(uint32_t offset, const char *b64, uint32_t &next);           // OTA DATA <offset> <base64>
// Binary data at offset (the Bluetooth data path, ota_ble.h); same rules as OTA DATA.
const char *otaWrite(uint32_t offset, const uint8_t *buf, size_t n, uint32_t &next);
bool otaReceiving();
uint32_t otaPosition();   // bytes received so far
uint32_t otaTotal();      // size of the update being received
bool otaOverBluetooth();  // whether it came over Bluetooth (otaBegin)

// For the LED ring: whether this firmware is on trial (and for how much
// longer), and the last update event with when it happened (millis()).
enum class FwEvent : uint8_t { None, Ready, Failed, Kept, RolledBack };
bool fwOnTrial();
uint32_t fwTrialLeftMs(uint32_t now);
FwEvent fwLastEvent(uint32_t &atMs);
// OTA SUM <offset> <length>: SHA-256 of received data as written to flash, to
// check a transfer (or find where it went wrong) before OTA END.
const char *otaSum(uint32_t offset, uint32_t len, uint8_t out[32]);
const char *otaEnd(int &slot);  // OTA END: on success, slot boots next
void otaAbort();                // OTA ABORT
void otaDescribe(Print &out);   // OTA idle | OTA receiving <received>/<size> | OTA ready slot=<n> (no newline)

// BOOT <n> [WIPE], also recorded so a failed switch is reported as a rollback.
const char *fwBootSlot(int idx, bool wipe);

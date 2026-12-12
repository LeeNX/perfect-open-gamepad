// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <Arduino.h>

#include "stick_cal.h"

// Persistent device settings, stored in NVS (ESP32 Preferences).
//
// Settings are changed in memory with settingsSet() and take effect
// immediately where possible; settingsSave() makes them persist across
// reboots. Some settings only take effect after a reboot (settingsSet()
// returns SetResult::OkReboot for those). Build flags such as POC_BOARD_LED_PIN provide the
// defaults.

enum class OutputMode : uint8_t { Auto, Usb, Ble };

// What the gamepad looks like over Bluetooth. Generic: the library's HID
// gamepad. SInput: the SInput layout and IDs (2E8A:10C6) that SDL3 and Steam
// recognise, with the host's player number and RGB. Takes a restart, and the
// host must forget the board and pair again (the descriptor changes).
enum class BleMode : uint8_t { Generic, SInput };

// What the LED ring shows (see status_led.h).
enum class RingMode : uint8_t { Status, Signal, Player, Off };

constexpr size_t kBleNameMax = 29;
constexpr size_t kPinMin = 4;
constexpr size_t kPinMax = 16;

#ifndef POC_RING_COUNT
#define POC_RING_COUNT 12
#endif

// Console access levels (see debug_console.h).
constexpr uint8_t kLevelNone = 0;
constexpr uint8_t kLevelRead = 1;
constexpr uint8_t kLevelControl = 2;
constexpr uint8_t kLevelAdmin = 3;

struct Settings {
    uint8_t ledPin;
    uint8_t ledBright;
    bool ringOn;      // LED ring fitted and shown
    uint8_t ringOff;  // ring LED index at 12 o'clock
    bool ringRev;     // ring's chain runs anticlockwise
    RingMode ringMode;
    OutputMode outMode;
    BleMode bleMode;
    stickcal::Config stick;  // calibration, dead zones and curve
    bool calValid;           // stick calibration captured (else centre is taken at boot)
    bool debugDefault;
    bool nusEnabled;
    char bleName[kBleNameMax + 1];
    uint8_t nusDefault;          // level for new NUS sessions, 0..2
    char pinCtrl[kPinMax + 1];   // empty = control level not reachable by AUTH
    char pinAdmin[kPinMax + 1];  // empty = admin level not reachable by AUTH
};

enum class SetResult : uint8_t { Ok, OkReboot, BadKey, BadValue, Reserved };

const Settings &settings();

void settingsLoad();      // load from NVS, falling back to defaults
bool settingsSave();      // write all settings to NVS
void settingsDefaults();  // reset in memory (call settingsSave() to persist)
bool settingsDirty();     // changed since the last load or save

// Text interface for the console. Keys are case-insensitive.
SetResult settingsSet(const char *key, const char *value);
bool settingsGet(const char *key, char *out, size_t outLen);
void settingsPrintAll(Print &out);  // one line: SETTINGS k=v ... blename="..."

// Level granted by a PIN: kLevelAdmin, kLevelControl, or kLevelNone if it
// matches neither (or the PIN is unset). PINs are never printed.
uint8_t settingsCheckPin(const char *pin);

// Stick calibration (set by the CAL commands; SAVE to persist).
void settingsSetCalibration(const stickcal::AxisCal &x, const stickcal::AxisCal &y);
void settingsResetCalibration();
// Boot-time centre guess when no calibration is stored: sets the centres
// without marking the calibration valid or the settings dirty.
void settingsSetBootCentre(int32_t x, int32_t y);

#pragma once

#include <Arduino.h>

// Persistent device settings, stored in NVS (ESP32 Preferences).
//
// Settings are changed in memory with settingsSet() and take effect
// immediately where possible; settingsSave() makes them persist across
// reboots. Some settings only take effect after a reboot (see kSettingInfo
// in settings.cpp). Build flags such as POC_BOARD_LED_PIN provide the
// defaults.

enum class OutputMode : uint8_t { Auto, Usb, Ble };

constexpr size_t kBleNameMax = 29;

struct Settings {
    uint8_t ledPin;
    uint8_t ledBright;
    OutputMode outMode;
    uint16_t deadzone;
    bool debugDefault;
    bool nusEnabled;
    char bleName[kBleNameMax + 1];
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

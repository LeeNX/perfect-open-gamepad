// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "settings.h"

#include "board.h"

#include <Preferences.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "print_fmt.h"
#include "status_led.h"

#ifndef POC_LED_BRIGHTNESS
#define POC_LED_BRIGHTNESS 32
#endif
#ifndef POC_DEBUG_DEFAULT
#define POC_DEBUG_DEFAULT 0
#endif
#ifndef POC_NUS_ENABLED
#define POC_NUS_ENABLED 1
#endif
#ifndef POC_RING_ENABLED
#define POC_RING_ENABLED 0
#endif
#ifndef POC_RING_OFFSET
#define POC_RING_OFFSET 0
#endif

namespace {

constexpr const char *kNamespace = "pog";
// Bump when the stored layout changes incompatibly; stored settings with a
// different version are ignored and defaults are used.
constexpr uint8_t kSchemaVersion = 1;

Settings current;
bool dirty = false;

Settings makeDefaults() {
    Settings s{};
    s.ledPin = POC_BOARD_LED_PIN;
    s.ledBright = POC_LED_BRIGHTNESS;
    s.ringOn = POC_RING_ENABLED;
    s.ringOff = POC_RING_OFFSET % POC_RING_COUNT;
    s.ringRev = false;
    s.ringMode = RingMode::Status;
    s.outMode = OutputMode::Auto;
    s.bleMode = BleMode::Generic;
    s.stick = stickcal::defaults();
    s.calValid = false;
    s.debugDefault = POC_DEBUG_DEFAULT;
    s.nusEnabled = POC_NUS_ENABLED;
    strlcpy(s.bleName, "POG PoC", sizeof s.bleName);
    s.nusDefault = kLevelRead;
    s.pinCtrl[0] = '\0';
    s.pinAdmin[0] = '\0';
    return s;
}

const char *bleModeName(BleMode m) { return m == BleMode::SInput ? "sinput" : "generic"; }

const char *outModeName(OutputMode m) {
    switch (m) {
        case OutputMode::Usb: return "usb";
        case OutputMode::Ble: return "ble";
        default: return "auto";
    }
}

bool parseLong(const char *s, long &out) {
    if (!s || !*s) return false;
    char *end = nullptr;
    out = strtol(s, &end, 10);
    return *end == '\0';
}

bool parseBool(const char *s, bool &out) {
    if (!strcasecmp(s, "1") || !strcasecmp(s, "on") || !strcasecmp(s, "true")) {
        out = true;
        return true;
    }
    if (!strcasecmp(s, "0") || !strcasecmp(s, "off") || !strcasecmp(s, "false")) {
        out = false;
        return true;
    }
    return false;
}

const char *ringModeName(RingMode m) {
    switch (m) {
        case RingMode::Signal: return "signal";
        case RingMode::Player: return "player";
        case RingMode::Off: return "off";
        default: return "status";
    }
}

const char *dzModeName(stickcal::DeadzoneMode m) { return m == stickcal::DeadzoneMode::Axial ? "axial" : "radial"; }

bool reservedPin(long pin) {
    return POC_RESERVED_PIN(pin) || pin > POC_HIGHEST_PIN;  // per board: board.h
}

void applyLive() {
    if (statusLedBoardPin() != current.ledPin) statusLedSetBoardPin(current.ledPin);
    statusLedSetBrightness(current.ledBright);
    statusLedSetRing(current.ringOn, current.ringOff, current.ringRev);
    statusLedSetRingMode(current.ringMode);
}

}  // namespace

const Settings &settings() { return current; }

void settingsLoad() {
    current = makeDefaults();
    Preferences p;
    if (p.begin(kNamespace, true)) {
        if (p.getUChar("schema", 0) == kSchemaVersion) {
            current.ledPin = p.getUChar("ledpin", current.ledPin);
            current.ledBright = p.getUChar("ledbright", current.ledBright);
            current.ringOn = p.getBool("ring", current.ringOn);
            current.ringOff = p.getUChar("ringoff", current.ringOff);
            current.ringRev = p.getBool("ringrev", current.ringRev);
            current.ringMode = static_cast<RingMode>(p.getUChar("ringmode", static_cast<uint8_t>(current.ringMode)));
            current.outMode = static_cast<OutputMode>(p.getUChar("outmode", static_cast<uint8_t>(current.outMode)));
            current.bleMode = static_cast<BleMode>(p.getUChar("blemode", static_cast<uint8_t>(current.bleMode)));
            current.stick.innerPermille = p.getUShort("dzinner", current.stick.innerPermille);
            current.stick.outerPermille = p.getUShort("dzouter", current.stick.outerPermille);
            current.stick.mode =
                static_cast<stickcal::DeadzoneMode>(p.getUChar("dzmode", static_cast<uint8_t>(current.stick.mode)));
            current.stick.curve = p.getUChar("curve", current.stick.curve);
            current.stick.swapXY = p.getBool("swapxy", false);
            current.stick.invertX = p.getBool("invx", false);
            current.stick.invertY = p.getBool("invy", false);
            current.calValid = p.getBool("calok", false);
            if (current.calValid) {
                stickcal::AxisCal &x = current.stick.x;
                stickcal::AxisCal &y = current.stick.y;
                x = {p.getInt("cxmin", x.min), p.getInt("cxmid", x.centre), p.getInt("cxmax", x.max)};
                y = {p.getInt("cymin", y.min), p.getInt("cymid", y.centre), p.getInt("cymax", y.max)};
            }
            current.debugDefault = p.getBool("dbgdefault", current.debugDefault);
            current.nusEnabled = p.getBool("nus", current.nusEnabled);
            if (p.isKey("blename")) p.getString("blename", current.bleName, sizeof current.bleName);
            current.nusDefault = p.getUChar("nusdefault", current.nusDefault);
            // isKey() first: the core logs an error for a missing string key.
            if (p.isKey("pinctrl")) p.getString("pinctrl", current.pinCtrl, sizeof current.pinCtrl);
            if (p.isKey("pinadmin")) p.getString("pinadmin", current.pinAdmin, sizeof current.pinAdmin);
        }
        p.end();
    }
    // Guard against bad stored values.
    if (reservedPin(current.ledPin) || current.ledPin > POC_HIGHEST_PIN) current.ledPin = POC_BOARD_LED_PIN;
    if (current.ledBright == 0) current.ledBright = POC_LED_BRIGHTNESS;
    if (current.ringOff >= POC_RING_COUNT) current.ringOff = 0;
    if (static_cast<uint8_t>(current.ringMode) > static_cast<uint8_t>(RingMode::Off))
        current.ringMode = RingMode::Status;
    if (static_cast<uint8_t>(current.outMode) > static_cast<uint8_t>(OutputMode::Ble) ||
        (!POC_USB_HID && current.outMode == OutputMode::Usb))
        current.outMode = OutputMode::Auto;
    if (static_cast<uint8_t>(current.bleMode) > static_cast<uint8_t>(BleMode::SInput))
        current.bleMode = BleMode::Generic;
    if (current.nusDefault > kLevelControl) current.nusDefault = kLevelRead;
    if (current.stick.innerPermille > 500) current.stick.innerPermille = 500;
    if (current.stick.outerPermille > 500) current.stick.outerPermille = 500;
    if (static_cast<uint8_t>(current.stick.mode) > 1) current.stick.mode = stickcal::DeadzoneMode::Radial;
    if (current.stick.curve > 100) current.stick.curve = 0;
    if (current.calValid && !(stickcal::axisValid(current.stick.x) && stickcal::axisValid(current.stick.y))) {
        current.calValid = false;
        current.stick.x = stickcal::defaults().x;
        current.stick.y = stickcal::defaults().y;
    }
    if (current.bleName[0] == '\0') strlcpy(current.bleName, "POG PoC", sizeof current.bleName);
    dirty = false;
}

bool settingsSave() {
    Preferences p;
    if (!p.begin(kNamespace, false)) return false;
    bool ok =
        p.putUChar("schema", kSchemaVersion) && p.putUChar("ledpin", current.ledPin) &&
        p.putUChar("ledbright", current.ledBright) && p.putUChar("outmode", static_cast<uint8_t>(current.outMode)) &&
        p.putUChar("blemode", static_cast<uint8_t>(current.bleMode)) && p.putBool("ring", current.ringOn) &&
        p.putUChar("ringoff", current.ringOff) && p.putBool("ringrev", current.ringRev) &&
        p.putUChar("ringmode", static_cast<uint8_t>(current.ringMode)) &&
        p.putUShort("dzinner", current.stick.innerPermille) && p.putUShort("dzouter", current.stick.outerPermille) &&
        p.putUChar("dzmode", static_cast<uint8_t>(current.stick.mode)) && p.putUChar("curve", current.stick.curve) &&
        p.putBool("swapxy", current.stick.swapXY) && p.putBool("invx", current.stick.invertX) &&
        p.putBool("invy", current.stick.invertY) && p.putBool("calok", current.calValid) &&
        p.putInt("cxmin", current.stick.x.min) && p.putInt("cxmid", current.stick.x.centre) &&
        p.putInt("cxmax", current.stick.x.max) && p.putInt("cymin", current.stick.y.min) &&
        p.putInt("cymid", current.stick.y.centre) && p.putInt("cymax", current.stick.y.max) &&
        p.putBool("dbgdefault", current.debugDefault) && p.putBool("nus", current.nusEnabled) &&
        p.putString("blename", current.bleName) && p.putUChar("nusdefault", current.nusDefault) &&
        // putString returns 0 for "", so check the empty case separately.
        (current.pinCtrl[0] ? p.putString("pinctrl", current.pinCtrl) > 0 : (p.remove("pinctrl"), true)) &&
        (current.pinAdmin[0] ? p.putString("pinadmin", current.pinAdmin) > 0 : (p.remove("pinadmin"), true));
    if (p.isKey("deadzone")) p.remove("deadzone");  // replaced by dzinner/dzouter
    p.end();
    if (ok) dirty = false;
    return ok;
}

void settingsDefaults() {
    current = makeDefaults();
    applyLive();
    dirty = true;
}

bool settingsDirty() { return dirty; }

SetResult settingsSet(const char *key, const char *value) {
    if (!key || !value) return SetResult::BadValue;
    long n;
    bool b;

    if (!strcasecmp(key, "ledpin")) {
        if (!parseLong(value, n) || n < 0 || n > 48) return SetResult::BadValue;
        if (reservedPin(n)) return SetResult::Reserved;
        current.ledPin = static_cast<uint8_t>(n);
    } else if (!strcasecmp(key, "ledbright")) {
        if (!parseLong(value, n) || n < 1 || n > 255) return SetResult::BadValue;
        current.ledBright = static_cast<uint8_t>(n);
    } else if (!strcasecmp(key, "ring") || !strcasecmp(key, "ringrev")) {
        if (!parseBool(value, b)) return SetResult::BadValue;
        if (!strcasecmp(key, "ring"))
            current.ringOn = b;
        else
            current.ringRev = b;
    } else if (!strcasecmp(key, "ringmode")) {
        if (!strcasecmp(value, "status"))
            current.ringMode = RingMode::Status;
        else if (!strcasecmp(value, "signal"))
            current.ringMode = RingMode::Signal;
        else if (!strcasecmp(value, "player"))
            current.ringMode = RingMode::Player;
        else if (!strcasecmp(value, "off"))
            current.ringMode = RingMode::Off;
        else
            return SetResult::BadValue;
    } else if (!strcasecmp(key, "ringoff")) {
        if (!parseLong(value, n) || n < 0 || n >= POC_RING_COUNT) return SetResult::BadValue;
        current.ringOff = static_cast<uint8_t>(n);
    } else if (!strcasecmp(key, "outmode")) {
        // "usb" only where the board has USB HID (board.h).
        if (!strcasecmp(value, "auto"))
            current.outMode = OutputMode::Auto;
        else if (POC_USB_HID && !strcasecmp(value, "usb"))
            current.outMode = OutputMode::Usb;
        else if (!strcasecmp(value, "ble"))
            current.outMode = OutputMode::Ble;
        else
            return SetResult::BadValue;
    } else if (!strcasecmp(key, "blemode")) {
        if (!strcasecmp(value, "generic"))
            current.bleMode = BleMode::Generic;
        else if (!strcasecmp(value, "sinput"))
            current.bleMode = BleMode::SInput;
        else
            return SetResult::BadValue;
        dirty = true;
        return SetResult::OkReboot;
    } else if (!strcasecmp(key, "dzinner") || !strcasecmp(key, "dzouter")) {
        if (!parseLong(value, n) || n < 0 || n > 500) return SetResult::BadValue;
        if (!strcasecmp(key, "dzinner"))
            current.stick.innerPermille = static_cast<uint16_t>(n);
        else
            current.stick.outerPermille = static_cast<uint16_t>(n);
    } else if (!strcasecmp(key, "dzmode")) {
        if (!strcasecmp(value, "radial"))
            current.stick.mode = stickcal::DeadzoneMode::Radial;
        else if (!strcasecmp(value, "axial"))
            current.stick.mode = stickcal::DeadzoneMode::Axial;
        else
            return SetResult::BadValue;
    } else if (!strcasecmp(key, "curve")) {
        if (!parseLong(value, n) || n < 0 || n > 100) return SetResult::BadValue;
        current.stick.curve = static_cast<uint8_t>(n);
    } else if (!strcasecmp(key, "invx") || !strcasecmp(key, "invy") || !strcasecmp(key, "swapxy")) {
        if (!parseBool(value, b)) return SetResult::BadValue;
        if (!strcasecmp(key, "invx"))
            current.stick.invertX = b;
        else if (!strcasecmp(key, "invy"))
            current.stick.invertY = b;
        else
            current.stick.swapXY = b;
    } else if (!strcasecmp(key, "dbgdefault")) {
        if (!parseBool(value, b)) return SetResult::BadValue;
        current.debugDefault = b;
        dirty = true;
        return SetResult::OkReboot;
    } else if (!strcasecmp(key, "nus")) {
        if (!parseBool(value, b)) return SetResult::BadValue;
        current.nusEnabled = b;
        dirty = true;
        return SetResult::OkReboot;
    } else if (!strcasecmp(key, "blename")) {
        size_t len = strlen(value);
        if (len == 0 || len > kBleNameMax) return SetResult::BadValue;
        for (size_t i = 0; i < len; ++i) {
            if (value[i] < 0x20 || value[i] > 0x7e || value[i] == '"') return SetResult::BadValue;
        }
        strlcpy(current.bleName, value, sizeof current.bleName);
        dirty = true;
        return SetResult::OkReboot;
    } else if (!strcasecmp(key, "nusdefault")) {
        // Admin is never granted without a PIN.
        if (!parseLong(value, n) || n < kLevelNone || n > kLevelControl) return SetResult::BadValue;
        current.nusDefault = static_cast<uint8_t>(n);
    } else if (!strcasecmp(key, "pinctrl") || !strcasecmp(key, "pinadmin")) {
        char *dest = !strcasecmp(key, "pinctrl") ? current.pinCtrl : current.pinAdmin;
        if (!strcmp(value, "-")) {
            dest[0] = '\0';  // clear
        } else {
            size_t len = strlen(value);
            if (len < kPinMin || len > kPinMax) return SetResult::BadValue;
            for (size_t i = 0; i < len; ++i) {
                if (!isalnum(static_cast<unsigned char>(value[i]))) return SetResult::BadValue;
            }
            strlcpy(dest, value, kPinMax + 1);
        }
    } else {
        return SetResult::BadKey;
    }
    dirty = true;
    applyLive();
    return SetResult::Ok;
}

bool settingsGet(const char *key, char *out, size_t outLen) {
    if (!strcasecmp(key, "ledpin"))
        snprintf(out, outLen, "%u", current.ledPin);
    else if (!strcasecmp(key, "ledbright"))
        snprintf(out, outLen, "%u", current.ledBright);
    else if (!strcasecmp(key, "ring"))
        snprintf(out, outLen, "%d", current.ringOn);
    else if (!strcasecmp(key, "ringoff"))
        snprintf(out, outLen, "%u", current.ringOff);
    else if (!strcasecmp(key, "ringrev"))
        snprintf(out, outLen, "%d", current.ringRev);
    else if (!strcasecmp(key, "ringmode"))
        snprintf(out, outLen, "%s", ringModeName(current.ringMode));
    else if (!strcasecmp(key, "outmode"))
        snprintf(out, outLen, "%s", outModeName(current.outMode));
    else if (!strcasecmp(key, "blemode"))
        snprintf(out, outLen, "%s", bleModeName(current.bleMode));
    else if (!strcasecmp(key, "dzinner"))
        snprintf(out, outLen, "%u", current.stick.innerPermille);
    else if (!strcasecmp(key, "dzouter"))
        snprintf(out, outLen, "%u", current.stick.outerPermille);
    else if (!strcasecmp(key, "dzmode"))
        snprintf(out, outLen, "%s", dzModeName(current.stick.mode));
    else if (!strcasecmp(key, "curve"))
        snprintf(out, outLen, "%u", current.stick.curve);
    else if (!strcasecmp(key, "invx"))
        snprintf(out, outLen, "%d", current.stick.invertX);
    else if (!strcasecmp(key, "invy"))
        snprintf(out, outLen, "%d", current.stick.invertY);
    else if (!strcasecmp(key, "swapxy"))
        snprintf(out, outLen, "%d", current.stick.swapXY);
    else if (!strcasecmp(key, "dbgdefault"))
        snprintf(out, outLen, "%d", current.debugDefault);
    else if (!strcasecmp(key, "nus"))
        snprintf(out, outLen, "%d", current.nusEnabled);
    else if (!strcasecmp(key, "blename"))
        snprintf(out, outLen, "%s", current.bleName);
    else if (!strcasecmp(key, "nusdefault"))
        snprintf(out, outLen, "%u", current.nusDefault);
    else if (!strcasecmp(key, "pinctrl"))
        snprintf(out, outLen, "%s", current.pinCtrl[0] ? "set" : "unset");
    else if (!strcasecmp(key, "pinadmin"))
        snprintf(out, outLen, "%s", current.pinAdmin[0] ? "set" : "unset");
    else
        return false;
    return true;
}

void settingsPrintAll(Print &out) {
    printTo(
        out,
        "SETTINGS ledpin=%u ledbright=%u ring=%d ringoff=%u ringrev=%d ringmode=%s outmode=%s blemode=%s dzinner=%u "
        "dzouter=%u "
        "dzmode=%s "
        "curve=%u "
        "invx=%d invy=%d swapxy=%d dbgdefault=%d nus=%d nusdefault=%u pinctrl=%s pinadmin=%s dirty=%d blename=\"%s\"\n",
        current.ledPin, current.ledBright, current.ringOn, current.ringOff, current.ringRev,
        ringModeName(current.ringMode), outModeName(current.outMode), bleModeName(current.bleMode),
        current.stick.innerPermille, current.stick.outerPermille, dzModeName(current.stick.mode), current.stick.curve,
        current.stick.invertX, current.stick.invertY, current.stick.swapXY, current.debugDefault, current.nusEnabled,
        current.nusDefault, current.pinCtrl[0] ? "set" : "unset", current.pinAdmin[0] ? "set" : "unset", dirty,
        current.bleName);
}

uint8_t settingsCheckPin(const char *pin) {
    if (!pin || !*pin) return kLevelNone;
    if (current.pinAdmin[0] && !strcmp(pin, current.pinAdmin)) return kLevelAdmin;
    if (current.pinCtrl[0] && !strcmp(pin, current.pinCtrl)) return kLevelControl;
    return kLevelNone;
}

void settingsSetCalibration(const stickcal::AxisCal &x, const stickcal::AxisCal &y) {
    current.stick.x = x;
    current.stick.y = y;
    current.calValid = true;
    dirty = true;
}

void settingsResetCalibration() {
    current.stick.x = stickcal::defaults().x;
    current.stick.y = stickcal::defaults().y;
    current.calValid = false;
    dirty = true;
}

void settingsSetBootCentre(int32_t x, int32_t y) {
    stickcal::AxisCal cx = stickcal::defaults().x;
    stickcal::AxisCal cy = stickcal::defaults().y;
    cx.centre = x;
    cy.centre = y;
    if (stickcal::axisValid(cx) && stickcal::axisValid(cy)) {
        current.stick.x = cx;
        current.stick.y = cy;
    }
}

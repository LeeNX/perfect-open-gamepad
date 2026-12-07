#include "settings.h"

#include <Preferences.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "status_led.h"

#ifndef POC_BOARD_LED_PIN
#define POC_BOARD_LED_PIN 48
#endif
#ifndef POC_LED_BRIGHTNESS
#define POC_LED_BRIGHTNESS 32
#endif
#ifndef POC_DEBUG_DEFAULT
#define POC_DEBUG_DEFAULT 0
#endif
#ifndef POC_NUS_ENABLED
#define POC_NUS_ENABLED 1
#endif
#ifndef POC_STICK_DEADZONE
#define POC_STICK_DEADZONE 80
#endif

namespace {

constexpr const char *kNamespace = "ogpad";
// Bump when the stored layout changes incompatibly; stored settings with a
// different version are ignored and defaults are used.
constexpr uint8_t kSchemaVersion = 1;

Settings current;
bool dirty = false;

Settings makeDefaults() {
    Settings s{};
    s.ledPin = POC_BOARD_LED_PIN;
    s.ledBright = POC_LED_BRIGHTNESS;
    s.outMode = OutputMode::Auto;
    s.deadzone = POC_STICK_DEADZONE;
    s.debugDefault = POC_DEBUG_DEFAULT;
    s.nusEnabled = POC_NUS_ENABLED;
    strlcpy(s.bleName, "Open Gamepad PoC", sizeof s.bleName);
    s.nusDefault = kLevelRead;
    s.pinCtrl[0] = '\0';
    s.pinAdmin[0] = '\0';
    return s;
}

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
    if (!strcasecmp(s, "1") || !strcasecmp(s, "on") || !strcasecmp(s, "true")) { out = true; return true; }
    if (!strcasecmp(s, "0") || !strcasecmp(s, "off") || !strcasecmp(s, "false")) { out = false; return true; }
    return false;
}

bool reservedPin(long pin) {
    // USB D-/D+ and octal PSRAM: driving these breaks USB or crashes.
    return pin == 19 || pin == 20 || (pin >= 35 && pin <= 37);
}

void applyLive() {
    if (statusLedBoardPin() != current.ledPin) statusLedSetBoardPin(current.ledPin);
    statusLedSetBrightness(current.ledBright);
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
            current.outMode = static_cast<OutputMode>(p.getUChar("outmode", static_cast<uint8_t>(current.outMode)));
            current.deadzone = p.getUShort("deadzone", current.deadzone);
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
    if (reservedPin(current.ledPin) || current.ledPin > 48) current.ledPin = POC_BOARD_LED_PIN;
    if (current.ledBright == 0) current.ledBright = POC_LED_BRIGHTNESS;
    if (static_cast<uint8_t>(current.outMode) > static_cast<uint8_t>(OutputMode::Ble)) current.outMode = OutputMode::Auto;
    if (current.nusDefault > kLevelControl) current.nusDefault = kLevelRead;
    if (current.bleName[0] == '\0') strlcpy(current.bleName, "Open Gamepad PoC", sizeof current.bleName);
    dirty = false;
}

bool settingsSave() {
    Preferences p;
    if (!p.begin(kNamespace, false)) return false;
    bool ok = p.putUChar("schema", kSchemaVersion) &&
              p.putUChar("ledpin", current.ledPin) &&
              p.putUChar("ledbright", current.ledBright) &&
              p.putUChar("outmode", static_cast<uint8_t>(current.outMode)) &&
              p.putUShort("deadzone", current.deadzone) &&
              p.putBool("dbgdefault", current.debugDefault) &&
              p.putBool("nus", current.nusEnabled) &&
              p.putString("blename", current.bleName) &&
              p.putUChar("nusdefault", current.nusDefault) &&
              // putString returns 0 for "", so check the empty case separately.
              (current.pinCtrl[0] ? p.putString("pinctrl", current.pinCtrl) > 0 : (p.remove("pinctrl"), true)) &&
              (current.pinAdmin[0] ? p.putString("pinadmin", current.pinAdmin) > 0 : (p.remove("pinadmin"), true));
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
    } else if (!strcasecmp(key, "outmode")) {
        if (!strcasecmp(value, "auto")) current.outMode = OutputMode::Auto;
        else if (!strcasecmp(value, "usb")) current.outMode = OutputMode::Usb;
        else if (!strcasecmp(value, "ble")) current.outMode = OutputMode::Ble;
        else return SetResult::BadValue;
    } else if (!strcasecmp(key, "deadzone")) {
        if (!parseLong(value, n) || n < 0 || n > 1000) return SetResult::BadValue;
        current.deadzone = static_cast<uint16_t>(n);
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
    if (!strcasecmp(key, "ledpin")) snprintf(out, outLen, "%u", current.ledPin);
    else if (!strcasecmp(key, "ledbright")) snprintf(out, outLen, "%u", current.ledBright);
    else if (!strcasecmp(key, "outmode")) snprintf(out, outLen, "%s", outModeName(current.outMode));
    else if (!strcasecmp(key, "deadzone")) snprintf(out, outLen, "%u", current.deadzone);
    else if (!strcasecmp(key, "dbgdefault")) snprintf(out, outLen, "%d", current.debugDefault);
    else if (!strcasecmp(key, "nus")) snprintf(out, outLen, "%d", current.nusEnabled);
    else if (!strcasecmp(key, "blename")) snprintf(out, outLen, "%s", current.bleName);
    else if (!strcasecmp(key, "nusdefault")) snprintf(out, outLen, "%u", current.nusDefault);
    else if (!strcasecmp(key, "pinctrl")) snprintf(out, outLen, "%s", current.pinCtrl[0] ? "set" : "unset");
    else if (!strcasecmp(key, "pinadmin")) snprintf(out, outLen, "%s", current.pinAdmin[0] ? "set" : "unset");
    else return false;
    return true;
}

void settingsPrintAll(Print &out) {
    out.printf("SETTINGS ledpin=%u ledbright=%u outmode=%s deadzone=%u dbgdefault=%d nus=%d "
               "nusdefault=%u pinctrl=%s pinadmin=%s dirty=%d blename=\"%s\"\n",
               current.ledPin, current.ledBright, outModeName(current.outMode), current.deadzone,
               current.debugDefault, current.nusEnabled, current.nusDefault,
               current.pinCtrl[0] ? "set" : "unset", current.pinAdmin[0] ? "set" : "unset", dirty,
               current.bleName);
}

uint8_t settingsCheckPin(const char *pin) {
    if (!pin || !*pin) return kLevelNone;
    if (current.pinAdmin[0] && !strcmp(pin, current.pinAdmin)) return kLevelAdmin;
    if (current.pinCtrl[0] && !strcmp(pin, current.pinCtrl)) return kLevelControl;
    return kLevelNone;
}

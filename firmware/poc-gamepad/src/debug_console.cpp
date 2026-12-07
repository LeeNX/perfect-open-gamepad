#include "debug_console.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include <NimBLEDevice.h>
#include <Preferences.h>
#include <esp_system.h>

#include "ble_output.h"
#include "status_led.h"
#include "settings.h"
#include "usb_output.h"

#ifndef POC_DEBUG_DEFAULT
#define POC_DEBUG_DEFAULT 0
#endif

namespace {

constexpr size_t kLineMax = 120;
constexpr uint8_t kMaxTokens = 4;

constexpr uint8_t kMaxChannels = 2;  // "COM" serial and BLE NUS

// Each channel has its own line buffer; replies go back to the channel the
// command came from, while log lines go to every channel.
struct Channel {
    Stream *stream = nullptr;
    char line[kLineMax + 1];
    size_t len = 0;
    bool overflow = false;
    uint8_t level = kLevelAdmin;      // current access level
    bool fixedLevel = true;           // true for "COM": always admin, no AUTH
    bool (*linkSecure)() = nullptr;   // AUTH allowed only when this returns true
    uint8_t authFails = 0;
    uint32_t lockedUntil = 0;         // millis(); 0 = not locked
    uint32_t lastActivity = 0;        // millis() of the last complete line
};

constexpr uint8_t kMaxAuthFails = 3;
constexpr uint32_t kAuthLockoutMs = 30000;
// A level raised by AUTH drops back to the default after this long without
// commands. NUS cannot always see a new client (e.g. a second app on a host
// that is already connected), so this bounds how long a level lingers.
constexpr uint32_t kAuthIdleMs = 5UL * 60UL * 1000UL;

Channel channels[kMaxChannels];
uint8_t channelCount = 0;
Channel *cur = nullptr;  // channel of the command being handled
Print *io = nullptr;     // reply target for the command being handled

// Minimum access level for each command; unknown commands need level 0 so
// they get "ERR unknown" rather than "ERR denied".
uint8_t requiredLevel(const char *c) {
    static const char *const read[] = {"ID?", "CONN?", "LINK?", "STATE?", "DEBUG?", "SETTINGS?", "GET",
                                       "CONFIG?", "NAME?", "ADDR?", "BONDS?", "LED?", "TEMP?", "STATS?"};
    static const char *const control[] = {"PRESS", "RELEASE", "AXIS", "RESET", "DEBUG"};
    static const char *const admin[] = {"SET", "SAVE", "DEFAULTS", "REBOOT", "NAME", "FACTORYRESET", "CLEARBONDS"};
    for (const char *k : admin) if (!strcmp(c, k)) return kLevelAdmin;
    for (const char *k : control) if (!strcmp(c, k)) return kLevelControl;
    for (const char *k : read) if (!strcmp(c, k)) return kLevelRead;
    return kLevelNone;
}

bool active = POC_DEBUG_DEFAULT;
GamepadState serialState;
GamepadState effectiveState;  // what is being sent, from debugApply()

void reply(const char *s) { io->println(s); }

void setActive(bool on) {
    if (on != active) {
        active = on;
        consoleLog("# input source: %s", on ? "serial" : "gpio");
    }
}

const char *activeLinkName() {
    bool usb = usbOutputMounted();
    bool ble = bleOutputConnected();
    switch (settings().outMode) {
        case OutputMode::Usb: return usb ? "USB" : "none";
        case OutputMode::Ble: return ble ? "BLE" : "none";
        default: return usb ? "USB" : (ble ? "BLE" : "none");
    }
}

const char *resetReasonName() {
    switch (esp_reset_reason()) {
        case ESP_RST_POWERON: return "poweron";
        case ESP_RST_SW: return "software";
        case ESP_RST_PANIC: return "panic";
        case ESP_RST_INT_WDT: return "int_wdt";
        case ESP_RST_TASK_WDT: return "task_wdt";
        case ESP_RST_WDT: return "wdt";
        case ESP_RST_DEEPSLEEP: return "deepsleep";
        case ESP_RST_BROWNOUT: return "brownout";
        case ESP_RST_EXT: return "external";
        case ESP_RST_USB: return "usb";
        default: return "na";
    }
}

// Parse a decimal integer; false if the token is not a complete number.
bool parseInt(const char *s, long &out) {
    if (!s || !*s) return false;
    char *end = nullptr;
    out = strtol(s, &end, 10);
    return *end == '\0';
}

void printHelp() {
    reply("# level 0: PING | HELP | PROTO? | AUTH <pin> | LEVEL? | LOGOUT");
    reply("# level 1 (read): ID? | CONN? | STATE? | DEBUG? | SETTINGS? | GET <key>");
    reply("# level 2 (control): PRESS | RELEASE | AXIS | RESET | DEBUG ON|OFF");
    reply("# level 3 (admin): SET | SAVE | DEFAULTS | REBOOT");
    reply("# HIL-compatible: CONN? CONFIG? NAME? NAME ADDR? BONDS? CLEARBONDS FACTORYRESET LED? TEMP? STATS?");
    reply("# LINK? (USB/BLE detail)");
    reply("# PRESS <1-5> | RELEASE <1-5> | AXIS <x|y> <-32767..32767> | RESET");
    reply("# SETTINGS? | GET <key> | SET <key> <value> | SAVE | DEFAULTS | REBOOT | PROTO?");
    reply("# keys: ledpin ledbright outmode(auto|usb|ble) deadzone dbgdefault nus blename");
    reply("#       nusdefault(0-2) pinctrl pinadmin (4-16 letters/digits, - to clear)");
    reply("OK");
}

void handle(char *cmdLine) {
    // Keep the untokenised line for SET values that contain spaces.
    char raw[kLineMax + 1];
    strlcpy(raw, cmdLine, sizeof raw);

    // Tokenise in place, upper-casing the command word only.
    char *t[kMaxTokens] = {};
    uint8_t n = 0;
    for (char *p = strtok(cmdLine, " \t"); p && n < kMaxTokens; p = strtok(nullptr, " \t")) {
        t[n++] = p;
    }
    if (n == 0) return;
    for (char *p = t[0]; *p; ++p) *p = static_cast<char>(toupper(*p));
    const char *c = t[0];

    // --- Access control ---
    if (!strcmp(c, "LEVEL?")) { io->printf("LEVEL %u\n", cur->level); return; }

    if (!strcmp(c, "LOGOUT")) {
        if (!cur->fixedLevel) cur->level = settings().nusDefault;
        io->printf("OK level=%u\n", cur->level);
        return;
    }

    if (!strcmp(c, "AUTH")) {
        if (n != 2) { reply("ERR args"); return; }
        if (cur->fixedLevel) { io->printf("OK level=%u\n", cur->level); return; }
        uint32_t now = millis();
        if (cur->lockedUntil && static_cast<int32_t>(now - cur->lockedUntil) < 0) { reply("ERR locked"); return; }
        cur->lockedUntil = 0;
        // Never accept a PIN over a link that is not encrypted.
        if (cur->linkSecure && !cur->linkSecure()) { reply("ERR insecure"); return; }
        uint8_t granted = settingsCheckPin(t[1]);
        if (granted == kLevelNone) {
            if (++cur->authFails >= kMaxAuthFails) {
                cur->authFails = 0;
                cur->lockedUntil = now + kAuthLockoutMs;
                if (!cur->lockedUntil) cur->lockedUntil = 1;
                Serial.println("# console: AUTH locked out after repeated failures");
            }
            reply("ERR auth");
            return;
        }
        cur->authFails = 0;
        cur->level = granted;
        io->printf("OK level=%u\n", cur->level);
        return;
    }

    if (cur->level < requiredLevel(c)) { reply("ERR denied"); return; }

    if (!strcmp(c, "PING")) { reply("PONG"); return; }
    if (!strcmp(c, "HELP")) { printHelp(); return; }

    // Identity for NUS companion apps, per ESP32-BLE-Gamepad's NuS wire
    // contract (lower-case "proto <profile-id> <version>").
    if (!strcmp(c, "PROTO?")) { io->printf("proto %s %d\n", kProfileId, kProtoVersion); return; }

    if (!strcmp(c, "ID?")) {
        io->printf("ID poc-gamepad buttons=%u axes=x,y built=%s %s\n", kButtonCount, __DATE__, __TIME__);
        return;
    }

    // HIL-compatible: "CONN 0|1" = a host is connected on the active output.
    if (!strcmp(c, "CONN?")) {
        io->printf("CONN %d\n", activeLinkName()[0] != 'n');
        return;
    }

    // Per-link detail (not in HIL).
    if (!strcmp(c, "LINK?")) {
        io->printf("LINK usb=%d ble=%d active=%s\n", usbOutputMounted(), bleOutputConnected(), activeLinkName());
        return;
    }

    // --- HIL-compatible queries ---
    if (!strcmp(c, "CONFIG?")) {
        // Axis values for AXIS are logical: -32767..32767, 0 = centre.
        io->printf("CONFIG buttons=%u hats=0 axes=x,y special=- axesMin=-32767 axesMax=32767 "
                   "vid=e502 pid=bbab profile=poc libsha=unknown\n", kButtonCount);
        return;
    }

    if (!strcmp(c, "NAME?")) { io->printf("NAME %s\n", settings().bleName); return; }

    if (!strcmp(c, "NAME")) {
        // HIL semantics: store the name and restart. "NAME -" restores the default.
        const char *v = raw;
        while (*v == ' ' || *v == '\t') ++v;
        while (*v && *v != ' ' && *v != '\t') ++v;
        while (*v == ' ' || *v == '\t') ++v;
        if (!*v) { reply("ERR args"); return; }
        if (!strcmp(v, "-")) v = "Open Gamepad PoC";
        if (!strcmp(v, settings().bleName)) { io->printf("OK name=%s unchanged\n", v); return; }
        if (settingsSet("blename", v) != SetResult::OkReboot) { reply("ERR range"); return; }
        if (!settingsSave()) { reply("ERR nvs"); return; }
        io->printf("OK name=%s restarting\n", v);
        delay(200);
        ESP.restart();
        return;
    }

    if (!strcmp(c, "ADDR?")) {
        io->printf("ADDR %s\n", NimBLEDevice::getAddress().toString().c_str());
        return;
    }

    if (!strcmp(c, "BONDS?")) {
        int count = NimBLEDevice::getNumBonds();
        io->printf("BONDS %d", count);
        for (int i = 0; i < count; ++i) io->printf(" %s", NimBLEDevice::getBondedAddress(i).toString().c_str());
        io->println();
        return;
    }

    if (!strcmp(c, "CLEARBONDS")) {
        int before = NimBLEDevice::getNumBonds();
        bool ok = NimBLEDevice::deleteAllBonds();
        io->printf("OK cleared=%d remaining=%d rc=%d\n", before - NimBLEDevice::getNumBonds(),
                   NimBLEDevice::getNumBonds(), ok ? 0 : 1);
        return;
    }

    if (!strcmp(c, "FACTORYRESET")) {
        // Erase our settings namespace and every bond, then restart on defaults.
        Preferences p;
        bool ok = p.begin("ogpad", false) && p.clear();
        p.end();
        NimBLEDevice::deleteAllBonds();
        if (!ok) { reply("ERR nvs"); return; }
        reply("OK factoryreset restarting");
        delay(200);
        ESP.restart();
        return;
    }

    if (!strcmp(c, "LED?")) { io->printf("LED rgb %u\n", statusLedBoardPin()); return; }

    if (!strcmp(c, "TEMP?")) { io->printf("TEMP %.1f\n", temperatureRead()); return; }

    if (!strcmp(c, "STATS?")) {
        // A subset of HIL's STATS? fields, with the same names.
        io->printf("STATS up=%lu reset=%s temp=%.1f heap=%lu heap_min=%lu conn=%d reports=%lu\n",
                   static_cast<unsigned long>(millis()), resetReasonName(), temperatureRead(),
                   static_cast<unsigned long>(ESP.getFreeHeap()), static_cast<unsigned long>(ESP.getMinFreeHeap()),
                   activeLinkName()[0] != 'n', static_cast<unsigned long>(pocReportsSent()));
        return;
    }

    if (!strcmp(c, "STATE?")) {
        // The state being sent, whichever source it came from.
        io->printf("STATE src=%s buttons=0x%02lx x=%d y=%d\n", active ? "serial" : "gpio",
                   static_cast<unsigned long>(effectiveState.buttons), effectiveState.lx, effectiveState.ly);
        return;
    }

    if (!strcmp(c, "DEBUG?")) { io->printf("DEBUG %d\n", active); return; }

    if (!strcmp(c, "DEBUG")) {
        if (n != 2) { reply("ERR args"); return; }
        if (!strcasecmp(t[1], "ON") || !strcmp(t[1], "1")) { setActive(true); reply("OK"); return; }
        if (!strcasecmp(t[1], "OFF") || !strcmp(t[1], "0")) { setActive(false); reply("OK"); return; }
        reply("ERR args");
        return;
    }

    if (!strcmp(c, "PRESS") || !strcmp(c, "RELEASE")) {
        long b;
        if (n != 2 || !parseInt(t[1], b)) { reply("ERR args"); return; }
        if (b < 1 || b > kButtonCount) { reply("ERR range"); return; }
        uint32_t mask = 1UL << (b - 1);
        if (c[0] == 'P') serialState.buttons |= mask;
        else serialState.buttons &= ~mask;
        setActive(true);
        reply("OK");
        return;
    }

    if (!strcmp(c, "AXIS")) {
        long v;
        if (n != 3 || !parseInt(t[2], v)) { reply("ERR args"); return; }
        if (v < -32767 || v > 32767) { reply("ERR range"); return; }
        if (!strcasecmp(t[1], "x")) serialState.lx = static_cast<int16_t>(v);
        else if (!strcasecmp(t[1], "y")) serialState.ly = static_cast<int16_t>(v);
        else { reply("ERR axis"); return; }
        setActive(true);
        reply("OK");
        return;
    }

    if (!strcmp(c, "RESET")) {
        serialState = GamepadState{};
        reply("OK");
        return;
    }

    // --- Settings (see settings.h) ---
    if (!strcmp(c, "SETTINGS?")) { settingsPrintAll(*io); return; }

    if (!strcmp(c, "GET")) {
        char val[kBleNameMax + 1];
        if (n != 2) { reply("ERR args"); return; }
        if (!settingsGet(t[1], val, sizeof val)) { reply("ERR key"); return; }
        io->printf("VAL %s %s\n", t[1], val);
        return;
    }

    if (!strcmp(c, "SET")) {
        if (n < 3) { reply("ERR args"); return; }
        // The value is the rest of the line after the key, so names may
        // contain spaces: "SET blename My Pad".
        const char *v = raw;
        for (int skip = 0; skip < 2; ++skip) {
            while (*v == ' ' || *v == '\t') ++v;
            while (*v && *v != ' ' && *v != '\t') ++v;
        }
        while (*v == ' ' || *v == '\t') ++v;
        switch (settingsSet(t[1], v)) {
            case SetResult::Ok: reply("OK"); break;
            case SetResult::OkReboot: reply("OK reboot"); break;
            case SetResult::BadKey: reply("ERR key"); break;
            case SetResult::Reserved: reply("ERR reserved"); break;
            default: reply("ERR value"); break;
        }
        return;
    }

    if (!strcmp(c, "SAVE")) { reply(settingsSave() ? "OK" : "ERR nvs"); return; }
    if (!strcmp(c, "DEFAULTS")) { settingsDefaults(); reply("OK"); return; }

    if (!strcmp(c, "REBOOT")) {
        reply(settingsDirty() ? "OK unsaved changes discarded" : "OK");
        consoleLog("# rebooting");
        delay(200);
        ESP.restart();
        return;
    }

    reply("ERR unknown");
}

}  // namespace

void debugConsoleAddChannel(Stream &stream, uint8_t level, bool fixedLevel, bool (*linkSecure)()) {
    if (channelCount >= kMaxChannels) return;
    Channel &ch = channels[channelCount++];
    ch.stream = &stream;
    ch.level = level;
    ch.fixedLevel = fixedLevel;
    ch.linkSecure = linkSecure;
}

void debugConsoleResetLevel(Stream &stream) {
    for (uint8_t i = 0; i < channelCount; ++i) {
        Channel &ch = channels[i];
        if (ch.stream == &stream && !ch.fixedLevel) {
            ch.level = settings().nusDefault;
            ch.len = 0;
            ch.overflow = false;
        }
    }
}

void debugConsolePoll() {
    uint32_t now = millis();
    for (uint8_t i = 0; i < channelCount; ++i) {
        Channel &ch = channels[i];
        if (!ch.fixedLevel && ch.level > settings().nusDefault && now - ch.lastActivity > kAuthIdleMs) {
            ch.level = settings().nusDefault;
            Serial.println("# console: NUS level reset after inactivity");
        }
        while (ch.stream->available()) {
            char c = static_cast<char>(ch.stream->read());
            if (c == '\r') continue;
            if (c == '\n') {
                ch.line[ch.len] = '\0';
                io = ch.stream;
                cur = &ch;
                ch.lastActivity = now;
                if (ch.overflow) reply("ERR toolong");
                else handle(ch.line);
                ch.len = 0;
                ch.overflow = false;
            } else if (ch.len < kLineMax) {
                ch.line[ch.len++] = c;
            } else {
                ch.overflow = true;
            }
        }
    }
}

void consoleLog(const char *fmt, ...) {
    char buf[160];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof buf, fmt, args);
    va_end(args);
    // Logs reveal state, so only channels with at least read access get them.
    for (uint8_t i = 0; i < channelCount; ++i) {
        if (channels[i].level >= kLevelRead) channels[i].stream->println(buf);
    }
}

bool debugActive() { return active; }

void debugSetActive(bool on) { active = on; }

void debugApply(GamepadState &state) {
    if (active) state = serialState;
    effectiveState = state;
}

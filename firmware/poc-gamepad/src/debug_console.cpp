#include "debug_console.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "ble_output.h"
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
};

Channel channels[kMaxChannels];
uint8_t channelCount = 0;
Print *io = nullptr;  // reply target for the command being handled

bool active = POC_DEBUG_DEFAULT;
GamepadState serialState;

void reply(const char *s) { io->println(s); }

void setActive(bool on) {
    if (on != active) {
        active = on;
        consoleLog("# input source: %s", on ? "serial" : "gpio");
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
    reply("# PING | HELP | ID? | CONN? | STATE? | DEBUG? | DEBUG ON|OFF");
    reply("# PRESS <1-5> | RELEASE <1-5> | AXIS <x|y> <-32767..32767> | RESET");
    reply("# SETTINGS? | GET <key> | SET <key> <value> | SAVE | DEFAULTS | REBOOT | PROTO?");
    reply("# keys: ledpin ledbright outmode(auto|usb|ble) deadzone dbgdefault nus blename");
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

    if (!strcmp(c, "PING")) { reply("PONG"); return; }
    if (!strcmp(c, "HELP")) { printHelp(); return; }

    // Identity for NUS companion apps, per ESP32-BLE-Gamepad's NuS wire
    // contract (lower-case "proto <profile-id> <version>").
    if (!strcmp(c, "PROTO?")) { io->printf("proto %s %d\n", kProfileId, kProtoVersion); return; }

    if (!strcmp(c, "ID?")) {
        io->printf("ID poc-gamepad buttons=%u axes=x,y built=%s %s\n", kButtonCount, __DATE__, __TIME__);
        return;
    }

    if (!strcmp(c, "CONN?")) {
        bool usb = usbOutputMounted();
        bool ble = bleOutputConnected();
        io->printf("CONN usb=%d ble=%d active=%s\n", usb, ble, usb ? "USB" : (ble ? "BLE" : "none"));
        return;
    }

    if (!strcmp(c, "STATE?")) {
        // Reports the serial state in debug mode; GPIO state is in the logs.
        io->printf("STATE src=%s buttons=0x%02lx x=%d y=%d\n", active ? "serial" : "gpio",
                   static_cast<unsigned long>(serialState.buttons), serialState.lx, serialState.ly);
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

void debugConsoleAddChannel(Stream &stream) {
    if (channelCount >= kMaxChannels) return;
    channels[channelCount++].stream = &stream;
}

void debugConsolePoll() {
    for (uint8_t i = 0; i < channelCount; ++i) {
        Channel &ch = channels[i];
        while (ch.stream->available()) {
            char c = static_cast<char>(ch.stream->read());
            if (c == '\r') continue;
            if (c == '\n') {
                ch.line[ch.len] = '\0';
                io = ch.stream;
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
    for (uint8_t i = 0; i < channelCount; ++i) {
        channels[i].stream->println(buf);
    }
}

bool debugActive() { return active; }

void debugSetActive(bool on) { active = on; }

void debugApply(GamepadState &state) {
    if (active) state = serialState;
}

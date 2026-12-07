#include "debug_console.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "ble_output.h"
#include "status_led.h"
#include "usb_output.h"

#ifndef POC_DEBUG_DEFAULT
#define POC_DEBUG_DEFAULT 0
#endif

namespace {

constexpr size_t kLineMax = 120;
constexpr uint8_t kMaxTokens = 4;

Stream *io = nullptr;
char line[kLineMax + 1];
size_t lineLen = 0;
bool overflow = false;

bool active = POC_DEBUG_DEFAULT;
GamepadState serialState;

void reply(const char *s) { io->println(s); }

void setActive(bool on) {
    if (on != active) {
        active = on;
        io->printf("# input source: %s\n", on ? "serial" : "gpio");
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
    reply("# LEDPIN? | LEDPIN <gpio>");
    reply("OK");
}

void handle(char *cmdLine) {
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

    if (!strcmp(c, "LEDPIN?")) { io->printf("LEDPIN %u\n", statusLedBoardPin()); return; }

    if (!strcmp(c, "LEDPIN")) {
        long pin;
        if (n != 2 || !parseInt(t[1], pin)) { reply("ERR args"); return; }
        if (pin < 0 || pin > 48) { reply("ERR range"); return; }
        // USB D-/D+ and octal PSRAM pins: driving these breaks USB or crashes.
        if (pin == 19 || pin == 20 || (pin >= 35 && pin <= 37)) { reply("ERR reserved"); return; }
        statusLedSetBoardPin(static_cast<uint8_t>(pin));
        reply("OK");
        return;
    }

    reply("ERR unknown");
}

}  // namespace

void debugConsoleBegin(Stream &stream) {
    io = &stream;
    io->printf("# debug console ready (HELP for commands), input source: %s\n",
               active ? "serial" : "gpio");
}

void debugConsolePoll() {
    if (!io) return;
    while (io->available()) {
        char ch = static_cast<char>(io->read());
        if (ch == '\r') continue;
        if (ch == '\n') {
            line[lineLen] = '\0';
            if (overflow) reply("ERR toolong");
            else handle(line);
            lineLen = 0;
            overflow = false;
        } else if (lineLen < kLineMax) {
            line[lineLen++] = ch;
        } else {
            overflow = true;
        }
    }
}

bool debugActive() { return active; }

void debugApply(GamepadState &state) {
    if (active) state = serialState;
}

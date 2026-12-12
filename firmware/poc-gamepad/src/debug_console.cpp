// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "debug_console.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include <NimBLEDevice.h>
#include <Preferences.h>
#include <esp_system.h>
#include <esp_timer.h>

#include "ble_output.h"
#include "fw_update.h"
#include "hosts.h"
#include "inputs.h"
#include "ota_ble.h"
#include "print_fmt.h"
#include "settings.h"
#include "slots.h"
#include "status_led.h"
#include "stick_cal.h"
#include "usb_output.h"

#ifndef POC_DEBUG_DEFAULT
#define POC_DEBUG_DEFAULT 0
#endif

namespace {

// Long enough for "OTA DATA <offset> <base64>" with kOtaChunkMax bytes of data.
constexpr size_t kLineMax = 600;
constexpr uint8_t kMaxTokens = 5;  // RING <index> <r> <g> <b>

constexpr uint8_t kMaxChannels = 2;  // "COM" serial and BLE NUS

// Each channel has its own line buffer; replies go back to the channel the
// command came from, while log lines go to every channel.
struct Channel {
    Stream *stream = nullptr;
    char line[kLineMax + 1] = {};
    size_t len = 0;
    bool overflow = false;
    uint8_t level = kLevelAdmin;     // current access level
    bool fixedLevel = true;          // true for "COM": always admin, no AUTH
    bool (*linkSecure)() = nullptr;  // AUTH allowed only when this returns true
    uint8_t authFails = 0;
    uint32_t lockedUntil = 0;   // millis(); 0 = not locked
    uint32_t lastActivity = 0;  // millis() of the last complete line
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
// Collects a reply and writes each complete line to the channel in one call.
// Over BLE NUS every write is a notification, and a line printed in pieces
// (e.g. a hash byte by byte) can lose a piece under load; whole lines can't be
// split that way. Lines longer than the buffer go out in buffer-sized parts.
class LineWriter : public Print {
public:
    void begin(Stream *out) {
        out_ = out;
        len_ = 0;
    }
    size_t write(uint8_t c) override {
        buf_[len_++] = static_cast<char>(c);
        if (c == '\n' || len_ == sizeof buf_) flush();
        return 1;
    }
    void flush() override {
        if (out_ && len_) out_->write(reinterpret_cast<const uint8_t *>(buf_), len_);
        len_ = 0;
    }

private:
    Stream *out_ = nullptr;
    char buf_[768] = {};
    size_t len_ = 0;
};

LineWriter lineWriter;
Print *io = nullptr;  // reply target for the command being handled

// Minimum access level for each command; unknown commands need level 0 so
// they get "ERR unknown" rather than "ERR denied".
uint8_t requiredLevel(const char *c) {
    static const char *const read[] = {"ID?",     "CONN?", "LINK?",  "STATE?", "DEBUG?", "SETTINGS?", "GET",
                                       "CONFIG?", "NAME?", "ADDR?",  "BONDS?", "LED?",   "TEMP?",     "STATS?",
                                       "CAL?",    "RAW?",  "SLOTS?", "FW?",    "OTA?",   "TASKS?",    "RING?",
                                       "RSSI?",   "PLED?", "RGB?",   "HOSTS?", "BAN?",   "IDENT?"};
    static const char *const control[] = {"PRESS", "RELEASE", "AXIS", "RESET", "DEBUG", "RAW", "LED", "RING", "PLED"};
    static const char *const admin[] = {"SET", "SAVE", "DEFAULTS", "REBOOT", "NAME", "FACTORYRESET", "CLEARBONDS",
                                        "CAL", "BOOT", "OTA",      "ALLOW",  "BAN",  "UNBAN",        "HOST"};
    for (const char *k : admin)
        if (!strcmp(c, k)) return kLevelAdmin;
    for (const char *k : control)
        if (!strcmp(c, k)) return kLevelControl;
    for (const char *k : read)
        if (!strcmp(c, k)) return kLevelRead;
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

// TASKS? body: "span_ms=<n> <task>:<cpu %>:<least free stack, bytes> ...", the
// HIL's one-line "top". CPU is each task's share of one core since the previous
// TASKS? (since start-up the first time), from FreeRTOS run-time stats (on in
// the Arduino core's sdkconfig). Returns false if it couldn't be measured.
bool tasksLine(char *buf, size_t size) {
    constexpr int kMax = 32;
    static UBaseType_t prevNum[kMax];
    static uint32_t prevRun[kMax];
    static int prevCount = 0;
    static int64_t prevUs = 0;

    UBaseType_t cap = uxTaskGetNumberOfTasks() + 4;
    if (cap > kMax) cap = kMax;
    TaskStatus_t *st = static_cast<TaskStatus_t *>(malloc(cap * sizeof(TaskStatus_t)));
    if (!st) return false;
    UBaseType_t got = uxTaskGetSystemState(st, cap, nullptr);
    int64_t now = esp_timer_get_time();
    int64_t span = now - prevUs;
    if (got == 0) {  // more tasks than cap: keep the previous window as it is
        free(st);
        return false;
    }
    // The counters are 32-bit microseconds: a window over ~71 minutes can't be
    // measured, but still starts a new one.
    bool ok = span > 0 && span < 0xFFFFFFFFLL;
    int n = snprintf(buf, size, "span_ms=%lu", static_cast<unsigned long>(span / 1000));
    UBaseType_t nextNum[kMax] = {};
    uint32_t nextRun[kMax] = {};
    for (UBaseType_t i = 0; i < got; ++i) {
        uint32_t run = static_cast<uint32_t>(st[i].ulRunTimeCounter);
        uint32_t prev = 0;
        for (int j = 0; j < prevCount; ++j) {
            if (prevNum[j] == st[i].xTaskNumber) {
                prev = prevRun[j];
                break;
            }
        }
        nextNum[i] = st[i].xTaskNumber;
        nextRun[i] = run;
        if (n < 0 || static_cast<size_t>(n) >= size) continue;
        int start = n + 1;
        n += snprintf(buf + n, size - n, " %s:%.1f:%u", st[i].pcTaskName,
                      100.0f * static_cast<float>(run - prev) / static_cast<float>(span),
                      static_cast<unsigned>(st[i].usStackHighWaterMark));
        // A space in a task name ("Tmr Svc") would split the item.
        for (int k = start; k < n && static_cast<size_t>(k) < size && buf[k] != ':'; ++k)
            if (buf[k] == ' ') buf[k] = '_';
    }
    free(st);
    memcpy(prevNum, nextNum, got * sizeof nextNum[0]);
    memcpy(prevRun, nextRun, got * sizeof nextRun[0]);
    prevCount = static_cast<int>(got);
    prevUs = now;
    return ok && n >= 0 && static_cast<size_t>(n) < size;
}

// Parse a decimal integer; false if the token is not a complete number.
bool parseInt(const char *s, long &out) {
    if (!s || !*s) return false;
    char *end = nullptr;
    out = strtol(s, &end, 10);
    return *end == '\0';
}

// Parse three colour values 0-255 (digits only, at most 3 of them, so "-1" and
// "12junk" are ERR args). Returns nullptr, "ERR args" or "ERR range".
const char *parseRgb(const char *const tok[3], uint8_t out[3]) {
    for (int i = 0; i < 3; ++i) {
        size_t len = strlen(tok[i]);
        bool digits = len >= 1 && len <= 3;
        for (size_t k = 0; digits && k < len; ++k) digits = isdigit(static_cast<unsigned char>(tok[i][k]));
        if (!digits) return "ERR args";
        long v = strtol(tok[i], nullptr, 10);
        if (v > 255) return "ERR range";
        out[i] = static_cast<uint8_t>(v);
    }
    return nullptr;
}

void printHelp() {
    reply("# level 0: PING | HELP | PROTO? | AUTH <pin> | LEVEL? | LOGOUT");
    reply("# level 1 (read): ID? | CONN? | STATE? | DEBUG? | SETTINGS? | GET <key>");
    reply("# level 2 (control): PRESS | RELEASE | AXIS | RESET | DEBUG ON|OFF | LED");
    reply("# level 3 (admin): SET | SAVE | DEFAULTS | REBOOT");
    reply("# HIL-compatible: CONN? CONFIG? NAME? NAME ADDR? BONDS? CLEARBONDS FACTORYRESET LED? TEMP? STATS? TASKS?");
    reply("# LED ON|OFF | LED <r> <g> <b> (control; held until the next other command)");
    reply("# RING? (read) | RING <index> [<r> <g> <b>] | RING OFF (control; one ring LED for 15 s)");
    reply("# RSSI? (read: each Bluetooth link's signal) | PLED? (read) | PLED <0-4> (control: test player number)");
    reply("# RGB? (read: the colour an SInput host sent; blemode sinput)");
    reply("# HOSTS? | BAN? | IDENT? (read) | ALLOW <addr>[,<addr>..]|- | BAN <addr>|CURRENT|- | UNBAN <addr>");
    reply("# HOST LABEL <addr> <text>|- | HOST FORGET <addr> (admin)");
    reply("# LINK? (USB/BLE detail)");
    reply("# PRESS <1-6> | RELEASE <1-6> | AXIS <x|y> <-32767..32767> | RESET");
    reply("# SETTINGS? | GET <key> | SET <key> <value> | SAVE | DEFAULTS | REBOOT | PROTO?");
    reply("# keys: ledpin ledbright outmode(auto|usb|ble) dbgdefault nus blename");
    reply("#       ring (0|1) ringoff (LED index at 12 o'clock) ringrev (0|1: chain anticlockwise)");
    reply("#       ringmode (status|signal|player|off)");
    reply("#       nusdefault(0-2) pinctrl pinadmin (4-16 letters/digits, - to clear)");
    reply("#       dzinner dzouter (0-500 per mille) dzmode(radial|axial) curve(0-100)");
    reply("#       invx invy swapxy (0|1): reverse X or Y, swap the axes");
    reply(
        "# CAL? | CAL CENTRE | CAL RANGE START|STOP|CANCEL | CAL SET <x min/c/max> <y …> | CAL RESET | RAW? | RAW <x> "
        "<y> | RAW OFF");
    reply("# firmware: FW? | SLOTS? | OTA? (read); BOOT <n> [WIPE] | OTA BEGIN <size> <sha256> |");
    reply("#   OTA DATA <offset> <base64> | OTA END | OTA ABORT (admin)");
    reply("OK");
}

// The text after the first `words` words of a line (for values with spaces).
const char *restAfter(const char *line, int words) {
    const char *v = line;
    for (int w = 0; w < words; ++w) {
        while (*v == ' ' || *v == '\t') ++v;
        while (*v && *v != ' ' && *v != '\t') ++v;
    }
    while (*v == ' ' || *v == '\t') ++v;
    return v;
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

    // Any other command ends an LED override, as on the HIL: it is for a quick
    // check, not something a script can leave stuck on.
    if (strcmp(c, "LED") && strcmp(c, "LED?")) statusLedClearOverride();

    // --- Access control ---
    if (!strcmp(c, "LEVEL?")) {
        printTo(*io, "LEVEL %u\n", cur->level);
        return;
    }

    if (!strcmp(c, "LOGOUT")) {
        if (!cur->fixedLevel) cur->level = settings().nusDefault;
        printTo(*io, "OK level=%u\n", cur->level);
        return;
    }

    if (!strcmp(c, "AUTH")) {
        if (n != 2) {
            reply("ERR args");
            return;
        }
        if (cur->fixedLevel) {
            printTo(*io, "OK level=%u\n", cur->level);
            return;
        }
        uint32_t now = millis();
        if (cur->lockedUntil && static_cast<int32_t>(now - cur->lockedUntil) < 0) {
            reply("ERR locked");
            return;
        }
        cur->lockedUntil = 0;
        // Never accept a PIN over a link that is not encrypted.
        if (cur->linkSecure && !cur->linkSecure()) {
            reply("ERR insecure");
            return;
        }
        uint8_t granted = settingsCheckPin(t[1]);
        if (granted == kLevelNone) {
            if (++cur->authFails >= kMaxAuthFails) {
                cur->authFails = 0;
                cur->lockedUntil = now + kAuthLockoutMs;
                // millis() wraps, so the sum can be 0, which means "not locked".
                // cppcheck-suppress knownConditionTrueFalse
                if (!cur->lockedUntil) cur->lockedUntil = 1;
                Serial.println("# console: AUTH locked out after repeated failures");
            }
            reply("ERR auth");
            return;
        }
        cur->authFails = 0;
        cur->level = granted;
        printTo(*io, "OK level=%u\n", cur->level);
        return;
    }

    if (cur->level < requiredLevel(c)) {
        reply("ERR denied");
        return;
    }

    if (!strcmp(c, "PING")) {
        reply("PONG");
        return;
    }
    if (!strcmp(c, "HELP")) {
        printHelp();
        return;
    }

    // Identity for NUS companion apps, per ESP32-BLE-Gamepad's NuS wire
    // contract (lower-case "proto <profile-id> <version>").
    if (!strcmp(c, "PROTO?")) {
        printTo(*io, "proto %s %d\n", kProfileId, kProtoVersion);
        return;
    }

    if (!strcmp(c, "ID?")) {
        printTo(*io, "ID poc-gamepad fw=%s buttons=%u axes=x,y built=%s %s\n", fwVersion(), kButtonCount, __DATE__,
                __TIME__);
        return;
    }

    // HIL-compatible: "CONN 0|1" = a host is connected on the active output.
    if (!strcmp(c, "CONN?")) {
        printTo(*io, "CONN %d\n", activeLinkName()[0] != 'n');
        return;
    }

    // Per-link detail (not in HIL).
    if (!strcmp(c, "LINK?")) {
        printTo(*io, "LINK usb=%d ble=%d active=%s\n", usbOutputMounted(), bleOutputConnected(), activeLinkName());
        return;
    }

    // --- HIL-compatible queries ---
    if (!strcmp(c, "CONFIG?")) {
        // Axis values for AXIS are logical: -32767..32767, 0 = centre.
        printTo(*io,
                "CONFIG buttons=%u hats=0 axes=x,y special=- axesMin=-32767 axesMax=32767 "
                "vid=e502 pid=bbab profile=poc libsha=unknown\n",
                kButtonCount);
        return;
    }

    if (!strcmp(c, "NAME?")) {
        printTo(*io, "NAME %s\n", settings().bleName);
        return;
    }

    if (!strcmp(c, "NAME")) {
        // HIL semantics: store the name and restart. "NAME -" restores the default.
        const char *v = raw;
        while (*v == ' ' || *v == '\t') ++v;
        while (*v && *v != ' ' && *v != '\t') ++v;
        while (*v == ' ' || *v == '\t') ++v;
        if (!*v) {
            reply("ERR args");
            return;
        }
        if (!strcmp(v, "-")) v = "POG PoC";
        if (!strcmp(v, settings().bleName)) {
            printTo(*io, "OK name=%s unchanged\n", v);
            return;
        }
        if (settingsSet("blename", v) != SetResult::OkReboot) {
            reply("ERR range");
            return;
        }
        if (!settingsSave()) {
            reply("ERR nvs");
            return;
        }
        printTo(*io, "OK name=%s restarting\n", v);
        delay(200);
        ESP.restart();
        return;
    }

    if (!strcmp(c, "ADDR?")) {
        printTo(*io, "ADDR %s\n", NimBLEDevice::getAddress().toString().c_str());
        return;
    }

    // --- Hosts: allow and ban lists (HIL formats), labels, forget one ---
    if (!strcmp(c, "BAN?") || !strcmp(c, "IDENT?")) {
        char allow[96], ban[96];
        hostsAllowText(allow, sizeof allow);
        hostsBanText(ban, sizeof ban);
        if (!strcmp(c, "BAN?"))
            printTo(*io, "BAN %s\n", ban);
        else
            printTo(*io, "IDENT stored=%d allow=%s ban=%s\n", strcmp(settings().bleName, "POG PoC") != 0, allow, ban);
        return;
    }
    if (!strcmp(c, "ALLOW") || !strcmp(c, "BAN") || !strcmp(c, "UNBAN")) {
        if (n != 2) {
            reply("ERR args");
            return;
        }
        const char *err = !strcmp(c, "ALLOW") ? hostsAllow(t[1])
                          : !strcmp(c, "BAN") ? hostsBan(t[1])
                                              : hostsUnban(t[1]);
        if (err) {
            printTo(*io, "ERR %s\n", err);
            return;
        }
        char list[96];
        if (!strcmp(c, "ALLOW")) {
            hostsAllowText(list, sizeof list);
            printTo(*io, "OK allow=%s\n", list);
        } else {
            hostsBanText(list, sizeof list);
            printTo(*io, "OK ban=%s\n", list);
        }
        return;
    }
    if (!strcmp(c, "HOSTS?")) {
        hostsDescribe(*io);
        return;
    }
    if (!strcmp(c, "HOST")) {
        // HOST LABEL <addr> <text>|-   HOST FORGET <addr>
        const char *sub = n >= 2 ? t[1] : "";
        const char *err = "args";
        if (!strcasecmp(sub, "LABEL") && n >= 4)
            err = hostsLabel(t[2], restAfter(raw, 3));
        else if (!strcasecmp(sub, "FORGET") && n == 3)
            err = hostsForget(t[2]);
        if (err)
            printTo(*io, "ERR %s\n", err);
        else
            reply("OK");
        return;
    }

    if (!strcmp(c, "BONDS?")) {
        int count = NimBLEDevice::getNumBonds();
        printTo(*io, "BONDS %d", count);
        for (int i = 0; i < count; ++i) printTo(*io, " %s", NimBLEDevice::getBondedAddress(i).toString().c_str());
        io->println();
        return;
    }

    if (!strcmp(c, "CLEARBONDS")) {
        int before = NimBLEDevice::getNumBonds();
        bool ok = hostsClearBonds();
        printTo(*io, "OK cleared=%d remaining=%d rc=%d\n", before - NimBLEDevice::getNumBonds(),
                NimBLEDevice::getNumBonds(), ok ? 0 : 1);
        return;
    }

    if (!strcmp(c, "FACTORYRESET")) {
        // Erase our settings namespace and every bond, then restart on defaults.
        Preferences p;
        bool ok = p.begin("pog", false) && p.clear();
        p.end();
        hostsClearBonds();
        if (!ok) {
            reply("ERR nvs");
            return;
        }
        reply("OK factoryreset restarting");
        delay(200);
        ESP.restart();
        return;
    }

    if (!strcmp(c, "LED?")) {
        printTo(*io, "LED rgb %u\n", statusLedBoardPin());
        return;
    }

    if (!strcmp(c, "LED")) {
        if (n == 2 && !strcasecmp(t[1], "ON")) {
            statusLedOverride(64, 64, 64);
            reply("OK");
            return;
        }
        if (n == 2 && !strcasecmp(t[1], "OFF")) {
            statusLedOverride(0, 0, 0);
            reply("OK");
            return;
        }
        if (n == 4) {
            uint8_t rgb[3];
            const char *err = parseRgb(&t[1], rgb);
            if (err) {
                reply(err);
                return;
            }
            statusLedOverride(rgb[0], rgb[1], rgb[2]);
            reply("OK");
            return;
        }
        reply("ERR args");
        return;
    }

    if (!strcmp(c, "RING?")) {
        const Settings &st = settings();
        printTo(*io, "RING on=%d pin=%u count=%u offset=%u rev=%d test=%d\n", st.ringOn, statusLedRingPin(),
                statusLedRingCount(), st.ringOff, st.ringRev, statusLedRingTestIndex());
        return;
    }

    if (!strcmp(c, "RING")) {
        // RING <index> [<r> <g> <b>]: light one LED by its place on the chain
        // (0 = first after DI) for a while; RING OFF ends it.
        if (n == 2 && !strcasecmp(t[1], "OFF")) {
            statusLedRingTestOff();
            reply("OK");
            return;
        }
        if (n != 2 && n != 5) {
            reply("ERR args");
            return;
        }
        long index;
        if (!parseInt(t[1], index)) {
            reply("ERR args");
            return;
        }
        if (!settings().ringOn) {
            reply("ERR disabled");
            return;
        }
        if (index < 0 || index >= statusLedRingCount()) {
            reply("ERR range");
            return;
        }
        uint8_t rgb[3] = {64, 64, 64};
        if (n == 5) {
            const char *err = parseRgb(&t[2], rgb);
            if (err) {
                reply(err);
                return;
            }
        }
        statusLedRingTest(static_cast<uint8_t>(index), rgb[0], rgb[1], rgb[2]);
        reply("OK");
        return;
    }

    if (!strcmp(c, "TASKS?")) {
        static char line[1024];
        if (!tasksLine(line, sizeof line)) {
            reply("ERR tasks");
            return;
        }
        printTo(*io, "TASKS %s\n", line);
        return;
    }

    if (!strcmp(c, "TEMP?")) {
        printTo(*io, "TEMP %.1f\n", temperatureRead());
        return;
    }

    if (!strcmp(c, "STATS?")) {
        // A subset of HIL's STATS? fields, with the same names. rssi: the first
        // Bluetooth link's, as on the HIL (RSSI? lists every link).
        char rssi[8];
        int r = bleOutputRssi();
        if (r == kRssiNone)
            strlcpy(rssi, "na", sizeof rssi);
        else
            snprintf(rssi, sizeof rssi, "%d", r);
        printTo(*io, "STATS up=%lu reset=%s temp=%.1f heap=%lu heap_min=%lu conn=%d reports=%lu rssi=%s\n",
                static_cast<unsigned long>(millis()), resetReasonName(), temperatureRead(),
                static_cast<unsigned long>(ESP.getFreeHeap()), static_cast<unsigned long>(ESP.getMinFreeHeap()),
                activeLinkName()[0] != 'n', static_cast<unsigned long>(pocReportsSent()), rssi);
        return;
    }

    if (!strcmp(c, "RSSI?")) {
        // RSSI weakest=<dBm|na> [<addr>=<dBm|na> ...]: every Bluetooth link,
        // and the smoothed weakest one the ring's signal mode shows.
        BlePeerRssi list[4];
        size_t count = bleOutputPeers(list, 4);
        int weakest = bleOutputWeakestRssi();
        if (weakest == kRssiNone)
            io->print("RSSI weakest=na");
        else
            printTo(*io, "RSSI weakest=%d", weakest);
        for (size_t i = 0; i < count; ++i) {
            if (list[i].rssi == kRssiNone)
                printTo(*io, " %s=na", list[i].addr);
            else
                printTo(*io, " %s=%d", list[i].addr, list[i].rssi);
        }
        io->print("\n");
        return;
    }

    if (!strcmp(c, "PLED?")) {
        // As the HIL's sinput PLED?: recv=1 when set since the last query.
        bool changed = statusLedPlayerChanged();
        printTo(*io, "PLED recv=%d %u\n", changed, statusLedPlayer());
        return;
    }

    if (!strcmp(c, "RGB?")) {
        // As the HIL's sinput RGB?: the colour the host last sent.
        uint8_t rgb[3];
        bool received = false;
        if (!bleOutputHostRgb(rgb, received)) {
            reply("ERR disabled");
            return;
        }
        printTo(*io, "RGB recv=%d r=%u g=%u b=%u\n", received, rgb[0], rgb[1], rgb[2]);
        return;
    }

    if (!strcmp(c, "PLED")) {
        // PLED <0-4>: the player number for the ring's player mode, until the
        // host sends one (blemode sinput) or the board restarts. 0 = none.
        long v;
        if (n != 2 || !parseInt(t[1], v)) {
            reply("ERR args");
            return;
        }
        if (v < 0 || v > 4) {
            reply("ERR range");
            return;
        }
        statusLedSetPlayer(static_cast<uint8_t>(v));
        reply("OK");
        return;
    }

    if (!strcmp(c, "STATE?")) {
        // The state being sent, whichever source it came from.
        printTo(*io, "STATE src=%s buttons=0x%02lx x=%d y=%d\n", active ? "serial" : "gpio",
                static_cast<unsigned long>(effectiveState.buttons), effectiveState.lx, effectiveState.ly);
        return;
    }

    if (!strcmp(c, "DEBUG?")) {
        printTo(*io, "DEBUG %d\n", active);
        return;
    }

    if (!strcmp(c, "DEBUG")) {
        if (n != 2) {
            reply("ERR args");
            return;
        }
        if (!strcasecmp(t[1], "ON") || !strcmp(t[1], "1")) {
            setActive(true);
            reply("OK");
            return;
        }
        if (!strcasecmp(t[1], "OFF") || !strcmp(t[1], "0")) {
            setActive(false);
            reply("OK");
            return;
        }
        reply("ERR args");
        return;
    }

    if (!strcmp(c, "PRESS") || !strcmp(c, "RELEASE")) {
        long b;
        if (n != 2 || !parseInt(t[1], b)) {
            reply("ERR args");
            return;
        }
        if (b < 1 || b > kButtonCount) {
            reply("ERR range");
            return;
        }
        uint32_t mask = 1UL << (b - 1);
        if (c[0] == 'P')
            serialState.buttons |= mask;
        else
            serialState.buttons &= ~mask;
        setActive(true);
        reply("OK");
        return;
    }

    if (!strcmp(c, "AXIS")) {
        long v;
        if (n != 3 || !parseInt(t[2], v)) {
            reply("ERR args");
            return;
        }
        if (v < -32767 || v > 32767) {
            reply("ERR range");
            return;
        }
        if (!strcasecmp(t[1], "x"))
            serialState.lx = static_cast<int16_t>(v);
        else if (!strcasecmp(t[1], "y"))
            serialState.ly = static_cast<int16_t>(v);
        else {
            reply("ERR axis");
            return;
        }
        setActive(true);
        reply("OK");
        return;
    }

    if (!strcmp(c, "RESET")) {
        serialState = GamepadState{};
        reply("OK");
        return;
    }

    // --- Stick calibration (see inputs.h, lib/stick_cal) ---
    if (!strcmp(c, "CAL?")) {
        const Settings &s = settings();
        printTo(*io,
                "CAL valid=%d x=%ld/%ld/%ld y=%ld/%ld/%ld dzinner=%u dzouter=%u dzmode=%s curve=%u invx=%d invy=%d "
                "swapxy=%d",
                s.calValid, static_cast<long>(s.stick.x.min), static_cast<long>(s.stick.x.centre),
                static_cast<long>(s.stick.x.max), static_cast<long>(s.stick.y.min), static_cast<long>(s.stick.y.centre),
                static_cast<long>(s.stick.y.max), s.stick.innerPermille, s.stick.outerPermille,
                s.stick.mode == stickcal::DeadzoneMode::Axial ? "axial" : "radial", s.stick.curve, s.stick.invertX,
                s.stick.invertY, s.stick.swapXY);
        if (inputsCalRangeActive()) {
            int32_t x0, x1, y0, y1;
            inputsCalRangeSoFar(x0, x1, y0, y1);
            printTo(*io, " capture=range seen_x=%ld/%ld seen_y=%ld/%ld", static_cast<long>(x0), static_cast<long>(x1),
                    static_cast<long>(y0), static_cast<long>(y1));
        } else {
            io->print(" capture=idle");
        }
        io->println();
        return;
    }

    if (!strcmp(c, "CAL")) {
        auto result = [](CalResult r) {
            switch (r) {
                case CalResult::Ok: reply("OK"); break;
                case CalResult::NoStick: reply("ERR nostick"); break;
                case CalResult::NotActive: reply("ERR notactive"); break;
                default: reply("ERR range"); break;
            }
        };
        if (n == 2 && !strcasecmp(t[1], "CENTRE")) {
            result(inputsCalCentre());
            return;
        }
        if (n == 4 && !strcasecmp(t[1], "SET")) {
            // CAL SET <min>/<centre>/<max> <min>/<centre>/<max>: restore a
            // calibration, e.g. from a WB settings file (same format as CAL?).
            stickcal::AxisCal x, y;
            if (!stickcal::parseAxis(t[2], x) || !stickcal::parseAxis(t[3], y)) {
                reply("ERR range");
                return;
            }
            inputsCalRangeCancel();
            settingsSetCalibration(x, y);
            reply("OK");
            return;
        }
        if (n == 2 && !strcasecmp(t[1], "RESET")) {
            settingsResetCalibration();
            reply("OK");
            return;
        }
        if (n == 3 && !strcasecmp(t[1], "RANGE")) {
            if (!strcasecmp(t[2], "START")) {
                result(inputsCalRangeStart());
                return;
            }
            if (!strcasecmp(t[2], "STOP")) {
                result(inputsCalRangeStop());
                return;
            }
            if (!strcasecmp(t[2], "CANCEL")) {
                inputsCalRangeCancel();
                reply("OK");
                return;
            }
        }
        reply("ERR args");
        return;
    }

    if (!strcmp(c, "RAW?")) {
        int32_t x, y;
        inputsLastRaw(x, y);
        RawSource src = inputsRawSource();
        stickcal::Output o = stickcal::apply(x, y, settings().stick);
        printTo(*io, "RAW src=%s x=%ld y=%ld cx=%d cy=%d\n",
                src == RawSource::Adc      ? "adc"
                : src == RawSource::Inject ? "inject"
                                           : "none",
                static_cast<long>(x), static_cast<long>(y), o.x, o.y);
        return;
    }

    if (!strcmp(c, "RAW")) {
        if (n == 2 && !strcasecmp(t[1], "OFF")) {
            inputsInjectOff();
            reply("OK");
            return;
        }
        long x, y;
        if (n != 3 || !parseInt(t[1], x) || !parseInt(t[2], y)) {
            reply("ERR args");
            return;
        }
        if (x < 0 || x > 4095 || y < 0 || y > 4095) {
            reply("ERR range");
            return;
        }
        inputsInject(x, y);
        // Injected raw values feed the wired-input path, like a real stick.
        setActive(false);
        reply("OK");
        return;
    }

    // --- Settings (see settings.h) ---
    if (!strcmp(c, "SETTINGS?")) {
        settingsPrintAll(*io);
        return;
    }

    if (!strcmp(c, "GET")) {
        char val[kBleNameMax + 1];
        if (n != 2) {
            reply("ERR args");
            return;
        }
        if (!settingsGet(t[1], val, sizeof val)) {
            reply("ERR key");
            return;
        }
        printTo(*io, "VAL %s %s\n", t[1], val);
        return;
    }

    if (!strcmp(c, "SET")) {
        if (n < 3) {
            reply("ERR args");
            return;
        }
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

    if (!strcmp(c, "SAVE")) {
        reply(settingsSave() ? "OK" : "ERR nvs");
        return;
    }
    if (!strcmp(c, "DEFAULTS")) {
        settingsDefaults();
        reply("OK");
        return;
    }

    // --- Firmware: slots, updates, trial (fw_update.h, docs/firmware-updates.md) ---
    if (!strcmp(c, "FW?")) {
        fwDescribe(*io);
        return;
    }
    if (!strcmp(c, "OTA?")) {
        otaDescribe(*io);
        otaBleDescribe(*io);  // Bluetooth data-path counters
        io->print('\n');
        return;
    }
    if (!strcmp(c, "SLOTS?")) {
        static char buf[kSlotsLineMax];
        slotsDescribe(buf, sizeof buf);
        printTo(*io, "SLOTS %s\n", buf);
        return;
    }
    if (!strcmp(c, "BOOT")) {
        // HIL format: BOOT <n> [WIPE], n a single digit.
        if (n < 2 || n > 3 || (n == 3 && strcasecmp(t[2], "WIPE") != 0) || strlen(t[1]) != 1 || !isdigit(t[1][0])) {
            reply("ERR args");
            return;
        }
        const char *err = fwBootSlot(t[1][0] - '0', n == 3);
        if (err) {
            printTo(*io, "ERR %s\n", err);
            return;
        }
        reply("OK");
        consoleLog("# firmware: restarting into slot %c", t[1][0]);
        delay(500);
        ESP.restart();
        return;
    }
    if (!strcmp(c, "OTA")) {
        const char *sub = n >= 2 ? t[1] : "";
        const char *err = "args";
        if (!strcasecmp(sub, "BEGIN") && n == 4) {
            long size;
            err = parseInt(t[2], size) && size > 0 ? otaBegin(static_cast<uint32_t>(size), t[3], cur->stream != &Serial)
                                                   : "args";
            if (!err) {
                otaBleTune();  // faster Bluetooth link while the image arrives
                reply("OK");
            }
        } else if (!strcasecmp(sub, "DATA") && n == 4) {
            long offset;
            uint32_t next = 0;
            err = parseInt(t[2], offset) && offset >= 0 ? otaData(static_cast<uint32_t>(offset), t[3], next) : "args";
            // Both replies carry the offset the board expects next, so the sender can resync.
            if (!err) {
                printTo(*io, "OK %lu\n", static_cast<unsigned long>(next));
            } else if (!strcmp(err, "offset")) {
                printTo(*io, "ERR offset %lu\n", static_cast<unsigned long>(next));
                return;
            }
        } else if (!strcasecmp(sub, "END") && n == 2) {
            int slot = -1;
            err = otaEnd(slot);
            if (!err) {
                printTo(*io, "OK slot=%d restarting\n", slot);
                statusLedShowNow();  // green: checked, restarting into it
                delay(500);
                ESP.restart();
            }
        } else if (!strcasecmp(sub, "SUM") && n == 4) {
            long offset, len;
            uint8_t sum[32];
            err = parseInt(t[2], offset) && parseInt(t[3], len) && offset >= 0 && len > 0
                      ? otaSum(static_cast<uint32_t>(offset), static_cast<uint32_t>(len), sum)
                      : "args";
            if (!err) {
                io->print("SUM ");
                for (uint8_t b : sum) printTo(*io, "%02x", b);
                io->print('\n');
            }
        } else if (!strcasecmp(sub, "ABORT") && n == 2) {
            otaAbort();
            err = nullptr;
            reply("OK");
        }
        if (err) printTo(*io, "ERR %s\n", err);
        return;
    }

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

void debugConsoleResetLevel(const Stream &stream) {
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
                lineWriter.begin(ch.stream);
                io = &lineWriter;
                cur = &ch;
                ch.lastActivity = now;
                if (ch.overflow)
                    reply("ERR toolong");
                else
                    handle(ch.line);
                lineWriter.flush();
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
    char buf[162];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, sizeof buf - 2, fmt, args);
    va_end(args);
    size_t len = n < 0 ? 0 : (static_cast<size_t>(n) < sizeof buf - 2 ? n : sizeof buf - 3);
    buf[len++] = '\r';
    buf[len++] = '\n';
    // Logs reveal state, so only channels with at least read access get them.
    // One write per line (see LineWriter).
    for (uint8_t i = 0; i < channelCount; ++i) {
        if (channels[i].level >= kLevelRead) channels[i].stream->write(reinterpret_cast<const uint8_t *>(buf), len);
    }
}

bool debugActive() { return active; }

void debugSetActive(bool on) { active = on; }

void debugApply(GamepadState &state) {
    if (active) state = serialState;
    effectiveState = state;
}

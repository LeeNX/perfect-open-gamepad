// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

// Perfect Open Gamepad (POG) proof of concept: one input layer, two outputs.
//
// Output policy: if the native "USB" port is connected to a host, reports go
// over USB; otherwise they go over BLE. BLE keeps advertising either way.
// Serial logs go to the "COM" port at 115200 baud.
// The on-board RGB LED (and optional LED ring) shows link status; see status_led.h.
// A serial debug console on "COM" can drive the outputs without wired inputs;
// see debug_console.h. Log lines start with "# ". The same console is
// available over BLE NUS (nus_console.h).

#include <Arduino.h>

#include "ble_output.h"
#include "board.h"
#include "debug_console.h"
#include "fw_update.h"
#include "gamepad_state.h"
#include "hosts.h"
#include "inputs.h"
#include "nus_console.h"
#include "ota_ble.h"
#include "print_fmt.h"
#include "settings.h"
#include "status_led.h"
#include "usb_output.h"

namespace {

enum class Output { None, Usb, Ble };

const char *outputName(Output o) {
    switch (o) {
        case Output::Usb: return "USB";
        case Output::Ble: return "BLE";
        default: return "none";
    }
}

constexpr uint32_t kPollIntervalMs = 2;  // ~500 Hz input scan
constexpr uint32_t kHeartbeatMs = 1000;  // resend unchanged state

GamepadState current;
GamepadState lastSent;
Output activeOutput = Output::None;
uint32_t lastSendMs = 0;
uint32_t lastPollMs = 0;
uint32_t reportsSent = 0;

LinkStatus toLinkStatus(Output o) {
    switch (o) {
        case Output::Usb: return LinkStatus::Usb;
        case Output::Ble: return LinkStatus::Ble;
        default: return LinkStatus::Waiting;
    }
}

// "outmode" setting: auto prefers USB when connected, otherwise BLE.
Output chooseOutput() {
    switch (settings().outMode) {
        case OutputMode::Usb: return usbOutputMounted() ? Output::Usb : Output::None;
        case OutputMode::Ble: return bleOutputConnected() ? Output::Ble : Output::None;
        default:
            if (usbOutputMounted()) return Output::Usb;
            if (bleOutputConnected()) return Output::Ble;
            return Output::None;
    }
}

void send(Output o, const GamepadState &s) {
    ++reportsSent;
    if (o == Output::Usb)
        usbOutputSend(s);
    else if (o == Output::Ble)
        bleOutputSend(s);
}

}  // namespace

uint32_t pocReportsSent() { return reportsSent; }

void setup() {
    // Room for a whole 600-byte console line (OTA DATA) while the loop is busy.
    // (During a flash erase even this can't help: send one line at a time.)
    Serial.setRxBufferSize(2048);
    Serial.begin(115200);
    delay(200);
    Serial.println("\n# POG PoC starting");

    settingsLoad();
    debugSetActive(settings().debugDefault);
    statusLedBegin();
    inputsBegin();
    usbOutputBegin();
    bleOutputBegin();
    debugConsoleAddChannel(Serial, kLevelAdmin, true);  // physical access: always admin
    nusConsoleBegin(settings().nusEnabled);             // after the gamepad: starts advertising
    hostsBegin();                                       // allow and ban lists, applied from loop()

    printTo(Serial, "# %s: advertising over BLE as \"%s\"; %s\n", POC_BOARD_NAME, settings().bleName,
            POC_USB_HID ? "USB HID on the native port" : "no USB HID on this board");
    printTo(Serial, "# debug console ready (HELP for commands), input source: %s\n", debugActive() ? "serial" : "gpio");
    printTo(Serial, "# firmware %s\n", fwVersion());
    fwBegin();  // last: a new firmware's trial starts once everything above is up
}

void loop() {
    debugConsolePoll();
    nusConsolePoll();

    uint32_t now = millis();
    fwPoll(now);
    bleOutputPoll(now);
    hostsPoll(now);
    otaBlePoll();
    if (now - lastPollMs < kPollIntervalMs) {
        return;
    }
    lastPollMs = now;

    inputsRead(current);
    debugApply(current);

    Output o = chooseOutput();
    bool outputChanged = o != activeOutput;
    if (outputChanged) {
        consoleLog("# output: %s -> %s", outputName(activeOutput), outputName(o));
        activeOutput = o;
    }

    statusLedUpdate(toLinkStatus(o), current, now);

    if (o == Output::None) {
        return;
    }

    if (outputChanged || current != lastSent || now - lastSendMs >= kHeartbeatMs) {
        // Per-input logs stay on "COM" only, to avoid flooding the BLE link.
        if (current != lastSent) {
            printTo(Serial, "# [%s] buttons=0x%02lx lx=%6d ly=%6d\n", outputName(o),
                    static_cast<unsigned long>(current.buttons), current.lx, current.ly);
        }
        send(o, current);
        lastSent = current;
        lastSendMs = now;
    }
}

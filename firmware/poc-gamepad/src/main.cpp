// Open Gamepad proof of concept: one input layer, two outputs.
//
// Output policy: if the native "USB" port is connected to a host, reports go
// over USB; otherwise they go over BLE. BLE keeps advertising either way.
// Serial logs go to the "COM" port at 115200 baud.

#include <Arduino.h>

#include "ble_output.h"
#include "gamepad_state.h"
#include "inputs.h"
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

constexpr uint32_t kPollIntervalMs = 2;       // ~500 Hz input scan
constexpr uint32_t kHeartbeatMs = 1000;       // resend unchanged state

GamepadState current;
GamepadState lastSent;
Output activeOutput = Output::None;
uint32_t lastSendMs = 0;
uint32_t lastPollMs = 0;

Output chooseOutput() {
    if (usbOutputMounted()) return Output::Usb;
    if (bleOutputConnected()) return Output::Ble;
    return Output::None;
}

void send(Output o, const GamepadState &s) {
    if (o == Output::Usb) usbOutputSend(s);
    else if (o == Output::Ble) bleOutputSend(s);
}

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("\nOpen Gamepad PoC starting");

    inputsBegin();
    usbOutputBegin();
    bleOutputBegin();

    Serial.println("Advertising over BLE as \"Open Gamepad PoC\"; USB HID on the native port");
}

void loop() {
    uint32_t now = millis();
    if (now - lastPollMs < kPollIntervalMs) {
        return;
    }
    lastPollMs = now;

    inputsRead(current);

    Output o = chooseOutput();
    bool outputChanged = o != activeOutput;
    if (outputChanged) {
        Serial.printf("Output: %s -> %s\n", outputName(activeOutput), outputName(o));
        activeOutput = o;
    }

    if (o == Output::None) {
        return;
    }

    if (outputChanged || current != lastSent || now - lastSendMs >= kHeartbeatMs) {
        if (current != lastSent) {
            Serial.printf("[%s] buttons=0x%02lx lx=%6d ly=%6d\n", outputName(o),
                          static_cast<unsigned long>(current.buttons), current.lx, current.ly);
        }
        send(o, current);
        lastSent = current;
        lastSendMs = now;
    }
}

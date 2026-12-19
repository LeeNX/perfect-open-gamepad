// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "usb_output.h"

#include "board.h"

#if !POC_USB_HID

// This board has no USB HID (board.h): the output is never mounted.
void usbOutputBegin() {}
bool usbOutputMounted() { return false; }
void usbOutputSend(const GamepadState &) {}

#else

#include <Arduino.h>
#include <USB.h>
#include <USBHID.h>

#ifndef POC_FW_BCD
#define POC_FW_BCD 0x0000
#endif

namespace {

// Our own HID gamepad, in place of the core's USBHIDGamepad, whose fixed
// descriptor declares 32 buttons, six 8-bit axes and a hat whatever is used:
// hosts then show all of them. This one declares what the board has, the same
// as over Bluetooth: six buttons, and X and Y as signed 16-bit values centred
// on 0 (the firmware's own -32767..32767, so no precision is lost).
//
// Report (ID 1): buttons (6 bits, 2 padding), x (int16 LE), y (int16 LE).
static_assert(kButtonCount == 6, "the USB report descriptor declares six buttons");
constexpr uint8_t kReportId = 1;
// clang-format off
const uint8_t kReportDescriptor[] = {
    0x05, 0x01,             // Usage Page (Generic Desktop)
    0x09, 0x05,             // Usage (Gamepad)
    0xA1, 0x01,             // Collection (Application)
    0x85, kReportId,        //   Report ID
    0x05, 0x09,             //   Usage Page (Button)
    0x19, 0x01,             //   Usage Minimum (1)
    0x29, 0x06,             //   Usage Maximum (6)
    0x15, 0x00,             //   Logical Minimum (0)
    0x25, 0x01,             //   Logical Maximum (1)
    0x75, 0x01,             //   Report Size (1)
    0x95, 0x06,             //   Report Count (6)
    0x81, 0x02,             //   Input (Data, Variable, Absolute)
    0x75, 0x02,             //   Report Size (2)
    0x95, 0x01,             //   Report Count (1)
    0x81, 0x03,             //   Input (Constant): padding to a byte
    0x05, 0x01,             //   Usage Page (Generic Desktop)
    0x09, 0x30,             //   Usage (X)
    0x09, 0x31,             //   Usage (Y)
    0x16, 0x01, 0x80,       //   Logical Minimum (-32767)
    0x26, 0xFF, 0x7F,       //   Logical Maximum (32767)
    0x75, 0x10,             //   Report Size (16)
    0x95, 0x02,             //   Report Count (2)
    0x81, 0x02,             //   Input (Data, Variable, Absolute)
    0xC0,                   // End Collection
};
// clang-format on

// Sent to the host as bytes, so cppcheck sees the members as unused.
struct __attribute__((packed)) Report {
    // cppcheck-suppress unusedStructMember
    uint8_t buttons;
    // cppcheck-suppress unusedStructMember
    int16_t x;
    // cppcheck-suppress unusedStructMember
    int16_t y;
};

class PogGamepad : public USBHIDDevice {
public:
    PogGamepad() { USBHID::addDevice(this, sizeof kReportDescriptor); }
    void begin() { hid.begin(); }
    bool send(const Report &r) { return hid.SendReport(kReportId, &r, sizeof r); }

    uint16_t _onGetDescriptor(uint8_t *buffer) override {
        memcpy(buffer, kReportDescriptor, sizeof kReportDescriptor);
        return sizeof kReportDescriptor;
    }

private:
    USBHID hid;
};

PogGamepad usbGamepad;
volatile bool mounted = false;

void onUsbEvent(void *, esp_event_base_t base, int32_t id, void *) {
    if (base != ARDUINO_USB_EVENTS) {
        return;
    }
    switch (id) {
        case ARDUINO_USB_STARTED_EVENT:
        case ARDUINO_USB_RESUME_EVENT: mounted = true; break;
        case ARDUINO_USB_STOPPED_EVENT:
        case ARDUINO_USB_SUSPEND_EVENT: mounted = false; break;
        default: break;
    }
}

}  // namespace

void usbOutputBegin() {
    USB.onEvent(onUsbEvent);
    USB.manufacturerName("Perfect Open Gamepad");
    USB.productName("POG PoC");
    // The last release, e.g. v0.0.1 as 0x0001 (USB's one version field). The
    // serial number is left to the core, which builds it from the board's MAC
    // address, the same as the Bluetooth serial number.
    USB.firmwareVersion(POC_FW_BCD);
    usbGamepad.begin();
    USB.begin();
}

bool usbOutputMounted() { return mounted; }

void usbOutputSend(const GamepadState &state) {
    if (!mounted) {
        return;
    }
    usbGamepad.send({static_cast<uint8_t>(state.buttons & 0x3F), state.lx, state.ly});
}

#endif  // POC_USB_HID

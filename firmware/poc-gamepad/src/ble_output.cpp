// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ble_output.h"

#include <BleGamepad.h>
#include <NimBLEDevice.h>
#include <esp_mac.h>
#include <math.h>

#include "fw_update.h"

#include "nus_console.h"
#include "settings.h"

namespace {

// Created in bleOutputBegin() so the name can come from settings. With NUS
// compiled in, advertising is held back until nusConsoleBegin() starts it.
BleGamepad *bleGamepad = nullptr;

// Device Information Service strings. The library keeps pointers to them, so
// they must outlive bleOutputBegin().
char serialNumber[13];  // the board's MAC address, as the USB serial number
constexpr const char *kHardwareRevision = POC_PROFILE_ID " " POC_CHIP;

// RSSI of each link, read in bleOutputPoll().
constexpr uint32_t kRssiIntervalMs = 500;
constexpr size_t kMaxPeers = 4;
BlePeerRssi peers[kMaxPeers];
size_t peerCount = 0;
uint32_t lastRssiMs = 0;
float weakestSmoothed = kRssiNone;

// The library's axis range is configured as 0..32767 below.
int16_t toBleAxis(int16_t v) { return static_cast<int16_t>((static_cast<int32_t>(v) + 32767) / 2); }

}  // namespace

void bleOutputBegin() {
    BleGamepadConfiguration config;
    config.setAutoReport(false);
    config.setControllerType(CONTROLLER_TYPE_GAMEPAD);
    config.setButtonCount(kButtonCount);
    config.setHatSwitchCount(0);
    // X and Y only: x, y, z, rx, ry, rz, slider1, slider2
    config.setWhichAxes(true, true, false, false, false, false, false, false);
    config.setAxesMin(0);
    config.setAxesMax(32767);
    // Device information, in place of the library's placeholders.
    uint8_t mac[6];
    esp_efuse_mac_get_default(mac);
    snprintf(serialNumber, sizeof serialNumber, "%02X%02X%02X%02X%02X%02X", mac[0], mac[1], mac[2], mac[3], mac[4],
             mac[5]);
    config.setModelNumber("POG PoC");
    config.setFirmwareRevision(fwVersion());
    config.setSoftwareRevision(fwVersion());
    config.setHardwareRevision(kHardwareRevision);
    config.setSerialNumber(serialNumber);
    bleGamepad = new BleGamepad(settings().bleName, "Perfect Open Gamepad", 100, POC_NUS_ENABLED);
    bleGamepad->begin(&config);
}

bool bleOutputConnected() { return bleGamepad && bleGamepad->isConnected(); }

void bleOutputSend(const GamepadState &state) {
    if (!bleOutputConnected()) {
        return;
    }
    for (uint8_t i = 0; i < kButtonCount; ++i) {
        if (state.buttons & (1UL << i)) {
            bleGamepad->press(i + 1);
        } else {
            bleGamepad->release(i + 1);
        }
    }
    bleGamepad->setLeftThumb(toBleAxis(state.lx), toBleAxis(state.ly));
    bleGamepad->sendReport();
}

void bleOutputPoll(uint32_t nowMs) {
    if (nowMs - lastRssiMs < kRssiIntervalMs) return;
    lastRssiMs = nowMs;
    peerCount = 0;
    NimBLEServer *server = NimBLEDevice::getServer();
    if (!server) return;
    int weakest = 0;
    for (uint16_t handle : server->getPeerDevices()) {
        if (peerCount >= kMaxPeers) break;
        BlePeerRssi &p = peers[peerCount++];
        NimBLEConnInfo info = server->getPeerInfoByHandle(handle);
        strlcpy(p.addr, info.getIdAddress().toString().c_str(), sizeof p.addr);
        int8_t rssi = 0;
        // 127 is the spec's "not available".
        p.rssi = (ble_gap_conn_rssi(handle, &rssi) == 0 && rssi != 127) ? rssi : kRssiNone;
        if (p.rssi != kRssiNone && (weakest == 0 || p.rssi < weakest)) weakest = p.rssi;
    }
    // Smooth the weakest link a little: single readings jump by several dB.
    if (weakest == 0)
        weakestSmoothed = kRssiNone;
    else if (weakestSmoothed == kRssiNone)
        weakestSmoothed = static_cast<float>(weakest);
    else
        weakestSmoothed += (static_cast<float>(weakest) - weakestSmoothed) * 0.3f;
}

size_t bleOutputPeers(BlePeerRssi *out, size_t max) {
    size_t n = peerCount < max ? peerCount : max;
    for (size_t i = 0; i < n; ++i) out[i] = peers[i];
    return n;
}

int bleOutputRssi() { return peerCount ? peers[0].rssi : kRssiNone; }

int bleOutputWeakestRssi() {
    return weakestSmoothed == kRssiNone ? kRssiNone : static_cast<int>(lroundf(weakestSmoothed));
}

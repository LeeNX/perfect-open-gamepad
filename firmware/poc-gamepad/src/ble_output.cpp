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
#include "status_led.h"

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

bool sinput = false;  // blemode sinput, fixed at start
uint8_t hostRgb[3] = {};
bool hostRgbNew = false;

// The generic gamepad's axis range is configured as 0..32767 below. SInput's
// is the signed range as it stands, up negative as for USB and SDL.
int16_t toBleAxis(int16_t v) { return static_cast<int16_t>((static_cast<int32_t>(v) + 32767) / 2); }

}  // namespace

void bleOutputBegin() {
    BleGamepadConfiguration config;
    config.setAutoReport(false);
    sinput = settings().bleMode == BleMode::SInput;
    if (sinput) {
        // SInput's fixed layout and IDs; buttons 1-4 are South, East, West
        // and North, 5-6 the shoulders. What SDL is told the pad has: the
        // left stick (x, y below), the player LED and RGB; no rumble motor,
        // touchpad or IMU.
        config.setGamepadMode(GamepadMode::SInput);
        config.setEnableRumble(false);
        config.setEnableTouchpad(false);
        config.setEnableSInputRGB(true);
    } else {
        config.setControllerType(CONTROLLER_TYPE_GAMEPAD);
        config.setButtonCount(kButtonCount);
        config.setHatSwitchCount(0);
        config.setAxesMin(0);
        config.setAxesMax(32767);
    }
    // X and Y only: x, y, z, rx, ry, rz, slider1, slider2
    config.setWhichAxes(true, true, false, false, false, false, false, false);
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
    if (sinput)
        bleGamepad->setLeftThumb(state.lx, state.ly);
    else
        bleGamepad->setLeftThumb(toBleAxis(state.lx), toBleAxis(state.ly));
    bleGamepad->sendReport();
}

void bleOutputPoll(uint32_t nowMs) {
    if (sinput && bleGamepad) {
        // What the host sent: its player number (1-based, 0 = none) goes to
        // the ring; the RGB colour is kept for RGB?.
        if (bleGamepad->isPlayerLedReceived()) statusLedSetPlayer(bleGamepad->getPlayerLedIndex());
        if (bleGamepad->isRgbReceived()) {
            hostRgb[0] = bleGamepad->getRgbRed();
            hostRgb[1] = bleGamepad->getRgbGreen();
            hostRgb[2] = bleGamepad->getRgbBlue();
            hostRgbNew = true;
        }
    }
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

bool bleOutputSInput() { return sinput; }

bool bleOutputHostRgb(uint8_t rgb[3], bool &received) {
    if (!sinput) return false;
    for (int i = 0; i < 3; ++i) rgb[i] = hostRgb[i];
    received = hostRgbNew;
    hostRgbNew = false;
    return true;
}

int bleOutputWeakestRssi() {
    return weakestSmoothed == kRssiNone ? kRssiNone : static_cast<int>(lroundf(weakestSmoothed));
}

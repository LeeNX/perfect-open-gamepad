// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ble_output.h"

#include <BleGamepad.h>
#include <NimBLEDevice.h>
#include <esp_mac.h>
#include <math.h>

#include "fw_update.h"

#include "debug_console.h"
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

// Connection events (connect, pairing, encryption, subscriptions, disconnect)
// for the console log. NimBLE calls the listener on its own task, so events
// are queued here and printed from bleOutputPoll() on the loop.
struct GapLog {
    uint8_t type;
    int16_t a, b, c;
};
constexpr size_t kGapLogMax = 32;
GapLog gapLog[kGapLogMax];
volatile size_t gapHead = 0, gapTail = 0;
volatile uint32_t gapDropped = 0;

void gapPush(uint8_t type, int a, int b = 0, int c = 0) {
    size_t next = (gapHead + 1) % kGapLogMax;
    if (next == gapTail) {
        ++gapDropped;
        return;
    }
    gapLog[gapHead] = {type, static_cast<int16_t>(a), static_cast<int16_t>(b), static_cast<int16_t>(c)};
    gapHead = next;
}

int onGapEvent(ble_gap_event *e, void *) {
    switch (e->type) {
        case BLE_GAP_EVENT_CONNECT: gapPush(e->type, e->connect.status, e->connect.conn_handle); break;
        case BLE_GAP_EVENT_DISCONNECT: gapPush(e->type, e->disconnect.reason, e->disconnect.conn.conn_handle); break;
        case BLE_GAP_EVENT_CONN_UPDATE: gapPush(e->type, e->conn_update.status, e->conn_update.conn_handle); break;
        case BLE_GAP_EVENT_ENC_CHANGE: gapPush(e->type, e->enc_change.status, e->enc_change.conn_handle); break;
        case BLE_GAP_EVENT_PASSKEY_ACTION: gapPush(e->type, e->passkey.params.action, e->passkey.conn_handle); break;
        case BLE_GAP_EVENT_SUBSCRIBE:
            gapPush(e->type, e->subscribe.attr_handle, e->subscribe.cur_notify | (e->subscribe.cur_indicate << 1),
                    e->subscribe.reason);
            break;
        case BLE_GAP_EVENT_MTU: gapPush(e->type, e->mtu.value, e->mtu.conn_handle); break;
        case BLE_GAP_EVENT_IDENTITY_RESOLVED: gapPush(e->type, e->identity_resolved.conn_handle); break;
        case BLE_GAP_EVENT_REPEAT_PAIRING: gapPush(e->type, e->repeat_pairing.conn_handle); break;
        case BLE_GAP_EVENT_PARING_COMPLETE:
            gapPush(e->type, e->pairing_complete.status, e->pairing_complete.conn_handle);
            break;
        default: break;
    }
    return 0;
}

void gapLogPrint() {
    while (gapTail != gapHead) {
        GapLog g = gapLog[gapTail];
        gapTail = (gapTail + 1) % kGapLogMax;
        switch (g.type) {
            case BLE_GAP_EVENT_CONNECT:
                consoleLog("# ble: connect status=%d conn=%d", g.a, g.b);
                // SInput: the library leaves its report characteristics
                // readable without encryption (for Windows' generic HID
                // driver), so a Mac never gets refused, never pairs, and
                // stalls. Ask the host to pair (a security request): it pairs,
                // or with a bonded host the link is encrypted with its keys.
                if (sinput && g.a == 0) {
                    int rc = 0;
                    bool ok = NimBLEDevice::startSecurity(static_cast<uint16_t>(g.b), &rc);
                    consoleLog("# ble: asked conn=%d to pair: %s rc=%d", g.b, ok ? "ok" : "failed", rc);
                }
                break;
            case BLE_GAP_EVENT_DISCONNECT: consoleLog("# ble: disconnect reason=0x%03x conn=%d", g.a, g.b); break;
            case BLE_GAP_EVENT_CONN_UPDATE: consoleLog("# ble: conn params status=%d conn=%d", g.a, g.b); break;
            case BLE_GAP_EVENT_ENC_CHANGE: consoleLog("# ble: encryption status=%d conn=%d", g.a, g.b); break;
            case BLE_GAP_EVENT_PASSKEY_ACTION: consoleLog("# ble: passkey action=%d conn=%d", g.a, g.b); break;
            case BLE_GAP_EVENT_SUBSCRIBE:
                consoleLog("# ble: subscribe handle=%d notify=%d indicate=%d reason=%d", g.a, g.b & 1, (g.b >> 1) & 1,
                           g.c);
                break;
            case BLE_GAP_EVENT_MTU: consoleLog("# ble: mtu=%d conn=%d", g.a, g.b); break;
            case BLE_GAP_EVENT_IDENTITY_RESOLVED: consoleLog("# ble: identity resolved conn=%d", g.a); break;
            case BLE_GAP_EVENT_REPEAT_PAIRING: consoleLog("# ble: repeat pairing conn=%d", g.a); break;
            case BLE_GAP_EVENT_PARING_COMPLETE:
                consoleLog("# ble: pairing complete status=%d conn=%d", g.a, g.b);
                break;
            default: break;
        }
    }
    if (gapDropped) {
        consoleLog("# ble: %lu events not logged (queue full)", static_cast<unsigned long>(gapDropped));
        gapDropped = 0;
    }
}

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
    // The library brings the stack up on its own task, after bleOutputBegin(),
    // and starting the stack clears GAP listeners: register once it is up.
    static bool listening = false;
    if (!listening && NimBLEDevice::isInitialized() && NimBLEDevice::getServer()) {
        listening = NimBLEDevice::setCustomGapHandler(onGapEvent);
        if (listening) consoleLog("# ble: logging connection events");
    }
    gapLogPrint();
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

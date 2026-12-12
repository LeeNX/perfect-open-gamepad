// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ota_ble.h"

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <string.h>

#include "debug_console.h"
#include "fw_update.h"
#include "print_fmt.h"

namespace {

// Largest packet: an ATT write fills at most MTU - 3 bytes (MTU up to 517).
constexpr size_t kPacketMax = 514;
constexpr size_t kQueueDepth = 64;  // about 16 KB at 250-byte packets; the sender keeps less in flight

struct Packet {
    uint16_t len;
    uint8_t data[kPacketMax];
};

QueueHandle_t queue = nullptr;
NimBLECharacteristic *dataChar = nullptr;
volatile bool overflow = false;
// Counters for OTA? (reset at each OTA BEGIN via otaBleTune). Written by the
// BLE host task, read by the loop: aligned 32-bit values, so reads are whole.
uint32_t packets = 0, drops = 0;
uint32_t maxQueued = 0, notifyFails = 0;
uint32_t lastAcked = 0;
uint32_t lastDataMs = 0;
constexpr uint32_t kAckIdleMs = 20;  // acknowledge a partial block once data pauses this long
uint32_t lastGapNotify = 0;
uint32_t gaps = 0;

// [next expected offset: uint32 LE][flags: 1 = gap, resend from next]
void notifyNext(uint32_t next, bool gap = false) {
    if (!dataChar) return;
    uint8_t v[5] = {static_cast<uint8_t>(next), static_cast<uint8_t>(next >> 8), static_cast<uint8_t>(next >> 16),
                    static_cast<uint8_t>(next >> 24), static_cast<uint8_t>(gap ? 1 : 0)};
    dataChar->setValue(v, sizeof v);
    if (!dataChar->notify()) ++notifyFails;
    lastAcked = next;
}

class DataCallbacks : public NimBLECharacteristicCallbacks {
    // Runs on the BLE host task: only queue the packet; the loop writes flash.
    void onWrite(NimBLECharacteristic *c, NimBLEConnInfo &info) override {
        if (!info.isEncrypted() || !otaReceiving()) return;
        NimBLEAttValue v = c->getValue();
        if (v.size() < 5 || v.size() > kPacketMax) return;
        static Packet p;  // host task only
        p.len = static_cast<uint16_t>(v.size());
        memcpy(p.data, v.data(), v.size());
        // Wait briefly when full (flow control); a packet still dropped is
        // detected as a gap by the loop and resent by the sender.
        ++packets;
        if (xQueueSend(queue, &p, pdMS_TO_TICKS(200)) != pdTRUE) {
            overflow = true;
            ++drops;
        }
    }
};

DataCallbacks callbacks;

}  // namespace

void otaBleBegin() {
    NimBLEServer *server = NimBLEDevice::getServer();
    if (!server || dataChar) return;
    queue = xQueueCreate(kQueueDepth, sizeof(Packet));
    if (!queue) {
        Serial.println("# firmware: no memory for the Bluetooth update queue");
        return;
    }
    NimBLEService *svc = server->createService(kOtaBleServiceUuid);
    dataChar = svc->createCharacteristic(kOtaBleDataUuid, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR |
                                                              NIMBLE_PROPERTY::WRITE_ENC | NIMBLE_PROPERTY::NOTIFY);
    dataChar->setCallbacks(&callbacks);
    // Registered with the GATT server when advertising (re)starts the server.
}

void otaBlePoll() {
    if (!queue) return;
    static Packet p;
    uint32_t next = 0;
    uint32_t queued = uxQueueMessagesWaiting(queue);
    if (queued > maxQueued) maxQueued = queued;
    bool any = false;
    // Bounded work per loop, so inputs keep being read during an update.
    for (int i = 0; i < 8 && xQueueReceive(queue, &p, 0) == pdTRUE; ++i) {
        any = true;
        uint32_t offset = p.data[0] | (p.data[1] << 8) | (p.data[2] << 16) | (static_cast<uint32_t>(p.data[3]) << 24);
        const char *err = otaWrite(offset, p.data + 4, p.len - 4, next);
        if (err && strcmp(err, "offset") != 0) {
            consoleLog("# firmware: Bluetooth update data refused: %s", err);
            break;
        }
        if (err) {
            // Out of order (a dropped packet): tell the sender where to resume,
            // at most every 100 ms while the stale packets drain.
            ++gaps;
            if (millis() - lastGapNotify > 100) {
                notifyNext(next, true);
                lastGapNotify = millis();
            }
        }
    }
    if (overflow) {
        overflow = false;
        if (otaReceiving()) notifyNext(otaPosition(), true);
    }
    // Acknowledge every kOtaBleAckBytes, or when data pauses (the sender is
    // waiting): not per packet, which would crowd the link with notifications.
    if (any) lastDataMs = millis();
    if (otaReceiving()) {
        uint32_t pos = otaPosition();
        if (pos != lastAcked && (pos - lastAcked >= kOtaBleAckBytes ||
                                 (uxQueueMessagesWaiting(queue) == 0 && millis() - lastDataMs >= kAckIdleMs)))
            notifyNext(pos);
    } else {
        lastAcked = 0;
    }
}

void otaBleTune() {
    packets = 0;
    drops = 0;
    maxQueued = 0;
    notifyFails = 0;
    gaps = 0;
    NimBLEServer *server = NimBLEDevice::getServer();
    if (!server) return;
    for (uint16_t h : server->getPeerDevices()) {
        // 15 ms interval (Apple's minimum), no latency, 4 s timeout; 251-byte link-layer packets.
        server->updateConnParams(h, 12, 12, 0, 400);
        server->setDataLen(h, 251);
    }
}

void otaBleDescribe(Print &out) {
    printTo(out, " ble=%lu/%lu/%lu/%lu/%lu", static_cast<unsigned long>(packets), static_cast<unsigned long>(maxQueued),
            static_cast<unsigned long>(drops), static_cast<unsigned long>(gaps),
            static_cast<unsigned long>(notifyFails));
    NimBLEServer *server = NimBLEDevice::getServer();
    if (server && !server->getPeerDevices().empty()) {
        NimBLEConnInfo info = server->getPeerInfoByHandle(server->getPeerDevices().front());
        printTo(out, " itvl=%.2f mtu=%u", info.getConnInterval() * 1.25f, info.getMTU());
    }
}

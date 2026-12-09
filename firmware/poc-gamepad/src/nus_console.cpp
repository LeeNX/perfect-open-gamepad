// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "nus_console.h"

#if POC_NUS_ENABLED

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <NuSerial.hpp>
#include <algorithm>

#include "debug_console.h"
#include "ota_ble.h"
#include "settings.h"

namespace {

// Nordic UART Service UUID, advertised in the scan response.
constexpr const char *kNusUuid = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
// Short name for the scan response; must stay <= 11 characters to fit next
// to the 128-bit NUS UUID. The full device name is unaffected.
constexpr const char *kScanName = "POG PoC";
constexpr uint32_t kGreetDelayMs = 500;

bool nusStarted = false;

void sendLine(const char *text, size_t len) { NuSerial.write(reinterpret_cast<const uint8_t *>(text), len); }
size_t lastSubscribers = 0;
uint32_t greetAt = 0;  // 0 = no greeting pending

// True only when every BLE connection is encrypted. NUS cannot tell which
// connection sent a line, so a PIN is accepted only if no link could expose it.
bool nusLinkSecure() {
    NimBLEServer *server = NimBLEDevice::getServer();
    if (!server) return false;
    std::vector<uint16_t> peers = server->getPeerDevices();
    if (peers.empty()) return false;
    for (uint16_t handle : peers) {
        if (!server->getPeerInfoByHandle(handle).isEncrypted()) return false;
    }
    return true;
}

}  // namespace

void nusConsoleBegin(bool enabled) {
    // The gamepad initialises NimBLE on its own task; wait for the server.
    uint32_t start = millis();
    while (NimBLEDevice::getServer() == nullptr) {
        if (millis() - start > 5000) {
            Serial.println("# NUS: BLE server not ready, NUS disabled");
            return;
        }
        delay(10);
    }

    NimBLEAdvertising *adv = NimBLEDevice::getServer()->getAdvertising();
    if (!enabled) {
        // The gamepad held back advertising for NUS; start it on its own.
        adv->start();
        Serial.println("# NUS console disabled (setting nus=0)");
        return;
    }

    // false = register the service but leave advertising to us.
    NuSerial.start(false);
    nusStarted = true;
    otaBleBegin();  // fast data path for firmware updates; control stays on the console

    adv->enableScanResponse(true);
    if (!adv->addServiceUUID(kNusUuid)) {
        Serial.println("# NUS: service UUID did not fit the advertising data");
    }
    if (!adv->setName(kScanName)) {
        Serial.println("# NUS: scan-response name did not fit");
    }
    // Advertise the gamepad and NUS together.
    adv->start();

    debugConsoleAddChannel(NuSerial, settings().nusDefault, false, nusLinkSecure);
    Serial.println("# NUS console enabled");
}

void nusConsolePoll() {
    if (!nusStarted) return;
    // No subscribe callback on the NuSerial singleton, so poll the count.
    // Greet after a short delay so the client's notify handler is attached.
    size_t subs = NuSerial.subscriberCount();
    if (subs == 0) {
        if (lastSubscribers > 0) {
            Serial.println("# NUS: all subscribers gone");
            debugConsoleResetLevel(NuSerial);
        }
        greetAt = 0;
    } else if (subs > lastSubscribers) {
        // A new client: drop any level granted to an earlier one.
        debugConsoleResetLevel(NuSerial);
        greetAt = millis() + kGreetDelayMs;
        if (greetAt == 0) greetAt = 1;
        Serial.println("# NUS: subscriber connected");
    } else if (greetAt != 0 && static_cast<int32_t>(millis() - greetAt) >= 0) {
        greetAt = 0;
        // One write per line: each write is a notification (see debug_console.cpp).
        // Not NuSerial.printf: it also sends the string's closing NUL, which
        // then starts the next line and hid the reply that followed.
        char line[64];
        int n = snprintf(line, sizeof line, "hello %s %d\n", kProfileId, kProtoVersion);
        if (n > 0) sendLine(line, std::min(static_cast<size_t>(n), sizeof line - 1));
        static const char kGreeting[] = "# POG PoC console. Send HELP for commands.\n";
        sendLine(kGreeting, sizeof kGreeting - 1);
    }
    lastSubscribers = subs;
}

#else

void nusConsoleBegin(bool) {}
void nusConsolePoll() {}

#endif

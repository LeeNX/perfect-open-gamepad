// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "fw_update.h"

#include <Preferences.h>
#include <esp_ota_ops.h>
#include <mbedtls/base64.h>
#include <mbedtls/sha256.h>
#include <string.h>

#include "debug_console.h"
#include "fw_marker.h"
#include "print_fmt.h"
#include "slots.h"

#ifndef POC_FW_VERSION
#define POC_FW_VERSION "unknown"
#endif

// The identity marker (lib/fw_marker), kept in the image: fwVersion() reads it.
extern "C" __attribute__((used)) const char kPogFwMarker[] = "POGFW1:" POC_PROFILE_ID ":" POC_CHIP ":" POC_FW_VERSION;

// Arduino marks a new firmware as good at start-up unless this returns true;
// we decide after the trial instead (fwPoll).
extern "C" bool verifyRollbackLater() { return true; }

namespace {

constexpr const char *kNvsNamespace = "ogfw";
constexpr uint32_t kOtaIdleMs = 30000;  // abandon an update with no data for this long

// --- Trial and rollback state ---
bool onTrial = false;
bool trialDone = false;
bool rolledBack = false;
int runningSlot = -1;

// --- Update in progress ---
enum class OtaState { Idle, Receiving, Ready };
OtaState otaState = OtaState::Idle;
const esp_partition_t *otaTarget = nullptr;
esp_ota_handle_t otaHandle = 0;
uint32_t otaSize = 0;
bool otaOverBle = false;  // the update came over the Bluetooth console
uint32_t otaReceived = 0;
uint32_t otaLastMs = 0;
uint8_t otaExpectedSha[32];
fwmarker::Scanner otaMarker;
int otaReadySlot = -1;

FwEvent lastEvent = FwEvent::None;
uint32_t lastEventMs = 0;
void setEvent(FwEvent e) {
    lastEvent = e;
    lastEventMs = millis();
}

void prefsPutInt(const char *key, int v) {
    Preferences p;
    if (p.begin(kNvsNamespace, false)) {
        p.putInt(key, v);
        p.end();
    }
}

int prefsGetInt(const char *key, int def) {
    Preferences p;
    if (!p.begin(kNvsNamespace, true)) return def;
    int v = p.isKey(key) ? p.getInt(key, def) : def;
    p.end();
    return v;
}

void recordSlotVersion(int slot, const char *version) {
    if (slot < 0) return;
    char key[16];  // room for any int, though slots are 0 and 1
    snprintf(key, sizeof key, "v%d", slot);
    Preferences p;
    if (p.begin(kNvsNamespace, false)) {
        if (!p.isKey(key) || p.getString(key, "") != version) p.putString(key, version);
        p.end();
    }
}

String slotVersion(int slot) {
    char key[16];  // room for any int, though slots are 0 and 1
    snprintf(key, sizeof key, "v%d", slot);
    Preferences p;
    if (!p.begin(kNvsNamespace, true)) return "unknown";
    String v = p.isKey(key) ? p.getString(key, "unknown") : String("unknown");
    p.end();
    return v;
}

bool parseHex32(const char *hex, uint8_t out[32]) {
    if (strlen(hex) != 64) return false;
    for (int i = 0; i < 32; ++i) {
        unsigned v = 0;
        for (int k = 0; k < 2; ++k) {
            char c = hex[2 * i + k];
            v <<= 4;
            if (c >= '0' && c <= '9')
                v |= c - '0';
            else if (c >= 'a' && c <= 'f')
                v |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F')
                v |= c - 'A' + 10;
            else
                return false;
        }
        out[i] = static_cast<uint8_t>(v);
    }
    return true;
}

void otaReset() {
    if (otaState == OtaState::Receiving) {
        esp_ota_abort(otaHandle);
    }
    otaState = OtaState::Idle;
    otaTarget = nullptr;
    otaHandle = 0;
    otaSize = otaReceived = 0;
    otaReadySlot = -1;
    otaMarker.reset();
}

}  // namespace

const char *fwVersion() { return kPogFwMarker + sizeof("POGFW1:" POC_PROFILE_ID ":" POC_CHIP ":") - 1; }

void fwBegin() {
    const esp_partition_t *running = esp_ota_get_running_partition();
    runningSlot = slotIndex(running);
    esp_ota_img_states_t state;
    onTrial = esp_ota_get_state_partition(running, &state) == ESP_OK && state == ESP_OTA_IMG_PENDING_VERIFY;

    // "want" is the slot an update or BOOT selected. Running anything else
    // means the bootloader went back: the new firmware failed its trial.
    int want = prefsGetInt("want", -1);
    if (want >= 0 && want != runningSlot) {
        rolledBack = true;
        consoleLog("# firmware: slot %d failed its trial; rolled back to slot %d (%s)", want, runningSlot, fwVersion());
        setEvent(FwEvent::RolledBack);
        prefsPutInt("want", -1);
    }

    if (onTrial) {
        consoleLog("# firmware: %s on trial in slot %d; kept after %lu s without a crash or hang", fwVersion(),
                   runningSlot, static_cast<unsigned long>(kTrialMs / 1000));
        enableLoopWDT();  // a hang now panics, restarts, and rolls back
    } else {
        recordSlotVersion(runningSlot, fwVersion());
    }
}

void fwPoll(uint32_t now) {
#ifdef POC_TEST_CRASH_MS
    // Test build only: a firmware that always fails, to exercise rollback.
    if (now > POC_TEST_CRASH_MS) {
        Serial.println("# firmware: test build crashing on purpose (POC_TEST_CRASH_MS)");
        Serial.flush();
        abort();
    }
#endif
#ifdef POC_TEST_HANG_MS
    // Test build only: a firmware that hangs, to exercise the trial's watchdog.
    if (now > POC_TEST_HANG_MS) {
        Serial.println("# firmware: test build hanging on purpose (POC_TEST_HANG_MS)");
        for (;;) {
        }
    }
#endif
    if (onTrial && !trialDone && now >= kTrialMs) {
        if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
            trialDone = true;
            onTrial = false;
            disableLoopWDT();
            prefsPutInt("want", -1);
            recordSlotVersion(runningSlot, fwVersion());
            consoleLog("# firmware: %s passed its trial; kept in slot %d", fwVersion(), runningSlot);
            setEvent(FwEvent::Kept);
        }
    }
    if (otaState == OtaState::Receiving && now - otaLastMs > kOtaIdleMs) {
        consoleLog("# firmware: update abandoned (no data for %lu s)", static_cast<unsigned long>(kOtaIdleMs / 1000));
        otaReset();
        setEvent(FwEvent::Failed);
    }
}

void fwDescribe(Print &out) {
    const esp_partition_t *running = esp_ota_get_running_partition();
    uint32_t now = millis();
    uint32_t trialLeft = onTrial && now < kTrialMs ? kTrialMs - now : 0;
    printTo(out, "FW version=%s profile=%s chip=%s slot=%d state=%s trial_ms=%lu rollback=%d", fwVersion(),
            POC_PROFILE_ID, POC_CHIP, runningSlot, slotStateName(running), static_cast<unsigned long>(trialLeft),
            rolledBack ? 1 : 0);
    for (int i = 0; i < slotCount(); ++i) printTo(out, " %d=%s", i, slotVersion(i).c_str());
    out.print('\n');
}

const char *otaBegin(uint32_t size, const char *sha256Hex, bool overBluetooth) {
    if (onTrial) return "trial";  // the other slot is the fallback
    if (otaState == OtaState::Receiving) return "busy";
    otaReset();
    if (!parseHex32(sha256Hex, otaExpectedSha)) return "args";
    const esp_partition_t *target = esp_ota_get_next_update_partition(nullptr);
    if (!target) return "no_slot";
    if (size < 1024 || size > target->size) return "size";
    if (esp_ota_begin(target, OTA_WITH_SEQUENTIAL_WRITES, &otaHandle) != ESP_OK) return "begin";
    otaTarget = target;
    otaSize = size;
    otaOverBle = overBluetooth;
    otaReceived = 0;
    otaLastMs = millis();
    otaState = OtaState::Receiving;
    consoleLog("# firmware: receiving %lu bytes for slot %d", static_cast<unsigned long>(size), slotIndex(target));
    return nullptr;
}

const char *otaData(uint32_t offset, const char *b64, uint32_t &next) {
    if (otaState != OtaState::Receiving) return "notactive";
    uint8_t buf[kOtaChunkMax];
    size_t n = 0;
    size_t len = strlen(b64);
    if (len > ((kOtaChunkMax + 2) / 3) * 4 ||
        mbedtls_base64_decode(buf, sizeof buf, &n, reinterpret_cast<const unsigned char *>(b64), len) != 0 || n == 0)
        return "data";
    return otaWrite(offset, buf, n, next);
}

const char *otaWrite(uint32_t offset, const uint8_t *buf, size_t n, uint32_t &next) {
    if (otaState != OtaState::Receiving) return "notactive";
    otaLastMs = millis();
    next = otaReceived;
    // Data the board already has (a resend after a lost reply): accept again.
    if (offset + n <= otaReceived) return nullptr;
    if (offset != otaReceived) return "offset";
    if (otaReceived + n > otaSize) return "size";
    esp_err_t err = esp_ota_write(otaHandle, buf, n);
    if (err != ESP_OK) {
        otaReset();
        // ESP-IDF checks the image header in the first chunk: not an ESP32 app.
        return err == ESP_ERR_OTA_VALIDATE_FAILED ? "image" : "write";
    }
    otaMarker.feed(buf, n);
    otaReceived += n;
    next = otaReceived;
    return nullptr;
}

bool otaReceiving() { return otaState == OtaState::Receiving; }

uint32_t otaPosition() { return otaReceived; }

const char *otaSum(uint32_t offset, uint32_t len, uint8_t out[32]) {
    if (otaState != OtaState::Receiving || !otaTarget) return "notactive";
    if (offset + len > otaReceived || offset + len < offset) return "range";
    mbedtls_sha256_context c;
    mbedtls_sha256_init(&c);
    mbedtls_sha256_starts(&c, 0);
    uint8_t buf[512];
    for (uint32_t done = 0; done < len;) {
        uint32_t n = len - done < sizeof buf ? len - done : sizeof buf;
        if (esp_partition_read(otaTarget, offset + done, buf, n) != ESP_OK) {
            mbedtls_sha256_free(&c);
            return "read";
        }
        mbedtls_sha256_update(&c, buf, n);
        done += n;
    }
    mbedtls_sha256_finish(&c, out);
    mbedtls_sha256_free(&c);
    return nullptr;
}

const char *otaEndChecked(int &slot);

const char *otaEnd(int &slot) {
    if (otaState != OtaState::Receiving) return "notactive";
    const char *err = otaEndChecked(slot);
    setEvent(err ? FwEvent::Failed : FwEvent::Ready);
    return err;
}

const char *otaEndChecked(int &slot) {
    if (otaReceived != otaSize) return "size";
    // Hash what is actually in flash (what the bootloader will run), read back
    // now, rather than a hash kept up while the data arrived.
    uint8_t sha[32];
    const char *sumErr = otaSum(0, otaSize, sha);
    otaState = OtaState::Idle;  // esp_ota_end/abort below closes the handle
    if (sumErr || memcmp(sha, otaExpectedSha, sizeof sha) != 0) {
        esp_ota_abort(otaHandle);
        otaReset();
        return "hash";
    }
    if (!otaMarker.found() || strcmp(otaMarker.marker().profile, POC_PROFILE_ID) != 0 ||
        strcmp(otaMarker.marker().chip, POC_CHIP) != 0) {
        esp_ota_abort(otaHandle);
        otaReset();
        return "image";  // not this project's firmware for this board
    }
    // esp_ota_end verifies the image (headers, chip, segments, appended hash).
    if (esp_ota_end(otaHandle) != ESP_OK) {
        otaReset();
        return "image";
    }
    if (esp_ota_set_boot_partition(otaTarget) != ESP_OK) {
        otaReset();
        return "image";
    }
    slot = slotIndex(otaTarget);
    recordSlotVersion(slot, otaMarker.marker().version);
    prefsPutInt("want", slot);
    consoleLog("# firmware: %s ready in slot %d; restarting to try it", otaMarker.marker().version, slot);
    otaState = OtaState::Ready;
    otaReadySlot = slot;
    return nullptr;
}

void otaAbort() {
    if (otaState == OtaState::Receiving) {
        consoleLog("# firmware: update aborted");
        setEvent(FwEvent::Failed);
    }
    otaReset();
}

uint32_t otaTotal() { return otaSize; }

bool otaOverBluetooth() { return otaOverBle; }

bool fwOnTrial() { return onTrial && !trialDone; }

uint32_t fwTrialLeftMs(uint32_t now) { return fwOnTrial() && now < kTrialMs ? kTrialMs - now : 0; }

FwEvent fwLastEvent(uint32_t &atMs) {
    atMs = lastEventMs;
    return lastEvent;
}

void otaDescribe(Print &out) {
    switch (otaState) {
        case OtaState::Receiving:
            printTo(out, "OTA receiving %lu/%lu", static_cast<unsigned long>(otaReceived),
                    static_cast<unsigned long>(otaSize));
            break;
        case OtaState::Ready: printTo(out, "OTA ready slot=%d", otaReadySlot); break;
        default: out.print("OTA idle");
    }
}

const char *fwBootSlot(int idx, bool wipe) {
    if (otaState == OtaState::Receiving) return "busy";
    const char *err = slotsSetBoot(idx, wipe);
    if (err) return err;
    if (idx != runningSlot) prefsPutInt("want", idx);
    return nullptr;
}

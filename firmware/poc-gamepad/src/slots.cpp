// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "slots.h"

#include <esp_ota_ops.h>
#include <stdio.h>
#include <string.h>

const esp_partition_t *slotPartition(int idx) {
    if (idx < 0 || idx > 15) return nullptr;
    return esp_partition_find_first(
        ESP_PARTITION_TYPE_APP, static_cast<esp_partition_subtype_t>(ESP_PARTITION_SUBTYPE_APP_OTA_MIN + idx), nullptr);
}

int slotCount() {
    int n = 0;
    while (slotPartition(n)) n++;
    return n;
}

int slotIndex(const esp_partition_t *p) {
    if (!p || p->type != ESP_PARTITION_TYPE_APP) return -1;
    if (p->subtype < ESP_PARTITION_SUBTYPE_APP_OTA_MIN || p->subtype > ESP_PARTITION_SUBTYPE_APP_OTA_MAX) return -1;
    return static_cast<int>(p->subtype) - ESP_PARTITION_SUBTYPE_APP_OTA_MIN;
}

const char *slotStateName(const esp_partition_t *p) {
    esp_ota_img_states_t s;
    if (esp_ota_get_state_partition(p, &s) != ESP_OK) return "none";
    switch (s) {
        case ESP_OTA_IMG_NEW: return "new";
        case ESP_OTA_IMG_PENDING_VERIFY: return "pending";
        case ESP_OTA_IMG_VALID: return "valid";
        case ESP_OTA_IMG_INVALID: return "invalid";
        case ESP_OTA_IMG_ABORTED: return "aborted";
        default: return "undefined";
    }
}

namespace {

// Copy s into out (n bytes) as one token: spaces, '/' and '=' become '_'.
void token(const char *s, char *out, size_t n) {
    size_t i = 0;
    for (; s && s[i] && i < n - 1; i++) {
        unsigned char ch = static_cast<unsigned char>(s[i]);
        out[i] = (ch == ' ' || ch == '/' || ch == '=' || ch < 0x21) ? '_' : s[i];
    }
    out[i] = '\0';
    if (!i && n > 1) {
        out[0] = '-';
        out[1] = '\0';
    }
}

}  // namespace

void slotsDescribe(char *buf, size_t len) {
    size_t used = 0;
    int w = snprintf(buf, len, "running=%d boot=%d count=%d", slotIndex(esp_ota_get_running_partition()),
                     slotIndex(esp_ota_get_boot_partition()), slotCount());
    if (w > 0) used = static_cast<size_t>(w) < len ? static_cast<size_t>(w) : len - 1;
    for (int i = 0; used < len - 1; i++) {
        const esp_partition_t *p = slotPartition(i);
        if (!p) break;
        esp_app_desc_t d;
        uint8_t sha[32];
        if (esp_ota_get_partition_description(p, &d) != ESP_OK || esp_partition_get_sha256(p, sha) != ESP_OK) {
            w = snprintf(buf + used, len - used, " %d=empty", i);
        } else {
            char hex[65], proj[33], ver[33];
            for (int k = 0; k < 32; k++) snprintf(hex + 2 * k, 3, "%02x", sha[k]);
            token(d.project_name, proj, sizeof proj);
            token(d.version, ver, sizeof ver);
            w = snprintf(buf + used, len - used, " %d=%s/%s/%s/%s", i, hex, slotStateName(p), proj, ver);
        }
        if (w <= 0) break;
        used += static_cast<size_t>(w) < len - used ? static_cast<size_t>(w) : len - used - 1;
    }
}

const char *slotsSetBoot(int idx, bool wipe) {
    const esp_partition_t *p = slotPartition(idx);
    if (!p) return "no_such_slot";
    esp_app_desc_t d;
    if (esp_ota_get_partition_description(p, &d) != ESP_OK) return "slot_empty";
    // Verify the whole image first, then wipe, then switch: any error leaves
    // both the settings and the boot slot alone.
    uint8_t sha[32];
    if (esp_partition_get_sha256(p, sha) != ESP_OK) return "image_invalid";
    if (wipe) {
        const esp_partition_t *nvs =
            esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_NVS, "nvs");
        if (!nvs || esp_partition_erase_range(nvs, 0, nvs->size) != ESP_OK) return "nvs_erase_failed";
    }
    if (esp_ota_set_boot_partition(p) != ESP_OK) return "image_invalid";
    return nullptr;
}

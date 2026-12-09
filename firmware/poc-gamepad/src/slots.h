// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <esp_partition.h>
#include <stddef.h>

// OTA app slots: query and switch. Ported from the ESP32 BLE Gamepad HIL
// (firmware/include/hil_slots.h), so SLOTS? and BOOT reply exactly as the HIL's do.
//
// slotsDescribe() fills one line body:
//
//   running=<n> boot=<n> count=<n> <i>=<sha256>/<state>/<project>/<version> ... | <i>=empty
//
// <state> is the bootloader's view of the slot: new, pending (on trial), valid,
// invalid, aborted (failed its trial), undefined (flashed by esptool) or none.
// <project>/<version> come from the image's ESP-IDF app description; for an
// Arduino build that is the core's "arduino-lib-builder" and its build id, so
// FW? (fw_update.h) gives this firmware's own version per slot.
// Reading each slot's SHA-256 verifies the whole image: a few hundred ms.

// Room for the line with a few slots (144 bytes each) plus the head.
constexpr size_t kSlotsLineMax = 640;

const esp_partition_t *slotPartition(int idx);  // nullptr if there is no such slot
int slotCount();
int slotIndex(const esp_partition_t *p);  // -1 if not an OTA slot
const char *slotStateName(const esp_partition_t *p);
void slotsDescribe(char *buf, size_t len);

// Select the slot the next boot starts, after verifying its image; wipe erases
// NVS (settings and bonds) first. nullptr on success, else an error token:
// no_such_slot, slot_empty, image_invalid, nvs_erase_failed.
const char *slotsSetBoot(int idx, bool wipe);

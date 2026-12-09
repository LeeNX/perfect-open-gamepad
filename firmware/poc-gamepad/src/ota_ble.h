// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <stdint.h>

// Fast Bluetooth data path for firmware updates (docs/firmware-updates.md).
//
// The update is still started, finished and checked with the console commands
// (OTA BEGIN / END / ABORT / OTA?, admin level). Only the image data takes this
// path: one GATT characteristic in our own service,
//
//   service   3d8a7fa9-d019-4ea3-b79e-f7910a0287f9  "POG firmware update"
//   data      5d31102c-4701-4c30-9561-668b107a9609  write, write without response, notify
//
// Each write is one packet: [offset: uint32 little-endian][image bytes]. Writes
// without response go several per connection interval, unlike the NUS console,
// whose receive characteristic only takes writes with response. Writing needs an
// encrypted (paired) link, and data is only accepted while an update started
// from the console is in progress.
//
// The board notifies [next expected offset: uint32 LE][flags: uint8] every
// kOtaBleAckBytes, and when data pauses for 20 ms; flags bit 0 ("gap") means a
// packet was lost or out of order, so the sender resends from that offset. The
// sender keeps a bounded number of bytes unacknowledged.

constexpr const char *kOtaBleServiceUuid = "3d8a7fa9-d019-4ea3-b79e-f7910a0287f9";
constexpr const char *kOtaBleDataUuid = "5d31102c-4701-4c30-9561-668b107a9609";
constexpr uint32_t kOtaBleAckBytes = 2048;

void otaBleBegin();  // register the service; call once the BLE server exists, before advertising
void otaBlePoll();   // from loop(): write queued packets to flash, send acknowledgements
void otaBleTune();
// " ble=<packets>/<max queued>/<dropped>/<gaps>/<failed notifies> itvl=<ms> mtu=<n>" for OTA?
void otaBleDescribe(class Print &out);  // on OTA BEGIN: ask connected hosts for a short interval and long packets

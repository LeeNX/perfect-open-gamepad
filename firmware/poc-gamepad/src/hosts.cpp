// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "hosts.h"

#include <NimBLEDevice.h>
#include <Preferences.h>
#include <string.h>

#include "ble_output.h"
#include "debug_console.h"
#include "host_list.h"
#include "print_fmt.h"

namespace {

constexpr const char *kNamespace = "pog";  // with the settings: FACTORYRESET clears both
constexpr size_t kLabels = 8;              // as many as the bonds the firmware keeps
constexpr uint32_t kCheckMs = 50;

struct Label {
    hostlist::Addr addr = {};
    char text[hostlist::kLabelMax + 1] = {};
};

hostlist::List allowList;
hostlist::List banList;
Label labels[kLabels];
bool allowPending = false;
uint32_t lastCheckMs = 0;

bool storeList(const char *key, const hostlist::List &l) {
    char text[hostlist::kListMax * (hostlist::kAddrLen + 1) + 2];
    hostlist::format(l, text, sizeof text);
    Preferences p;
    if (!p.begin(kNamespace, false)) return false;
    bool ok = l.count ? p.putString(key, text) > 0 : (p.remove(key), true);
    p.end();
    return ok;
}

void loadList(Preferences &p, const char *key, hostlist::List &l) {
    l = hostlist::List();
    if (!p.isKey(key)) return;
    char text[hostlist::kListMax * (hostlist::kAddrLen + 1) + 2] = {};
    p.getString(key, text, sizeof text);
    if (hostlist::parseList(text, l) != hostlist::ParseResult::Ok) l = hostlist::List();
}

bool storeLabels() {
    Preferences p;
    if (!p.begin(kNamespace, false)) return false;
    bool ok = p.putBytes("hostlbl", labels, sizeof labels) == sizeof labels;
    p.end();
    return ok;
}

Label *findLabel(const char *addr) {
    for (Label &l : labels)
        if (l.addr[0] && hostlist::sameAddr(l.addr, addr)) return &l;
    return nullptr;
}

NimBLEServer *server() { return NimBLEDevice::isInitialized() ? NimBLEDevice::getServer() : nullptr; }

// A connected host's identity address, upper case; the connection address
// until it has paired (and its private address been resolved).
void idOf(const NimBLEConnInfo &ci, hostlist::Addr out) {
    hostlist::normalise(ci.getIdAddress().toString().c_str(), out);
}

bool listed(const hostlist::List &l, const NimBLEConnInfo &ci) {
    return hostlist::contains(l, ci.getIdAddress().toString().c_str()) ||
           hostlist::contains(l, ci.getAddress().toString().c_str());
}

// Delete one pairing (found among the bonds, so its address type is right),
// with advertising stopped around it as hostsClearBonds() explains.
bool deleteBond(const char *addr) {
    for (int i = 0; i < NimBLEDevice::getNumBonds(); ++i) {
        NimBLEAddress a = NimBLEDevice::getBondedAddress(i);
        if (!hostlist::sameAddr(a.toString().c_str(), addr)) continue;
        NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
        bool was = adv->isAdvertising();
        if (was) adv->stop();
        bool ok = NimBLEDevice::deleteBond(a);
        if (was) adv->start();
        return ok;
    }
    return false;
}

// A banned host connected: disconnect it and drop its pairing. With an allow
// list, a host it leaves out (connected before the list was set) is
// disconnected; its pairing stays, and the accept list keeps it out.
void checkConnections() {
    NimBLEServer *s = server();
    if (!s || (!banList.count && !allowList.count)) return;
    for (uint16_t handle : s->getPeerDevices()) {
        NimBLEConnInfo ci = s->getPeerInfoByHandle(handle);
        if (listed(banList, ci)) {
            hostlist::Addr id;
            idOf(ci, id);
            consoleLog("# hosts: %s is banned; disconnecting it and deleting its pairing", id);
            s->disconnect(handle);
            deleteBond(id);
        } else if (allowList.count && !listed(allowList, ci)) {
            hostlist::Addr id;
            idOf(ci, id);
            consoleLog("# hosts: %s isn't on the allow list; disconnecting it", id);
            s->disconnect(handle);
        }
    }
}

// Put the allow list into the controller, as the HIL's allowApply(): only
// with no host connected, and with advertising stopped around it (the accept
// list can't change while advertising). Each address goes in as public and as
// random: most hosts connect with their public address, some only have a
// random static one. Fails closed: with addresses listed but none taken, the
// connect filter stays on with an empty list, so nobody connects.
void applyAllow() {
    NimBLEServer *s = server();
    if (!allowPending || !s) return;
    NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
    if (s->getConnectedCount() > 0) {
        if (adv->isAdvertising()) adv->stop();  // no new host under the old list meanwhile
        return;                                 // applied once nothing is connected
    }
    if (adv->isAdvertising()) adv->stop();
    for (size_t n = NimBLEDevice::getWhiteListCount(); n > 0; --n)
        if (!NimBLEDevice::whiteListRemove(NimBLEDevice::getWhiteListAddress(0))) break;
    for (size_t i = 0; i < allowList.count; ++i) {
        std::string a(allowList.addr[i]);
        NimBLEDevice::whiteListAdd(NimBLEAddress(a, BLE_ADDR_PUBLIC));
        NimBLEDevice::whiteListAdd(NimBLEAddress(a, BLE_ADDR_RANDOM));
    }
    adv->setScanFilter(false, allowList.count > 0);
    adv->start();
    allowPending = false;
    char text[96];
    hostlist::format(allowList, text, sizeof text);
    consoleLog("# hosts: allow list applied: %s", text);
}

}  // namespace

void hostsBegin() {
    Preferences p;
    if (p.begin(kNamespace, true)) {
        loadList(p, "allow", allowList);
        loadList(p, "ban", banList);
        if (p.isKey("hostlbl") && p.getBytesLength("hostlbl") == sizeof labels)
            p.getBytes("hostlbl", labels, sizeof labels);
        p.end();
    }
    for (Label &l : labels) {
        l.addr[hostlist::kAddrLen] = '\0';
        l.text[hostlist::kLabelMax] = '\0';
        if (!hostlist::validAddr(l.addr) || !hostlist::validLabel(l.text)) l = Label{};
    }
    allowPending = allowList.count > 0;
}

void hostsPoll(uint32_t now) {
    if (now - lastCheckMs < kCheckMs) return;
    lastCheckMs = now;
    checkConnections();
    applyAllow();
}

const char *hostsAllow(const char *list) {
    hostlist::List next;
    switch (hostlist::parseList(list, next)) {
        case hostlist::ParseResult::BadArgs: return "args";
        case hostlist::ParseResult::TooMany: return "range";
        default: break;
    }
    if (!storeList("allow", next)) return "nvs";
    allowList = next;
    allowPending = true;
    applyAllow();
    return nullptr;
}

const char *hostsBan(const char *arg) {
    hostlist::List next = banList;
    if (!strcmp(arg, "-")) {
        next = hostlist::List();
    } else {
        hostlist::Addr addr;
        if (!strcasecmp(arg, "CURRENT")) {
            NimBLEServer *s = server();
            std::vector<uint16_t> peers = s ? s->getPeerDevices() : std::vector<uint16_t>();
            if (peers.empty()) return "notconnected";
            // The gamepad's host: the first link (as the HIL, which has one).
            idOf(s->getPeerInfoByHandle(peers.front()), addr);
        } else {
            if (!hostlist::validAddr(arg)) return "args";
            hostlist::normalise(arg, addr);
        }
        if (!hostlist::add(next, addr)) return "range";
    }
    if (!storeList("ban", next)) return "nvs";
    banList = next;
    checkConnections();
    return nullptr;
}

const char *hostsUnban(const char *addr) {
    if (!hostlist::validAddr(addr)) return "args";
    hostlist::List next = banList;
    hostlist::remove(next, addr);  // not there: nothing to do, still OK (as the HIL)
    if (!storeList("ban", next)) return "nvs";
    banList = next;
    return nullptr;
}

void hostsAllowText(char *out, size_t len) { hostlist::format(allowList, out, len); }
void hostsBanText(char *out, size_t len) { hostlist::format(banList, out, len); }

const char *hostsLabel(const char *addr, const char *label) {
    if (!hostlist::validAddr(addr)) return "args";
    Label *l = findLabel(addr);
    if (!strcmp(label, "-")) {
        if (l) *l = Label{};
    } else {
        if (!hostlist::validLabel(label)) return "value";
        if (!l) {
            for (Label &free : labels)
                if (!free.addr[0]) {
                    l = &free;
                    break;
                }
            if (!l) return "range";
            hostlist::normalise(addr, l->addr);
        }
        strlcpy(l->text, label, sizeof l->text);
    }
    return storeLabels() ? nullptr : "nvs";
}

const char *hostsForget(const char *addr) {
    if (!hostlist::validAddr(addr)) return "args";
    bool known = false;
    if (NimBLEServer *s = server()) {
        for (uint16_t handle : s->getPeerDevices()) {
            NimBLEConnInfo ci = s->getPeerInfoByHandle(handle);
            if (hostlist::sameAddr(ci.getIdAddress().toString().c_str(), addr) ||
                hostlist::sameAddr(ci.getAddress().toString().c_str(), addr)) {
                s->disconnect(handle);
                known = true;
            }
        }
    }
    if (deleteBond(addr)) known = true;
    if (Label *l = findLabel(addr)) {
        *l = Label{};
        storeLabels();
        known = true;
    }
    return known ? nullptr : "notfound";
}

bool hostsClearBonds() {
    NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
    bool was = adv && adv->isAdvertising();
    if (was) adv->stop();
    bool ok = NimBLEDevice::deleteAllBonds();
    if (was) adv->start();
    return ok;
}

void hostsDescribe(Print &out) {
    struct Entry {
        hostlist::Addr addr = {};
        bool bonded = false, connected = false;
        int rssi = kRssiNone;
    };
    constexpr size_t kMax = 24;
    Entry e[kMax];
    size_t n = 0;
    auto entry = [&](const char *addr) -> Entry * {
        for (size_t i = 0; i < n; ++i)
            if (hostlist::sameAddr(e[i].addr, addr)) return &e[i];
        if (n >= kMax) return nullptr;
        Entry &x = e[n++];
        hostlist::normalise(addr, x.addr);
        x.bonded = x.connected = false;
        x.rssi = kRssiNone;
        return &x;
    };
    for (int i = 0; i < NimBLEDevice::getNumBonds(); ++i)
        if (Entry *x = entry(NimBLEDevice::getBondedAddress(i).toString().c_str())) x->bonded = true;
    BlePeerRssi peers[4];
    size_t np = bleOutputPeers(peers, 4);
    for (size_t i = 0; i < np; ++i)
        if (Entry *x = entry(peers[i].addr)) {
            x->connected = true;
            x->rssi = peers[i].rssi;
        }
    for (size_t i = 0; i < allowList.count; ++i) entry(allowList.addr[i]);
    for (size_t i = 0; i < banList.count; ++i) entry(banList.addr[i]);
    for (const Label &l : labels)
        if (l.addr[0]) entry(l.addr);

    printTo(out, "HOSTS count=%u", static_cast<unsigned>(n));
    for (size_t i = 0; i < n; ++i) {
        char flags[5];
        size_t f = 0;
        if (e[i].bonded) flags[f++] = 'b';
        if (e[i].connected) flags[f++] = 'c';
        if (hostlist::contains(allowList, e[i].addr)) flags[f++] = 'a';
        if (hostlist::contains(banList, e[i].addr)) flags[f++] = 'x';
        if (!f) flags[f++] = '-';
        flags[f] = '\0';
        const Label *l = findLabel(e[i].addr);
        char rssi[8];
        if (e[i].rssi == kRssiNone)
            strlcpy(rssi, "na", sizeof rssi);
        else
            snprintf(rssi, sizeof rssi, "%d", e[i].rssi);
        printTo(out, " %s/%s/%s/\"%s\"", e[i].addr, flags, rssi, l ? l->text : "");
    }
    out.print("\n");
}

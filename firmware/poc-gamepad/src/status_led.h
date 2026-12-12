// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <stdint.h>

#include "gamepad_state.h"
#include "settings.h"

// Link status shown on the LEDs.
enum class LinkStatus : uint8_t { Waiting, Ble, Usb };

// Status display on WS2812-type RGB LEDs.
//
// On-board LED (always enabled):
//   Waiting for a host : blue, blinking once per second
//   BLE connected      : blue, steady
//   USB connected      : green, steady
//   Any button pressed : white while held (works without a host)
//
// Optional LED ring (the "ring" setting; on by default when built with
// POC_RING_ENABLED=1). What it shows is the "ringmode" setting:
//   status : all LEDs show the link colour dimly; the LED nearest the stick
//            direction lights white; any button press brightens the ring.
//   signal : an arc from 12 o'clock, longer for a stronger Bluetooth signal
//            (weakest link, -90 to -40 dBm over the ring), green, amber or
//            red; 12 o'clock blinks red with no Bluetooth link.
//   player : the player number, 1-4 LEDs at 12, 3, 6 and 9 o'clock; with
//            none, only 12 o'clock, dimly, in the link colour.
//   off    : dark (the console's LED override and RING test still show).
// Firmware updates show in every mode: progress while receiving, the result,
// and the trial after the restart (see showFirmware() in status_led.cpp).
//   Which LED is at 12 o'clock ("ringoff") and the chain's direction
//   ("ringrev") are settings, so a mounted ring can be lined up at run time.
//
// The ring's pin and LED count are build flags; see platformio.ini.
void statusLedBegin();
void statusLedUpdate(LinkStatus link, const GamepadState &state, uint32_t nowMs);

// Runtime pin change for the on-board LED, to find it without reflashing.
uint8_t statusLedBoardPin();
void statusLedSetBoardPin(uint8_t pin);
void statusLedSetBrightness(uint8_t level);  // 1..255; dim level is a quarter

// Ring: shown or not, LED index at 12 o'clock, chain anticlockwise.
void statusLedSetRing(bool on, uint8_t offset, bool reverse);
void statusLedSetRingMode(RingMode mode);
// Draw the ring now rather than at the next update, e.g. just before a restart
// that the loop won't get to show (OTA END).
void statusLedShowNow();
uint8_t statusLedRingPin();

// Player number for the ring's "player" mode, 0 = none. Set by the host
// (SInput's player LED, blemode sinput) or by the console's PLED, whichever
// came last. statusLedPlayerChanged() says whether it was set since the last
// call (PLED?'s recv=).
void statusLedSetPlayer(uint8_t player);
uint8_t statusLedPlayer();
bool statusLedPlayerChanged();
uint8_t statusLedRingCount();

// Ring test (console RING <n>): light one LED by its index on the chain, the
// rest off, for kRingTestMs or until statusLedRingTestOff(). Unlike the LED
// override, other commands don't end it, so a polling WB can run it.
constexpr uint32_t kRingTestMs = 15000;
void statusLedRingTest(uint8_t index, uint8_t r, uint8_t g, uint8_t b);
void statusLedRingTestOff();
int statusLedRingTestIndex();  // -1 when no test is showing

// Console LED override (HIL's LED ON|OFF and LED <r> <g> <b>): the on-board LED
// and the ring show this colour, at the given values rather than "ledbright",
// until statusLedClearOverride(). The console clears it on the next command
// that isn't LED or LED?.
void statusLedOverride(uint8_t r, uint8_t g, uint8_t b);
void statusLedClearOverride();

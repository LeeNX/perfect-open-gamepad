// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <stdint.h>

#include "gamepad_state.h"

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
// POC_RING_ENABLED=1):
//   All LEDs show the link colour dimly; the LED nearest the stick
//   direction lights white; any button press brightens the whole ring.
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
uint8_t statusLedRingPin();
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

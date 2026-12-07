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
// Optional 12-LED ring (POC_RING_ENABLED=1):
//   All LEDs show the link colour dimly; the LED nearest the stick
//   direction lights white; any button press brightens the whole ring.
//
// Pins and sizes are build flags; see platformio.ini.
void statusLedBegin();
void statusLedUpdate(LinkStatus link, const GamepadState &state, uint32_t nowMs);

// Runtime pin change for the on-board LED, to find it without reflashing.
uint8_t statusLedBoardPin();
void statusLedSetBoardPin(uint8_t pin);
void statusLedSetBrightness(uint8_t level);  // 1..255; dim level is a quarter

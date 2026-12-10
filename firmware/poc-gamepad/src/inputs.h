// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <stdint.h>

#include "gamepad_state.h"

// Native GPIO input backend for the proof of concept.
//
// Buttons are active-low with internal pull-ups: connect a button (or a jumper
// wire) between the pin and GND.
//
//   Button 1: GPIO0  (on-board BOOT button)
//   Button 2: GPIO11
//   Button 3: GPIO12
//   Button 4: GPIO13
//   Button 5: GPIO14
//   Button 6: GPIO15 (the stick's push switch, if it has one)
//
// Optional left stick (POC_STICK_ENABLED=1), on ADC1 pins only:
//   X: GPIO1, Y: GPIO2. Signals must stay within 0-3.3 V.
//   Without a stored calibration, the centre is captured at boot (keep the
//   stick at rest).
//
// Raw stick readings (0..4095) go through lib/stick_cal with the stored
// calibration, dead zones and curve. Raw values can also be injected from the
// console (RAW x y), to exercise calibration without a stick wired.

enum class RawSource : uint8_t { None, Adc, Inject };
enum class CalResult : uint8_t { Ok, NoStick, BadRange, NotActive };

void inputsBegin();
void inputsRead(GamepadState &state);

RawSource inputsRawSource();
void inputsLastRaw(int32_t &x, int32_t &y);
void inputsInject(int32_t x, int32_t y);  // switch to injected raw values
void inputsInjectOff();                   // back to the ADC (or no stick)

// Calibration capture. Results go into settings (SAVE to persist).
CalResult inputsCalCentre();      // average readings with the stick at rest
CalResult inputsCalRangeStart();  // start recording extremes
CalResult inputsCalRangeStop();   // store the recorded min/max
void inputsCalRangeCancel();
bool inputsCalRangeActive();
void inputsCalRangeSoFar(int32_t &minX, int32_t &maxX, int32_t &minY, int32_t &maxY);

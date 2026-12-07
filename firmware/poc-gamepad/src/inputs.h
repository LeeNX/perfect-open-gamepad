#pragma once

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
//
// Optional left stick (POC_STICK_ENABLED=1), on ADC1 pins only:
//   X: GPIO1, Y: GPIO2. Signals must stay within 0-3.3 V.
//   Keep the stick at rest during boot: the centre is captured then.

void inputsBegin();
void inputsRead(GamepadState &state);

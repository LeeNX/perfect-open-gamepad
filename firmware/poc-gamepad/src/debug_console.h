#pragma once

#include <Arduino.h>

#include "gamepad_state.h"

// Line-based serial console, modelled on the ESP32 BLE Gamepad HIL runner's
// command style, so outputs can be exercised before any hardware is wired.
//
// One command per line; replies are a single line: "OK", "ERR <reason>", or a
// "<NAME> ..." line for queries ending in "?". Log lines start with "# " so
// scripts can ignore them.
//
//   PING                 -> PONG
//   HELP                 -> command list
//   ID?                  -> firmware identity and capabilities
//   CONN?                -> CONN usb=0|1 ble=0|1 active=USB|BLE|none
//   STATE?               -> STATE src=gpio|serial buttons=0x.. x=.. y=..
//   DEBUG?               -> DEBUG 0|1
//   DEBUG ON|OFF         -> serial (1) or GPIO (0) input source
//   PRESS <n>            -> press button n (1..5); switches to DEBUG ON
//   RELEASE <n>          -> release button n; switches to DEBUG ON
//   AXIS <x|y> <v>       -> set left stick axis, v = -32767..32767; switches to DEBUG ON
//   RESET                -> release all buttons and centre the stick (serial state)
//   LEDPIN?              -> LEDPIN <gpio>
//   LEDPIN <gpio>        -> move the on-board LED to another pin (not saved;
//                           GPIO19/20 and 35-37 are refused)

void debugConsoleBegin(Stream &io);
void debugConsolePoll();

// True when the serial console, not GPIO, is the input source.
bool debugActive();

// When debug mode is active, replace the GPIO-read state with the serial state.
void debugApply(GamepadState &state);

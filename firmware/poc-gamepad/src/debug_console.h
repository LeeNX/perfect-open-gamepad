#pragma once

#include <Arduino.h>

#include "gamepad_state.h"
#include "settings.h"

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
//   SETTINGS?            -> SETTINGS k=v ... dirty=0|1 blename="..."
//   GET <key>            -> VAL <key> <value>
//   SET <key> <value>    -> OK | OK reboot (takes effect after REBOOT) | ERR key|value|reserved
//                           Applied in memory; use SAVE to persist. Keys: see settings.h
//   SAVE                 -> write settings to flash
//   DEFAULTS             -> reset settings in memory (SAVE to persist)
//   REBOOT               -> restart the device
//   PROTO?               -> proto <profile-id> <version> (NUS companion-app identity)
//
// The same commands work on every channel: the "COM" serial port and, when
// enabled, the BLE Nordic UART Service (see nus_console.h). Replies go to the
// channel that sent the command; consoleLog() lines go to all channels.

// Identity for NUS companion apps, following the NuS wire contract in
// ESP32-BLE-Gamepad's examples/NuS/README.md.
constexpr const char *kProfileId = "open-gamepad/poc";
constexpr int kProtoVersion = 1;

void debugConsoleAddChannel(Stream &io);
void debugConsolePoll();

// printf-style log line (no trailing newline needed) to every channel.
void consoleLog(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

// True when the serial console, not GPIO, is the input source.
bool debugActive();
void debugSetActive(bool on);  // set the input source without logging

// When debug mode is active, replace the GPIO-read state with the serial state.
void debugApply(GamepadState &state);

// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <Arduino.h>

#include "fw_update.h"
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
//   STATE?               -> STATE src=gpio|serial buttons=0x.. x=.. y=.. (the state being sent)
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
//   TASKS?               -> TASKS span_ms=<n> <task>:<cpu %>:<least free stack> ... (HIL format)
//   LED ON|OFF           -> OK; override the LEDs (white or off) until the next other command
//   LED <r> <g> <b>      -> OK | ERR args | ERR range; override with a colour, 0..255 each
//   AUTH / LEVEL? / LOGOUT -> access control, see below
//
// The same commands work on every channel: the "COM" serial port and, when
// enabled, the BLE Nordic UART Service (see nus_console.h). Replies go to the
// channel that sent the command; consoleLog() lines go to all channels.

// Identity for NUS companion apps, following the NuS wire contract in
// ESP32-BLE-Gamepad's examples/NuS/README.md.
constexpr const char *kProfileId = POC_PROFILE_ID;
constexpr int kProtoVersion = 1;

// Access levels (kLevel* in settings.h): 0 none, 1 read, 2 control, 3 admin.
// level 0: PING HELP PROTO? AUTH LEVEL? LOGOUT
// level 1: ID? CONN? STATE? DEBUG? SETTINGS? GET FW? SLOTS? OTA? TASKS? (and log lines)
// level 2: PRESS RELEASE AXIS RESET DEBUG LED
// level 3: SET SAVE DEFAULTS REBOOT BOOT OTA (firmware updates: fw_update.h)
//
//   AUTH <pin>  -> OK level=N | ERR auth | ERR locked (3 failures: 30 s) | ERR insecure
//   LEVEL?      -> LEVEL N
//   LOGOUT      -> back to the channel's default level
//
// A level raised by AUTH drops back to the default after 5 minutes without
// commands, and on a new NUS subscriber.
// fixedLevel channels ("COM", physical access) keep their level and need no
// AUTH. Other channels start at the "nusdefault" setting; linkSecure, if
// given, must return true for AUTH to be accepted (encrypted link).
void debugConsoleAddChannel(Stream &io, uint8_t level, bool fixedLevel, bool (*linkSecure)() = nullptr);

// Reset a non-fixed channel to its default level, e.g. on a new NUS client.
void debugConsoleResetLevel(const Stream &io);
void debugConsolePoll();

// printf-style log line (no trailing newline needed) to every channel.
void consoleLog(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

// True when the serial console, not GPIO, is the input source.
bool debugActive();
void debugSetActive(bool on);

// Count of HID reports sent since boot (defined in main.cpp), for STATS?.
uint32_t pocReportsSent();  // set the input source without logging

// When debug mode is active, replace the GPIO-read state with the serial state.
void debugApply(GamepadState &state);

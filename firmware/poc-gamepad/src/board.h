// SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

// Per-board pins and features, chosen by the PlatformIO environment:
//   POC_BOARD_C3_SUPERMINI=1 : ESP32-C3 Super Mini (Bluetooth only)
//   (default)                : ESP32-S3 N16R8 DevKitC-1 clone, dual USB-C
// A build flag of the same name overrides any value here (for example
// POC_BOARD_LED_PIN or POC_RING_PIN in platformio.ini).
//
// Features that a board can't have are switched off here rather than left to
// fail at run time:
//   POC_USB_HID      : USB HID gamepad on a native USB port (S3 only: the C3's
//                      USB port is serial and JTAG only)
//   POC_BOARD_LED_RGB: 1 = addressable RGB LED (WS2812) on the board,
//                      0 = plain LED, on or off (POC_BOARD_LED_ACTIVE_LOW)

#if POC_BOARD_C3_SUPERMINI

#define POC_CHIP "esp32c3"
#define POC_BOARD_NAME "ESP32-C3 Super Mini"
#ifndef POC_USB_HID
#define POC_USB_HID 0
#endif
#ifndef POC_BOARD_LED_PIN
#define POC_BOARD_LED_PIN 8  // blue LED, lit when the pin is low; also a strapping pin
#endif
#define POC_BOARD_LED_RGB 0
#define POC_BOARD_LED_ACTIVE_LOW 1
#ifndef POC_RING_PIN
#define POC_RING_PIN 10
#endif
#define POC_HIGHEST_PIN 21
// Buttons 1-6, each to GND (internal pull-ups). GPIO3 is the stick's click.
// Avoid GPIO2, 8 and 9: strapping pins (8 is the LED, 9 the BOOT button),
// and GPIO21, UART0 TX, which the bootloader drives at start-up.
#define POC_BUTTON_PINS {5, 6, 7, 20, 4, 3}
#define POC_STICK_X_PIN 0  // ADC1
#define POC_STICK_Y_PIN 1  // ADC1
// SPI flash (GPIO11-17) and USB D-/D+ (GPIO18, 19): driving these breaks
// the board or its USB port.
#define POC_RESERVED_PIN(p) (((p) >= 11 && (p) <= 19))

#else  // ESP32-S3 DevKitC-1 clone

#define POC_CHIP "esp32s3"
#define POC_BOARD_NAME "ESP32-S3 DevKitC-1"
#ifndef POC_USB_HID
#define POC_USB_HID 1
#endif
#ifndef POC_BOARD_LED_PIN
#define POC_BOARD_LED_PIN 48  // GPIO38 on some v1.1 boards
#endif
#define POC_BOARD_LED_RGB 1
#define POC_BOARD_LED_ACTIVE_LOW 0
#ifndef POC_RING_PIN
#define POC_RING_PIN 21
#endif
#define POC_HIGHEST_PIN 48
#define POC_BUTTON_PINS {0, 11, 12, 13, 14, 17}
#define POC_STICK_X_PIN 1
#define POC_STICK_Y_PIN 2
// USB D-/D+ and octal PSRAM: driving these breaks USB or crashes.
#define POC_RESERVED_PIN(p) ((p) == 19 || (p) == 20 || ((p) >= 35 && (p) <= 37))

#endif

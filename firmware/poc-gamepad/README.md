# BLE + USB gamepad proof of concept

Minimal firmware for the ESP32-S3 N16R8 dual USB-C board. It reads a few buttons (and optionally one analogue stick) into a shared logical state, and sends that state as a HID gamepad over USB or BLE.

This is a proof of concept for Phase 1–3 of the [project plan](../../docs/project-plan.md), built with parts already on hand. It is not tuned for latency, power or calibration quality.

## What it does

- **USB HID** on the board's native **"USB"** port (TinyUSB, Arduino `USBHIDGamepad`).
- **BLE HID** advertised as **"Open Gamepad PoC"** ([ESP32-BLE-Gamepad](https://github.com/lemmingDev/ESP32-BLE-Gamepad) 0.8.x on NimBLE-Arduino).
- **Output policy:** if the "USB" port is connected to a host, reports go over USB; otherwise over BLE. BLE keeps advertising either way.
- **Serial logs** on the **"COM"** port (CH340) at 115200 baud: output changes and every input change.

## Wiring

Buttons are active-low with internal pull-ups: wire a button, or just touch a jumper wire, between the pin and GND.

| Logical input | Pin | Notes |
|---|---|---|
| Button 1 | GPIO0 | On-board BOOT button; no wiring needed |
| Button 2 | GPIO11 | |
| Button 3 | GPIO12 | |
| Button 4 | GPIO13 | |
| Button 5 | GPIO14 | |
| Left stick X | GPIO1 (ADC1) | Only with `POC_STICK_ENABLED=1` |
| Left stick Y | GPIO2 (ADC1) | Only with `POC_STICK_ENABLED=1` |

The stick is disabled by default, because floating ADC pins produce noise. Before enabling it, confirm the module's supply voltage and pinout, and make sure its outputs stay within 0–3.3 V. Keep the stick at rest during boot: its centre is captured then.

## Build, flash and monitor

Connect both cables. Flashing and logs use "COM"; the gamepad appears on "USB".

```sh
cd firmware/poc-gamepad
pio run                      # build
pio run -t upload            # flash over COM
pio device monitor           # logs over COM
```

The platform is pinned to the same pioarduino commit as the ESP32 BLE Gamepad HIL project (Arduino core 3.3.12).

## Testing

1. **USB:** with "USB" connected, the host should show a gamepad named "Open Gamepad PoC". Check button presses in a gamepad tester (on Linux: `evtest` or `jstest`; on Windows: "Set up USB game controllers").
2. **BLE:** unplug the "USB" cable (power through "COM"), pair with "Open Gamepad PoC", and repeat the checks. Use the HIL project to observe and record the BLE reports.
3. After changing the report layout, remove or forget the device on the host. Hosts cache HID descriptors and BLE pairings, and a stale cache can make a working device look broken.

macOS and iOS support for generic HID gamepads is limited; test on Windows, Linux or Android first.

## Known limitations

- USB axes are 8-bit (−127..127) in the Arduino `USBHIDGamepad` descriptor; BLE axes are 0..32767.
- USB and BLE use different HID descriptors, so button and axis numbering may differ between hosts.
- No calibration storage, response curves or ADS1115 backend yet.
- No battery, power management or haptics.

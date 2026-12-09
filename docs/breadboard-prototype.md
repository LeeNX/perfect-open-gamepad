# Breadboard prototype sequence

For the first stick on the test rig, the [first stick checklist](first-stick.md) turns the steps below into concrete checks.

## Before connecting anything

- Confirm the development board's exact model and schematic.
- Confirm module pinout and maximum supply / output voltages.
- Confirm the joystick output cannot exceed the ESP32-S3 or ADS1115 input limits.
- Use a common ground between the board and analogue module.
- Do not connect unidentified motors to GPIO or an unverified driver.
- Avoid powering a module from a pin whose current capability is unknown.

## Bench sequence

1. Power the ESP32-S3 board from USB only.
2. Verify serial logging and firmware upload.
3. Measure the joystick module supply requirement independently.
4. Connect one axis output through a safe, verified interface.
5. Read the axis with the ESP32-S3 ADC and record raw samples.
6. Repeat with the ADS1115, respecting its supply and input common-mode limits.
7. Add the second axis and measure channel interaction and sample rate.
8. Add calibration and diagnostics.
9. Add BLE HID after analogue readings are stable.
10. Validate with the existing HIL project.

## Record for every test

- Board model and revision
- Firmware commit / build
- Module identification and wiring
- Supply voltage
- ADC backend and configuration
- Sample rate and filtering
- Raw min / centre / max
- Noise at rest
- Centre return repeatability
- Observed latency
- Host OS and BLE stack/device details

## Stop conditions

Stop and disconnect power if a module heats unexpectedly, supply voltage is outside its rating, readings exceed input limits, the board resets, or wiring/pinout is uncertain.

# Project plan

## Goal

Build a low-cost, open and adaptable gamepad/controller using an ESP32-S3. It should support good-quality analogue controls, BLE HID, and an architecture that can accommodate alternative ADCs, GPIO expanders and joystick modules.

## Scope

### Initial proof of concept
- ESP32-S3 board powered by USB.
- One analogue joystick module, expanding to two once the first is characterised.
- Buttons read through native GPIO initially, with PCF8574 as an optional backend.
- Compare ESP32-S3 ADC readings against ADS1115 readings.
- BLE HID gamepad report.
- Host-side testing through the existing ESP32 BLE Gamepad HIL project.

### Later capabilities
- USB HID over the ESP32-S3 native USB interface, subject to board routing and firmware-stack validation.
- Optional MPU6050 motion input.
- Additional analogue controls and button banks.
- Battery monitoring and battery-powered operation.
- Haptics / adaptive-trigger experiments after motor identification and driver selection.
- PCB only after breadboard validation and interface decisions are stable.

## Phases and exit criteria

### Phase 0 — Identify hardware
- Record exact ESP32-S3 board model, revision and schematic.
- Identify which USB-C connector is connected to native USB versus USB-to-UART (if applicable).
- Photograph and identify each TMR module; obtain pinout and electrical ratings.
- Identify available motors by type, voltage, current and mechanical characteristics.

**Exit:** no unknown connection is treated as safe to power.

### Phase 1 — Analogue input bench test
- Establish a common ground and suitable regulated supply.
- Test one axis at a time.
- Capture raw ADC values at rest and across travel.
- Compare internal ADC and ADS1115 using the same signal.
- Measure effective sample rate, noise, repeatability and channel-to-channel behaviour.

**Exit:** a documented, repeatable analogue input path with safe voltage limits.

### Phase 2 — Input abstraction and calibration
- Implement an input-source interface independent of the ADC backend.
- Add centre calibration, min/max calibration, dead zone and optional response curves.
- Store calibration in a versioned format.
- Add diagnostics for raw and calibrated values.

**Exit:** joystick values are stable and understandable independent of ADC choice.

### Phase 3 — BLE HID
- Implement a gamepad HID report with axes and buttons.
- Validate report descriptor and host interpretation.
- Reuse the BLE HIL repository for observation and regression tests.
- Document pairing, reconnect and report-rate behaviour.

**Exit:** repeatable host-side BLE gamepad operation.

### Phase 4 — Optional peripherals
- Add PCF8574 button/auxiliary GPIO backend.
- Add MPU6050 as an optional motion source.
- Evaluate USB HID separately; preserve BLE as the working baseline.

### Phase 5 — Mechanical and haptic experiments
- Identify motors before choosing a driver.
- Keep motor power electrically separate from logic power as appropriate.
- Add current limiting, protection and thermal checks.
- Treat adaptive triggers as a separate subsystem.

### Phase 6 — PCB readiness
- Freeze validated interfaces and pin assignments.
- Produce schematic, BOM and test points.
- Review USB routing, power, ESD and programming/debug access.
- Build a small prototype batch only after breadboard acceptance.

## Non-goals for the first iteration
- Battery operation.
- Wireless charging.
- Adaptive triggers.
- Production enclosure.
- Final PCB.
- Support for every joystick module before one reference module is proven.

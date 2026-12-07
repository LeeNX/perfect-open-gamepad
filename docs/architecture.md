# Firmware architecture

The firmware should separate logical controls from the hardware used to acquire them.

## Proposed layers

1. **Hardware drivers**
   - ESP32-S3 ADC
   - ADS1115 over I²C
   - Native GPIO
   - PCF8574 over I²C
   - MPU6050 over I²C (optional)

2. **Input sources**
   - Analogue axis source
   - Digital button source
   - Motion source

3. **Signal processing**
   - Sampling and timestamping
   - Filtering (configurable; avoid excessive latency)
   - Centre/min/max calibration
   - Dead zone and response curve
   - Axis inversion and mapping

4. **Logical controller state**
   - Normalised axes
   - Buttons / hats
   - Optional motion data
   - Diagnostics and calibration state

5. **Transport**
   - BLE HID first
   - USB HID later, after confirming the board's native USB path and chosen stack

6. **Configuration and diagnostics**
   - Versioned configuration
   - Calibration persistence
   - Serial logging / development diagnostics

## Hardware backend strategy

### ADC
Define an axis-reading interface so the firmware can use either:
- ESP32-S3 internal ADC; or
- ADS1115 external ADC.

Do not assume the ADS1115 is automatically the better game-controller ADC. It offers nominal 16-bit conversion, four multiplexed inputs and up to 860 samples/second total. At four active channels, the theoretical conversion budget is about 215 samples/second per channel before bus and software overhead. Measure end-to-end latency and effective rate under the intended workload.

The ESP32-S3 ADC may have non-linearity, noise and calibration limitations. Measure actual performance on the selected board and input range rather than relying on nominal bit depth.

### GPIO
Keep button handling independent of whether pins come from:
- native ESP32-S3 GPIO; or
- PCF8574.

An I²C expander is convenient for extra buttons, but its interrupt and polling behaviour may add latency. It is not the preferred path for time-critical analogue sampling.

### IMU
Treat MPU6050 as optional. It should not be required for a conventional gamepad build.

## USB considerations

ESP32-S3 silicon supports USB OTG, but development boards vary. Two USB-C sockets do not guarantee that both expose native USB. Check the exact board schematic and connector wiring. GPIO19/20 are associated with the ESP32-S3 USB D-/D+ function; do not assign them to other functions if native USB HID is required.

USB HID is a planned capability, not a prerequisite for the BLE proof of concept.

## Timing and responsiveness

Record:
- sensor sampling interval;
- filtering delay;
- time from physical movement to logical state update;
- BLE report interval and observed host update rate;
- dropped or delayed reports under logging load.

Prefer timestamped samples and bounded queues. Avoid blocking I²C operations in the report path.

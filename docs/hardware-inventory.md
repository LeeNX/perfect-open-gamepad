# Hardware inventory

This is an initial inventory based on parts reported as available. It is not a verified bill of materials.

| Item | Status | Information still needed |
|---|---|---|
| ESP32-S3 N16R8, dual USB-C board | Available; chip and USB ports verified (see below) | Exact vendor/model, schematic, pinout |
| ADS1115 ADC | Available | Breakout-board variant, supply voltage, I²C address, input wiring |
| PCF8574 GPIO expander | Available | Board variant, address, interrupt wiring |
| MPU6050 IMU | Available | Breakout variant, voltage compatibility |
| Xbox TMR replacement joystick | Available | Manufacturer, part number, pinout, supply and output range |
| PlayStation TMR replacement joystick | Available | Manufacturer, part number, pinout, supply and output range |
| Other joystick modules | Possible | Identify and document |
| 12-LED RGB ring (likely WS2812-type) | Available | Exact LED type, supply voltage, current at chosen brightness, whether 3.3 V data is reliable |
| USB power bank | Available | Output current, whether it has an "always on" or low-current mode (some switch off at low load) |
| Motors | Available, unidentified | Motor type, rated voltage/current, stall current, dimensions |
| Battery | Not in first prototype | Chemistry, voltage range, protection and charging strategy |

## ESP32-S3 board: verified details

Checked on 2026-12-07 with both USB-C ports connected to a macOS host, and `esptool flash-id` run over the UART port.

| Property | Result |
|---|---|
| Chip | ESP32-S3 (QFN56), revision v0.2, dual core, 240 MHz, Wi-Fi and BLE 5 |
| PSRAM | 8 MB embedded (AP, 3.3 V), consistent with the "R8" in N16R8 |
| Flash | 16 MB, quad SPI, 3.3 V |
| Crystal | 40 MHz |

| Connector | USB ID | Appears on macOS as | Role |
|---|---|---|---|
| UART connector, labelled "COM" | `1a86:7523` (WCH CH340) | `/dev/cu.usbserial-*` | Flashing and serial logs, auto-reset works |
| Native USB connector, labelled "USB" | `303a:4001` ("Espressif Device") | `/dev/cu.usbmodem*` | ESP32-S3 native USB (GPIO19/20); target for USB HID |

The factory or previously loaded firmware already enumerates on the native port using the TinyUSB stack (PID `0x4001`), which suggests native USB is correctly routed to the connector.

The connector labels on the back of the board were confirmed by unplugging "COM": the CH340 port disappeared and the native USB port remained.

On-board RGB LED: expected to be a WS2812-type LED on GPIO48 (some v1.1 boards use GPIO38); to be confirmed when firmware is first flashed.

Pins to avoid for gamepad inputs on this board: GPIO19/20 (USB), GPIO35–37 (octal PSRAM), and strapping pins GPIO0, 3, 45 and 46 (GPIO0 may still be used for the BOOT button). Use ADC1 pins (GPIO1–10) for analogue inputs.

## Identification checklist

For each joystick module, capture clear front/back photos, markings, connector orientation, pin count, resistance or output measurements where safe, and any vendor datasheet.

For each motor, identify whether it is brushed DC, vibration motor, stepper, servo or another type. Record rated voltage, nominal current, stall/start current, dimensions and mounting details before selecting a driver.

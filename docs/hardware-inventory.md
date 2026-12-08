# Hardware inventory

This is an initial inventory based on parts reported as available. It is not a verified bill of materials.

| Item | Status | Information still needed |
|---|---|---|
| ESP32-S3 N16R8, dual USB-C board | Available; chip and USB ports verified (see below) | Exact vendor/model, schematic, pinout |
| ADS1115 ADC | Available | Breakout-board variant, supply voltage, I²C address, input wiring |
| PCF8574 GPIO expander | Available | Board variant, address, interrupt wiring |
| INA219 current/voltage monitor (I²C) | Available (being located, 2026-12-08) | Module variant, shunt value (often 0.1 Ω), I²C address; for bench power measurements, see [planned features](planned-features.md#power-measuring-and-saving) |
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

On-board RGB LED: WS2812-type LED on **GPIO48**, confirmed by the PoC firmware on 2026-12-07.

### Known quirks (macOS host, through an Anker USB hub)

- **Reads over "COM" are corrupted; writes are fine.** `esptool read-flash` over the CH340 (chip revision 6.12) lost bytes in every 4 KB block at every speed from 921600 down to 115200, through the Anker hub and also with a direct USB-C connection, so the hub is not the cause. Flashing over "COM" works, with every block hash-verified. macOS binds Apple's built-in `AppleUSBCHCOM` DriverKit driver; WCH's own CH34xVCPDriver (which creates `/dev/cu.wchusbserial*` ports) is the next thing to try. Until then, use the native "USB" port for flash reads.
- **Flashing and reading over the native "USB" port is reliable.** Put the chip in ROM download mode (hold BOOT, press and release RST, release BOOT); it appears as "USB JTAG_serial debug unit" (`303a:1001`). A full 16 MB read took about 2 minutes, and a flash about 20 seconds.
- **After flashing in download mode, press RST** (or replug). esptool's reset over the native port left the chip in the bootloader.
- **Some USB-C to USB-C cables are not detected on "COM"** (two tried, no device appeared); one later worked. Charge-only cables are common; label the cables that carry data.
- **Opening the "COM" port resets the board**, even with DTR and RTS held low. Expect a reboot, and a USB/BLE reconnect, each time a serial monitor or script connects.

A full backup of the original firmware was saved locally (not in git) as `firmware/backups/esp32s3-n16r8-original-20261207.bin`, SHA-256 `d73b6dd5a15e469a30629798664fb6e9e5c0ee30ef2679d75858d97a72b6fb15`, verified against the chip.

Pins to avoid for gamepad inputs on this board: GPIO19/20 (USB), GPIO35–37 (octal PSRAM), and strapping pins GPIO0, 3, 45 and 46 (GPIO0 may still be used for the BOOT button). Use ADC1 pins (GPIO1–10) for analogue inputs.

## Identification checklist

For each joystick module, capture clear front/back photos, markings, connector orientation, pin count, resistance or output measurements where safe, and any vendor datasheet.

For each motor, identify whether it is brushed DC, vibration motor, stepper, servo or another type. Record rated voltage, nominal current, stall/start current, dimensions and mounting details before selecting a driver.

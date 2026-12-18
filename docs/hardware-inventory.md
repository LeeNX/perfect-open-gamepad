# Hardware inventory

This is an initial inventory based on parts reported as available. It is not a verified bill of materials.

| Item | Status | Information still needed |
|---|---|---|
| ESP32-S3 N16R8, dual USB-C board | Available; chip and USB ports verified (see below) | Exact vendor/model, schematic, pinout |
| ESP32-C3 Super Mini, marked HW-466AB (the TMR stick bench) | Available; chip and pin labels verified ([see below](#esp32-c3-board-verified-details)) | Board maker; pin labels read on the bench board itself |
| ADS1115 ADC | Available | Breakout-board variant, supply voltage, I²C address, input wiring |
| PCF8574 GPIO expander | Available | Board variant, address, interrupt wiring |
| INA219 current/voltage monitor (I²C) | Available (being located, 2026-12-08) | Module variant, shunt value (often 0.1 Ω), I²C address; for bench power measurements, see [planned features](planned-features.md#power-measuring-and-saving) |
| MPU6050 IMU | Available | Breakout variant, voltage compatibility |
| Xbox TMR replacement joystick | Available | Manufacturer, part number, pinout, supply and output range |
| PlayStation TMR replacement joystick | Available | Manufacturer, part number, pinout, supply and output range |
| "JoyStick" breakout board (black, one thumbstick) | Available; wired on the rig, X, Y and the switch working ([measured](#joystick-breakout-measured-2026-12-11-and-12)) | The Y potentiometer's resistance; which header really carries X and which Y |
| Loose analogue stick, metal frame with blue and green side parts, and a separate black thumbstick cap | Available; in the parts box photo | What it is (possibly one of the TMR replacements above), pinout, supply and output range |
| Other joystick modules | Possible | Identify and document |
| 4×4 keypad, 16 tact switches ("CMU 4X4 16KEY TACT SWITCH KEYPAD") | Available; in the parts box photo | Matrix wiring (8 pins: R1–R4, C1–C4 by the board's labels); the firmware can't scan a matrix yet |
| "ESP32S 38P" expansion board (Goouuu, purple) | Available; in the parts box photo | Made for the 38-pin ESP32 DevKit, not the S3 board here; possibly useful for a classic ESP32 HIL board |
| 12-LED RGB ring, marked WCMCU-2812B-12 | Available; in the parts box photo; wired and working on 3.3 V ([see below](#led-ring-what-is-known)) | LED type confirmed by test, current at chosen brightness, whether 3.3 V data is reliable |
| USB power bank | Available | Output current, whether it has an "always on" or low-current mode (some switch off at low load) |
| Motors | Available, unidentified | Motor type, rated voltage/current, stall current, dimensions |
| Battery | Not in first prototype | Chemistry, voltage range, protection and charging strategy |

## Parts box (2026-12-09)

![The parts box: a 4×4 keypad, a loose analogue stick and thumbstick cap, the ESP32-S3 N16R8 board, a "JoyStick" breakout board, a 12-LED ring and an ESP32S 38P expansion board](images/parts-box-2026-12-09.jpg)

What the labels in the photo show; nothing here has been measured yet.

- **ESP32-S3 board:** module marked "S3-N16R8"; two USB-C connectors; BOOT and RST buttons; on-board RGB LED. Header labels include GPIO1, GPIO2, GPIO21 and GPIO48 on one row and 3V3 on the other.
- **"JoyStick" breakout:** three 3-pin right-angle headers, each labelled GND, VCC and a signal: S-X, S-Y and S-K (the push switch, by its name). An X/Y direction marking is printed on the board. Pin order in [its own section](#joystick-breakout-labels-2026-12-10).
- **4×4 keypad:** 16 tact switches on a green board, an 8-pin header labelled R1–R4 and C1–C4.
- **12-LED ring:** 12 RGB LEDs of the WS2812 package style on a black ring.
- **Expansion board:** labelled "ESP32S 38P/V4/Goouuu Expansion board", with a barrel jack, micro-USB and USB-C power inputs, a 3.3 V / 5 V jumper and power LED. Its pin labels (P23, P22, …) follow the classic ESP32 DevKit.

## "JoyStick" breakout: labels (2026-12-10)

![The "JoyStick" breakout from above: three right-angle headers on the left edge labelled S-Y/VCC/GND, S-X/VCC/GND and S-K/VCC/GND, and an X/Y direction marking at the bottom right](images/joystick-breakout-2026-12-10.jpg)

Read from the board's silkscreen and the potentiometer's marking in the photos; nothing here has been measured yet.

Seen from the stick side, with the headers on the left edge and their pins pointing left, the headers read from top to bottom:

| Header | Pins, top to bottom |
|---|---|
| S-Y | S-Y, VCC, GND |
| S-X | S-X, VCC, GND |
| S-K | S-K, VCC, GND |

- In every header the signal pin is the top one (nearest the edge with the stick's black lever) and GND the bottom one.
- The direction marking at the bottom right shows Y pointing left, towards the headers, and X pointing down, towards the "JoyStick" text.
- One of the stick's potentiometers, seen from the side, is marked "B10" followed by a digit that isn't readable in the photo (3 or 2), and "3810". The usual code "B103" would mean a 10 kΩ linear potentiometer; the resistance is still to be measured.

  ![Side view of the "JoyStick" breakout: the stick's potentiometer, marked B10? and 3810, with the right-angle headers to the right](images/joystick-breakout-side-2026-12-10.jpg)

- Each corner has a square and a round pad. They look like plated through-holes rather than mounting holes; not measured.
- The meter checks listed here at first are now done; see the next section.

## "JoyStick" breakout: measured (2026-12-11 and 12)

With a multimeter, board unpowered, by the maintainer (2026-12-11):

- **VCC and GND:** the three VCC pins are joined, and so are the three GND pins, so one header's VCC and GND power the whole stick. VCC to GND reads about 4.3 kΩ (the two potentiometers in parallel), so no short.
- **X potentiometer:** about 8.5–8.7 kΩ end to end. In circuit, the wiper read 3.2 / 3.2 kΩ to the two ends at centre, and 0.07 / 4.37 kΩ at the ends of travel.
- **Y potentiometer:** not measured yet.
- **Switch (S-K):** pressing it connects S-K to GND (about 0.05 kΩ). The board has its own 10 kΩ pull-up from S-K to VCC, so S-K reads high at rest and low when pressed, and goes straight to a button input.

On the rig at 3.3 V, `esp32s3-rig` firmware (2026-12-12):

- Both stick outputs, on GPIO1 and GPIO2, swing the full ADC range, 0 to 4095, and return to about 2008 and 1978 at rest (`RAW?`).
- S-K on GPIO17 works as button 6, in the WB and in a gamepad tester.
- Not checked: which of GPIO1 and GPIO2 carries the S-X header and which S-Y. The WB's Reverse and Swap settings make the stick's directions right either way.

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

## ESP32-C3 board: verified details

Checked on 2026-12-18 over its only USB-C port, with `esptool chip-id`, then flashed with the TMR stick bench firmware (`firmware/tmr-bench-c3`) with PlatformIO, auto-reset and all.

| Property | Result |
|---|---|
| Chip | ESP32-C3 (QFN32), revision v0.4, single core, 160 MHz, Wi-Fi and BLE 5 |
| Flash | 4 MB embedded (XMC) |
| Crystal | 40 MHz |
| USB | the chip's own USB Serial/JTAG, "USB JTAG_serial debug unit" (`303a:1001`), `/dev/cu.usbmodem*`; no USB-to-UART chip |

**Pin labels** (photo of the underside, 2026-12-18, of an unused board from the same bag as the bench board): printed "HW-466AB", "ESP32-C3", "SuperMini". Seen from underneath with USB-C at the top, the left row reads 5V, G, 3.3, 4, 3, 2, 1, 0 and the right row 5, 6, 7, 8, 9, 10, 20, 21, top to bottom. From the top (components up) the rows swap sides. This matches the commonly published Super Mini layout; the bench board's own labels aren't read yet, since it sits in a breadboard.

With nothing connected, its ADC1 pins (GPIO0, 1 and 4) read about 100–450 mV of noise through `analogReadMilliVolts()` at 11 dB.

## LED ring: what is known

Markings read off the board on 2026-12-11:

| Property | Result |
|---|---|
| Board marking | `WCMCU-2812B-12` |
| Pads | `DI`, `5V`, `GND`, `DO` |

Wiring for the PoC: `DI` to GPIO21, `5V` to the board's 5V pin, `GND` to GND. `DO` is the data output for chaining another ring or strip, and stays unconnected.

A 300–500 Ω resistor should go in series with `DI`, close to the ring: it limits current into the data pin and reduces ringing on the wire. The first test wiring (2026-12-12) has none, because none was to hand; fit one when available, and add one to any build instructions or parts list. Until then, the ring's `5V` pad is fed from the board's 3V3 pin, so its data and supply are at the same level (dimmer, and slightly below the WS2812B's rated 3.5 V minimum).

**First test, 2026-12-12:** with `DI` on GPIO21 (no resistor) and the `5V` pad fed from 3V3, the `esp32s3-rig` build lit all 12 LEDs in the link colour, the same as the on-board LED, with no flicker or wrong colours seen. So the ring's data input works with the ESP32-S3's 3.3 V signal when the ring runs on 3.3 V. Photo in the [build log](build-log.md#2026-12-12-the-led-ring-lights-up).

**LED order, 2026-12-12:** lighting LEDs one at a time (`RING <n>`) showed that LED 0, the first on the chain, is the one next to the `DI`/`5V`/`GND`/`DO` pads. Which LED ends up at 12 o'clock depends on how the ring is mounted; set it with `ringoff` (the WB's LED ring card) once it's mounted. Mounted in the demo tray's ring holder (2026-12-12), LED 4 is at 12 o'clock (`ringoff 4`), and the chain runs clockwise; the update display and player numbers then showed in the right places.

Still to check: the marking suggests WS2812B LEDs, but that hasn't been confirmed. If they are, the WS2812B datasheet gives a supply of 3.5–5.3 V and a minimum data "high" of 0.7 × supply (3.5 V on 5 V), so the ESP32-S3's 3.3 V data is below specification at 5 V. It often works anyway; record here whether it does on this ring at 5 V, the current drawn at the firmware's brightness, and which LED index points "up" for `POC_RING_OFFSET`.

## Identification checklist

For each joystick module, capture clear front/back photos, markings, connector orientation, pin count, resistance or output measurements where safe, and any vendor datasheet.

For each motor, identify whether it is brushed DC, vibration motor, stepper, servo or another type. Record rated voltage, nominal current, stall/start current, dimensions and mounting details before selecting a driver.

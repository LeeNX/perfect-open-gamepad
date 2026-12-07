# Hardware inventory

This is an initial inventory based on parts reported as available. It is not a verified bill of materials.

| Item | Status | Information still needed |
|---|---|---|
| ESP32-S3 N16R8, dual USB-C board | Available | Exact vendor/model, schematic, connector routing, pinout |
| ADS1115 ADC | Available | Breakout-board variant, supply voltage, I²C address, input wiring |
| PCF8574 GPIO expander | Available | Board variant, address, interrupt wiring |
| MPU6050 IMU | Available | Breakout variant, voltage compatibility |
| Xbox TMR replacement joystick | Available | Manufacturer, part number, pinout, supply and output range |
| PlayStation TMR replacement joystick | Available | Manufacturer, part number, pinout, supply and output range |
| Other joystick modules | Possible | Identify and document |
| Motors | Available, unidentified | Motor type, rated voltage/current, stall current, dimensions |
| Battery | Not in first prototype | Chemistry, voltage range, protection and charging strategy |

## Identification checklist

For each joystick module, capture clear front/back photos, markings, connector orientation, pin count, resistance or output measurements where safe, and any vendor datasheet.

For each motor, identify whether it is brushed DC, vibration motor, stepper, servo or another type. Record rated voltage, nominal current, stall/start current, dimensions and mounting details before selecting a driver.

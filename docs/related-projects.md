# Related projects and integration

This page covers the author's own projects that this gamepad integrates with. For the wider open-source projects that inspired this one, see [acknowledgements](acknowledgements.md).

## BLE HID host testing

Reuse the existing [ESP32 BLE Gamepad HIL](https://github.com/LeeNX/ESP32-BLE-Gamepad-HIL) repository for host-side HID testing and observation. Extend it only where a concrete gap is identified; avoid building a second, overlapping host test harness.

## Robot consumers

The controller may ultimately be useful with:
- [eduBot](https://gitlab.com/leet/edubot)
- [Chappie da Antbot Battler](https://gitlab.com/leet/chappie-da-antbot-battler)

Keep the gamepad's logical axis/button mapping configurable so robot projects can define their own control profiles. Robot-specific safety interlocks and command limits belong in the robot application, not solely in the gamepad firmware.

# Related projects and integration

This page covers the author's own projects that this gamepad integrates with. For the wider open-source projects that inspired this one, see [acknowledgements](acknowledgements.md).

## BLE HID host testing

Reuse the existing [ESP32 BLE Gamepad HIL](https://github.com/LeeNX/ESP32-BLE-Gamepad-HIL) repository for host-side HID testing and observation. Extend it only where a concrete gap is identified; avoid building a second, overlapping host test harness.

### Keeping the serial command set in step

The PoC firmware's console follows the HIL's serial protocol (`docs/serial-protocol.md` in the HIL repository). Commands both define must keep the same names, arguments and reply formats. See [command-set.md](command-set.md) for the mapping.

**To do — update the HIL to match:** this project added HIL-style commands the HIL does not have yet: `HELP`, `PROTO?`, `LINK?`, `STATE?`, `DEBUG?`/`DEBUG ON|OFF`, `GET`/`SET`/`SAVE`/`DEFAULTS`/`REBOOT`, and `AUTH`/`LEVEL?`/`LOGOUT`. Review the list under "Candidates for the HIL" in [command-set.md](command-set.md), add the ones that fit to the HIL's `hil_runner` and `docs/serial-protocol.md`, then mark them as shared here.

## Robot consumers

The controller may ultimately be useful with:
- [eduBot](https://gitlab.com/leet/edubot)
- [Chappie da Antbot Battler](https://gitlab.com/leet/chappie-da-antbot-battler)

Keep the gamepad's logical axis/button mapping configurable so robot projects can define their own control profiles. Robot-specific safety interlocks and command limits belong in the robot application, not solely in the gamepad firmware.

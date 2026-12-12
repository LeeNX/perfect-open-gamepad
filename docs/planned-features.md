# Planned features

Ideas that are agreed in principle but not built yet, with enough design to start from. Each one is built in small steps, measured, and recorded in the usual places when it lands. "WB" is the POG Workbench ([workbench/](../workbench/README.md)).

## Host slots: quick reconnect to up to 5 hosts

**Goal:** remember up to 5 Bluetooth hosts (PC, phone, tablet, console, …) and switch between them without pairing again, like the "easy-switch" buttons on some keyboards and controllers.

How Bluetooth LE reconnection works, and what that means here:

- A gamepad doesn't connect *to* a host; it advertises, and a bonded host reconnects to it. Bonds (the keys from pairing) already survive restarts, so a single host reconnects today without re-pairing.
- Switching hosts means choosing **which bonded host may connect**. The firmware puts only that host in the controller's accept list (the same mechanism as the HIL's `ALLOW`), and advertises to it, using directed advertising for a fast reconnect where the host supports it.
- Hosts with Bluetooth privacy use changing random addresses. The bond holds the key (IRK) that resolves them, so the accept list matches the host by its identity, not by whatever address it shows today.
- **Pair new:** a deliberate action (button hold, or from the WB) advertises openly so a new host can pair; the new bond goes into the selected slot, replacing what was there.
- USB isn't a slot: plugging into USB always works, as now.

Steps and limits:

- **Done:** the NimBLE library kept 3 bonds by default; the firmware now keeps 8 (5 slots plus room for test hosts), and 40 notification subscriptions to go with them. They are set as `-DMYNEWT_VAL_BLE_STORE_MAX_BONDS=8` and `-DMYNEWT_VAL_BLE_STORE_MAX_CCCDS=40`, because the Arduino core's `sdkconfig.h` already defines `CONFIG_BT_NIMBLE_MAX_BONDS` (as 3), so a `-DCONFIG_BT_NIMBLE_MAX_BONDS` flag is overridden. Each bond uses a little NVS.
- Store slot → host identity address, plus a user-set label, in NVS.
- **Default labels from the host:** after a host connects, read its GAP Device Name characteristic (most desktop and Android hosts publish one) and use it as the slot's label until the user sets one.
- Console commands, following the HIL's `ALLOW`/`BAN`/`BONDS?` style (new ones become HIL candidates in [command-set.md](command-set.md)):
  - `HOSTS?`: `HOSTS active=<n> 1=<addr>/<label>/<bonded> 2=… ` (one line, like `SLOTS?`)
  - `HOST <n>`: switch to slot n (disconnect the current host, reconnect to n)
  - `HOST PAIR <n>`: open pairing for slot n
  - `HOST FORGET <n>` and `HOST LABEL <n> <text>`
- **Feedback:** host slot number on the LED ring (below), and a hosts panel in the WB: each slot's label, whether it's bonded, which one is connected, last seen, and its signal strength (RSSI).
- To check while building: how each OS (Windows, macOS, Linux, Android, iOS) behaves when the gamepad switches away and back, and how long reconnection takes; whether directed advertising helps on each.

## Naming and managing lists in the WB

Everything the gamepad keeps a list of should be listable and nameable from the WB, not only from console commands:

- **Hosts** (slots 1–5): label, rename, switch, pair a new host into a slot, forget.
- **Profiles:** name, rename, copy, reset, choose the active one; each profile's colour for the ring.
- **Allow list** (hosts that may connect, as the HIL's `ALLOW`) and **ban list** (`BAN`/`UNBAN`): list, add the connected host, remove, and a label per entry, so addresses aren't the only way to tell them apart. **Built:** `ALLOW`/`BAN`/`UNBAN`/`BAN?`/`IDENT?` in the HIL's formats, `HOSTS?`, `HOST LABEL` and `HOST FORGET`, and the WB's Bluetooth hosts card. Host slots and switching build on them next.
- **Firmware slots:** version per slot, which one runs, switch (`BOOT`).

Labels are stored on the gamepad (NVS), so every computer running the WB shows the same names. They are short (up to about 20 characters) and can't contain the console's separators, or are sent quoted like `blename`. Renaming needs admin level; listing needs read level. New commands follow the HIL's style and are recorded in [command-set.md](command-set.md); for example `HOST LABEL <n> <text>`, `PROFILE NAME <n> <text>`, `ALLOW LABEL <addr> <text>`.

## LED ring: what it shows

The 12-LED ring (WS2812-type, on hand) as a clock face. One thing is shown at a time: an event (connect, switch, pair, profile change, low battery) takes over for a few seconds, then the ring returns to its idle display or switches off.

| Information | LEDs | Colour | When |
|---|---|---|---|
| Host slot | 1–5 LEDs from 12 o'clock | Blue; green for USB | Blinking while waiting for that host; solid for 2 s on connect; fast white blink while pairing |
| Player number | 1–4 LEDs at 12, 3, 6 and 9 o'clock | White | **Built** as `ringmode player`; the number comes from the host with `blemode sinput` (SInput over Bluetooth), or from `PLED` |
| Profile number | 1–N LEDs | Each profile's own colour | For 2 s after switching profile |
| Battery level | Arc of 1–12 LEDs | Green → amber → red | On request (button hold or WB), at start-up; red blink when low |
| Signal strength (RSSI) | Arc of 1–12 LEDs from 12 o'clock | Green, amber, red by strength | **Built** as `ringmode signal` (weakest link); later also on request and in config mode |
| Config mode | All 12, slow breathing | Purple | While in config mode |
| Error | Alternate LEDs | Red | Failed update, rolled back, low battery shutdown |

Notes:

- **Player number** isn't sent to generic HID gamepads by most hosts; it comes from console-style protocols (XInput and similar) or a host app. Show it only when there is one.
- Keep it readable for colour-blind users: every item also differs by LED **count and position**, not colour alone.
- The stick pointer (current PoC behaviour) becomes a debug/config-mode display.

## Power: measuring and saving

The ring may be the largest power user after the radio, so measure before deciding.

What to expect (to be measured on our parts):

- A WS2812-type LED draws up to about 60 mA at full white (about 20 mA per colour), so 12 LEDs could draw over 700 mA. At the PoC's default brightness (32 of 255) and one colour, it's a few mA per lit LED.
- Each LED's controller chip also draws current when the LED is **off** (around 1 mA each in common measurements), so a ring set to black still draws roughly 5–12 mA. Only **cutting its power** saves that: a high-side P-MOSFET or a load switch on the ring's supply, driven by a GPIO.
- WS2812s powered from 5 V may not read 3.3 V data reliably (their logic threshold is about 0.7 × supply). Options: a level shifter, or powering the ring a little below 5 V. Already listed as a check in the [hardware inventory](hardware-inventory.md).

Measuring on the bench:

- **With parts on hand:** the ADS1115 ADC can measure current across a small shunt resistor (for example 0.1–1 Ω) in the ring's supply, using its differential input and ±0.256 V range (about 8 µV per step, so about 8 µA per step with a 1 Ω shunt). Put the shunt in the ring's ground lead (low side) so the inputs stay within the ADC's supply range; the drop is small enough not to upset the data signal.
- **INA219 (on hand):** an I²C current and bus-voltage monitor module made for exactly this. With the usual 0.1 Ω shunt it measures up to about 3.2 A, at about 0.8 mA per step in its widest range, or finer in its lower ranges; that suits the ring and the whole board, though not sleep currents in the µA range. Put it high-side in the 5 V feed to the ring (or to the whole board), and read it over I²C. The INA226 (finer resolution) and INA3221 (three rails at once) are possible later additions.
- **No-code check:** an inline USB-C power meter between the power bank and the board shows the total.
- Readings would appear in `STATS?` (or a `POWER?` query) and in a WB power panel, so they can be logged against brightness and ring patterns.

## Secondary buttons and config mode

**Goal:** a few extra buttons, on an I²C GPIO expander, that wake the ring and enter a **config mode** for the WB.

- **Expander:** the PCF8574 (on hand) gives 8 inputs over I²C, with an interrupt output that goes low when any input changes. Wire its INT pin to a spare GPIO so a press is noticed at once (and can wake the ESP32 from light sleep later), instead of polling I²C. If more inputs or per-pin pull-up control are needed later, the MCP23017 is the usual next step.
- Secondary buttons are for things that don't need gaming latency: show battery or signal, switch host or profile, enter config mode.
- **Config mode** (for example: hold a secondary button for 3 s; the ring breathes purple):
  - shows WB-oriented displays on the ring (signal strength, stick pointer);
  - could be **required** before admin-level commands work over Bluetooth (updates, settings, host changes), as a physical-presence check on top of the PIN;
  - ends on a button press, or after a few minutes idle.
- Keep the main buttons on native GPIO, as now, for latency.

## Suggested order

1. Finish firmware updates: the WB firmware panel (and its Bluetooth speed in Chrome), and the recovery section. Updates themselves work over "COM" and Bluetooth.
2. Host slots (firmware commands, then WB hosts panel), since it's useful without new hardware.
3. Wire the LED ring with a power switch and a shunt on the ADS1115; measure; then the ring displays.
4. PCF8574 secondary buttons and config mode.

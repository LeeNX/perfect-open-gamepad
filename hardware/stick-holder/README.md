# Stick holder: test prints

Test prints towards a holder for a TMR replacement stick for Xbox controllers (the one stamped "K-SILVER" on its frame). The holder will hold the stick so it can be tested, and wires soldered to it, off the controller. What's known about the stick so far is in [docs/joystick-options.md](../../docs/joystick-options.md#findings-k-silver-tmr-stick-for-xbox-controllers).

Made with [OpenSCAD](https://openscad.org/) (2021.01 or later) from [pog-stick-gauge.scad](pog-stick-gauge.scad). Flat prints, no supports, engraved labels facing up. Neither has been checked against the stick yet.

| File | What it's for |
|---|---|
| `pog-stick-footprint-test.stl` | **Print this first.** A 1.6 mm plate (board thickness) with holes where an original Xbox stick's pins and pegs go, from a measured model of the original ([arcsiz on Thingiverse](https://www.thingiverse.com/thing:3372106), CC BY). Press the stick in with its green sensor towards the "B" label. If it drops in, the footprint matches and the plate becomes the holder's base. |
| `pog-stick-gauge.stl` | A fallback if it doesn't fit: hole grids at 2.54 mm and 2.0 mm pitch to find where the pins actually are, plus a copy of the footprint plate. |

```sh
openscad -D 'part="footprint"' -o pog-stick-footprint-test.stl pog-stick-gauge.scad
openscad -o pog-stick-gauge.stl pog-stick-gauge.scad
```

The footprint's pins aren't on a 2.54 mm grid, so the stick doesn't fit perfboard.

# Stick holder: test prints

Test prints towards a holder for a TMR replacement stick for Xbox controllers (the one stamped "K-SILVER" on its frame). The holder will hold the stick so it can be tested, and wires soldered to it, off the controller. What's known about the stick so far is in [docs/joystick-options.md](../../docs/joystick-options.md#findings-k-silver-tmr-stick-for-xbox-controllers).

Made with [OpenSCAD](https://openscad.org/) (2021.01 or later) from [pog-stick-gauge.scad](pog-stick-gauge.scad). Flat prints, no supports, engraved labels facing up.

The footprint test fits the K-SILVER stick: all 14 pins go through, so it has the same footprint as the original. On the first print (0.15 mm layers) the 1.0 mm pin holes came out too tight and had to be opened with a pick; the holes are now 1.4 mm for the pins and 1.2 × 1.8 mm for the frame legs, which haven't been printed yet.

| File | What it's for |
|---|---|
| `pog-stick-footprint-test.stl` | **Print this first.** A 1.6 mm plate (board thickness) with holes where an original Xbox stick's pins and pegs go, from a measured model of the original ([arcsiz on Thingiverse](https://www.thingiverse.com/thing:3372106), CC BY). Press the stick in with its green sensor towards the "B" label. If it drops in, the footprint matches and the plate becomes the holder's base. |
| `pog-stick-wire-plate.stl` | **For measuring the stick without soldering to it.** The footprint plate, 2.8 mm thick and wider (42 × 46 mm), "JOYSTICK SIDE" on top, labels 1.2 mm deep. Underneath, a groove from the edge to each pin hole for the insulated wire (1.2 × 1.0 mm, for solid 24 AWG as in Ethernet cable). On top, a short groove from each pin hole outward for the bared end, bent over, which keeps it apart from its neighbours, and each pin's label beside it: both sensor rows by function from diode-mode readings, **V** (supply), **S** (signal), **G** (ground) (2026-12-13); the switch 1–4, each with its own groove on top too (see [docs/tmr-stick-bench.md](../../docs/tmr-stick-bench.md#naming-the-pins)). Lay each wire in its groove underneath, up through the pin hole, bend the end over on top, then press the stick in: its pin pushes against the wire in the hole. Printed and used for the diode readings in the bench log (2026-12-13): the contacts held while the stick was moved. M3 holes in the corners for the clamp. The frame legs' holes open into a cone underneath (2.4 × 3.0 mm at the face), a pocket for glue or solder to fix the stick to the plate; with PETG, epoxy holds better than superglue, and keep a soldering iron's tip off the plastic. Version 2 (2026-12-13), not printed yet: 0.4 mm thicker, bigger and deeper labels, longer switch grooves, the leg cones. |
| `pog-stick-wire-clamp.stl` | Screws up under the wire plate (four M3 screws through both plates, with nuts: about 10 mm long). Ridges on its top face (0.8 wide, 0.3 high) line up with the wire plate's grooves and press each wire into its groove, so moving the stick or pulling a wire doesn't disturb the contacts. Through-holes clear the pin tips, the pegs and the frame legs, with room to bend the legs gently under the wire plate so the stick stays down while it's moved. Print ridges up. |
| `pog-stick-solder-test.stl` | The footprint plate at 3 mm thick, with a groove in the underside from each pin to the nearest edge (1.4 mm wide, 1.6 mm deep, for 26–30 AWG wire) and a pocket round each pin. Lay a wire in a groove and solder it to the pin inside the plate: the joint stays recessed and the plate takes the strain. Sensor rows go out to the left (A) and front (B), the switch pins to the sides. Printed; the grooves are too narrow for a soldering iron's tip. |
| `pog-stick-socket-bores.stl` | **Print before the socket plate.** Three rows of three sleeve holes at the sensors' 2.5 mm pitch (bores 1.7, 1.8 and 1.9 mm, labelled), each row with a shared counterbore for the flanges. Press sleeves into each row and pick the bore that holds them without splitting the thin wall between neighbours; set `sk_bore` to it. Printed: 1.8 mm holds the sleeves, with the walls between intact, but the stick's flat pins are loose in them. |
| `pog-stick-socket-plate.stl` | The footprint plate at 3 mm thick with tubular pin sleeves (Mill-Max style, the same ones as the CYD keypad case) pressed in from above, so the stick plugs in and nothing is soldered to it. The sleeves' tails stand 1.2 mm below the plate: solder the wires there, with the sleeves already pressed in. Fits the same shell as the solder test. The sleeves take pins 0.64–0.9 mm across; the stick's flat pins haven't been measured yet, so check they grip. Not printed: the bore test showed the stick's flat pins are loose in the sleeves (see below). |
| `pog-stick-shell.stl` | A shell for testing on the desk, like a controller's top half: the stick comes up through a 22 mm hole in the top. Solder the wires to the solder-test plate, then push the plate (stick on top) up into the shell from below until it meets the corner stops; small bumps on the walls snap under it. The wires drop out of the grooves into a 6 mm space under the plate and leave through the notch in the back edge (the switch end). A flared skirt keeps it steady, with M3 holes to screw it down. About 55 × 59 × 22.5 mm; printed upside down, no supports. The height inside assumes the body stands 10.5 mm above the plate, from the model of the original. Printed: it fits, but the stick could be held tighter. |
| `pog-stick-gauge.stl` | A fallback if it doesn't fit: hole grids at 2.54 mm and 2.0 mm pitch to find where the pins actually are, plus a copy of the footprint plate. |

```sh
openscad -D 'part="footprint"' -o pog-stick-footprint-test.stl pog-stick-gauge.scad
openscad -D 'part="wire-plate"' -o pog-stick-wire-plate.stl pog-stick-gauge.scad
openscad -D 'part="wire-clamp"' -o pog-stick-wire-clamp.stl pog-stick-gauge.scad
openscad -D 'part="solder-test"' -o pog-stick-solder-test.stl pog-stick-gauge.scad
openscad -D 'part="socket-bores"' -o pog-stick-socket-bores.stl pog-stick-gauge.scad
openscad -D 'part="socket-plate"' -o pog-stick-socket-plate.stl pog-stick-gauge.scad
openscad -D 'part="shell"' -o pog-stick-shell.stl pog-stick-gauge.scad
openscad -o pog-stick-gauge.stl pog-stick-gauge.scad
```

The footprint's pins aren't on a 2.54 mm grid, so the stick doesn't fit perfboard.

## Status: parked (2026-12-11)

The stick fits the footprint, but there's no easy way to connect to it yet: the grooves are too narrow for an iron, and the pin sleeves don't grip the flat pins. See [the findings in docs/joystick-options.md](../../docs/joystick-options.md#holder-where-it-stands-parked-2026-12-11). Measurements continue with wires attached to the pins: see [docs/tmr-stick-bench.md](../../docs/tmr-stick-bench.md).

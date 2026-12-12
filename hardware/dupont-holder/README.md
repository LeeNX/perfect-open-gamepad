# Dupont gang holder (test model v1)

Single Dupont jumpers pushed onto header pins work loose and fall off, especially from below, as in the [demo tray](../demo-tray/README.md). This holder keeps a row of six housings together as one block and clamps their wires, so a tug on the wires goes into the holder, not the pins. No soldering, no new connectors: it uses the jumpers you already have.

![The holder: base with six housings, lid lifted above it](preview.png)

Cheap knock-off jumpers make this worse: their housings grip the pins loosely, and a loose one can come and go while you test, which looks like a software fault. Until the holder is tried, a dab of hot glue over the housings and pins holds them on (see the [build log](../../docs/build-log.md)), but it has to be peeled off to move a wire.

It's two prints and four M3 screws, and you can change it by editing the numbers in [pog-dupont-holder.scad](pog-dupont-holder.scad) ([OpenSCAD](https://openscad.org/), 2021.01 or later).

| Part | What it does |
|---|---|
| Base | A pocket for six housings side by side, open at the front, where they stand out by 1 mm so they still seat fully on the header. A back wall with one slot per wire: pushing the row onto the pins presses the housings against it. A channel for the wires behind it. Four M3 heat-set inserts. |
| Lid | A flat plate screwed down onto the base. It presses on the housings, which stand 0.2 mm above the base (friction grip). A rib underneath presses the wires into their channel (strain relief). |

Size: 31.2 × 25 mm, base 6.7 mm tall, lid 3.9 mm with its rib.

## Status: test model, dimensions not verified

The sizes are typical values, marked `MEASURE` in the `.scad` file. Before printing the holder:

1. Measure and set:

   | Parameter | What to measure | Current value |
   |---|---|---|
   | `housing_w`, `housing_h` | One Dupont housing's width and height | 2.54, 2.54 mm |
   | `housing_l` | One housing's length | 14 mm |
   | `wire_d` | Jumper wire outside diameter | 1.4 mm |
   | `insert_hole_d`, `insert_l` | Hole for the insert, and its length. The inserts are the AXK kit's `M3*5-4.2` (M3, 5 mm long, 4.2 mm across the knurls); the hole is a little smaller so the knurls melt in | 3.8, 5 mm |

2. Print the **fit test**. It has two pieces:
   - **Three row pockets** of 6-housing width, at 0.2, 0.4 and 0.6 mm extra width (engraved beside each). Push six housings into each. Pick the one where they go in by hand, side by side, without being forced or falling out, and set `fit` to it.
   - **Three insert holes**, at 3.6, 3.8 and 4.0 mm (engraved). Set an insert into each with the soldering iron. Pick the one where it goes in straight and doesn't spin when you drive a screw in, and set `insert_hole_d` to it.
3. Print the base and the lid.

Record measured sizes and the chosen `fit` and `insert_hole_d` here, with how they were found.

## Printing

```sh
openscad -o pog-dupont-holder-base.stl pog-dupont-holder.scad
openscad -D 'part="lid"' -o pog-dupont-holder-lid.stl pog-dupont-holder.scad
openscad -D 'part="fit-test"' -o pog-dupont-holder-fit-test.stl pog-dupont-holder.scad
```

The STLs are already turned for printing, and none needs **supports**: the base and fit test print as they sit, open side up; the lid prints flat face down, rib up. The fit test prints the same way up as the base, so it tests what the base will get.

- PLA is fine. PETG holds clamp pressure better over months, so switch to it if the lid's grip fades.
- 0.2 mm layers, 3 walls, 20 % infill or more round the inserts.

## Assembly

1. Set the four M3 inserts into the base with a soldering iron, flush with the top.
2. Push the six jumpers' housings into the pocket, wires through the slots in the back wall, front ends standing out at the front.
3. Lay the wires flat in the channel.
4. Put the lid on, rib down over the wires, and fit four M3 × 8 mm screws. Tighten evenly until the housings no longer slide; don't crush them.
5. Push the whole row onto the header.

## Ideas for later

Fixing the holder to the demo tray (or the board's base) so the row can't be levered off; other row lengths, and two rows; a version for the TMR stick modules' pins, whose pitch isn't known yet.

## Licence

CERN-OHL-S-2.0, like the project's other hardware designs; see [LICENSING.md](../../LICENSING.md).

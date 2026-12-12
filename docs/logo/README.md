# The POG mark

The Perfect Open Gamepad (POG) mark: a gamepad outline, open at the top, with radar arcs coming out of the opening for the wireless link, and an orbit passing behind it, a nod to LeeNX.

<img src="pog-mark.svg" width="156" alt="The POG mark"> &nbsp; <img src="pog-mark-small.svg" width="66" alt="The POG mark, small"> &nbsp; <img src="pog-mark-16.svg" width="32" alt="The POG mark, 16 px">

| File | Use |
|---|---|
| [pog-mark.svg](pog-mark.svg) | The full mark, with the orbit: the README, documents, anything shown larger than about 64 px. |
| [pog-mark-small.svg](pog-mark-small.svg) | Without the orbit, with heavier lines, for about 24 to 64 px; the WB's header (`workbench/logo.svg` is a copy). The orbit's thin line disappears at these sizes. |
| [pog-mark-16.svg](pog-mark-16.svg) | Simplified for 16 px: one radar arc and one dot for the buttons; the WB's favicon (`workbench/favicon.svg` is a copy). |
| [../../hardware/logo/pog-mark.scad](../../hardware/logo/pog-mark.scad) | The full mark in OpenSCAD, in one colour with a heavier orbit, for engraving; the demo tray uses it. |

The SVGs switch to light lines on a dark background by themselves (`prefers-color-scheme`).

## Colours

| Part | Light background | Dark background |
|---|---|---|
| Pad, stick, buttons | `#5B2EB8` | `#FFFFFF` |
| Radar | `#1E88E5`, the outer arcs at 70 % and 40 % | `#2FC0F5` |
| Orbit | gradient `#3B8BF0` → `#2FC0F5` → `#8FDB4C`, at 80 % | the same |
| Orbit's dots | `#1E88E5` and `#6CBF3A` | the same |

Engraved or printed in one colour, everything is one colour at full strength, and the orbit's line goes from 2.2 to 3 units, so that it still prints.

## Using it

The mark is under the project's documentation licence, [CC BY-SA 4.0](../../LICENSING.md), like the other images. It stands for this project, though, like the name: see [The name](../../LICENSING.md#the-name) for using it on something of your own.

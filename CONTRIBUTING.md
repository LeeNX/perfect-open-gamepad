# Contributing

Feedback and suggestions are welcome at any stage of the project, including questions, corrections, pointers to existing projects, and ideas for doing more with fewer or cheaper parts. Opening an issue is enough; you don't need to send code.

Contributions should preserve the project's breadboard-first, parts-on-hand and measurement-led approach.

- Prefer solutions that use parts already in the [hardware inventory](docs/hardware-inventory.md). If you suggest a new part, explain what gap it fills and roughly what it costs.

- Document exact hardware revisions and wiring.
- Do not publish an unverified pinout as fact.
- Include test conditions and raw measurements.
- Keep hardware drivers separate from logical controls.
- Keep BLE HID regression testing compatible with the existing HIL project.
- Prefer small, reviewable changes with a clear test procedure.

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

## Checks

CI runs formatting, lint and the firmware unit tests on every push and pull request, on GitHub Actions and on Gitea Actions ([`.github/workflows/ci.yml`](.github/workflows/ci.yml)). Run the same checks locally before pushing:

```sh
npm ci                  # once: Prettier and ESLint
scripts/check.sh        # everything; or: format, lint, test
scripts/check.sh fix    # apply the formatters
```

The script needs [uv](https://docs.astral.sh/uv/) and Node.js; see [development setup](docs/development-setup.md) for installing them on Windows, Linux and macOS. Tool versions are pinned in the script and in `package.json`, so local results match CI.

| Code | Formatting | Lint |
|---|---|---|
| Firmware C++ | clang-format ([`.clang-format`](.clang-format)) | cppcheck |
| Web app (JS, HTML, CSS) | Prettier ([`.prettierrc.json`](.prettierrc.json)) | ESLint ([`eslint.config.js`](eslint.config.js)) |
| Python tools | ruff format ([`ruff.toml`](ruff.toml)) | ruff check |

Firmware unit tests run on the computer, without a board: `pio test -e native` in `firmware/poc-gamepad`.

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

CI runs formatting, lint and the firmware unit tests on every push and pull (or merge) request, on GitHub Actions and Gitea Actions ([`.github/workflows/ci.yml`](.github/workflows/ci.yml)) and on GitLab CI ([`.gitlab-ci.yml`](.gitlab-ci.yml)). Every host runs the same `scripts/` underneath. Run the same checks locally before pushing:

```sh
npm ci                  # once: Prettier and ESLint
scripts/check.sh        # everything; or: format, lint, test
scripts/check.sh fix    # apply the formatters
```

The script needs [uv](https://docs.astral.sh/uv/) and Node.js; see [development setup](docs/development-setup.md) for installing them on Windows, Linux and macOS. Tool versions are pinned in the script and in `package.json`, so local results match CI.

| Code | Formatting | Lint |
|---|---|---|
| Firmware C++ | clang-format ([`.clang-format`](.clang-format)) | cppcheck |
| Workbench (JS, HTML, CSS) | Prettier ([`.prettierrc.json`](.prettierrc.json)) | ESLint ([`eslint.config.js`](eslint.config.js)) |
| Python tools | ruff format ([`ruff.toml`](ruff.toml)) | ruff check |

Firmware unit tests run on the computer, without a board: `pio test -e native` in `firmware/poc-gamepad`.

The checks are skipped for pushes that change only documentation, and a newer push cancels checks still running for an older one.

### Firmware builds

To save CI time, the firmware is built only when asked for ([`.github/workflows/firmware.yml`](.github/workflows/firmware.yml), and the `firmware` job in [`.gitlab-ci.yml`](.gitlab-ci.yml)):

- on branches named `firmware-build/…` or `release/…`
- on pull or merge requests labelled `firmware-build`
- by starting the "Firmware" workflow by hand (on GitLab: "Run pipeline")

Version tags (`v…`) build and publish a release instead; see [RELEASE.md](RELEASE.md).

Each build keeps `firmware.factory.bin` (whole flash, write at 0x0), `firmware.bin` (app only) and their SHA-256 sums as a workflow artifact for 30 days.

## Changelog and releases

Add a line under `## [Unreleased]` in [CHANGELOG.md](CHANGELOG.md) for each change that matters to someone using the project. Releases are made with `scripts/release.sh`; see [RELEASE.md](RELEASE.md).

## Licensing your contribution

The project's licences are explained in [LICENSING.md](LICENSING.md). By sending a contribution (code, documentation, drawings, designs or data) you agree that:

1. it is your own work, or you have the right to contribute it, and you say where any part of it came from;
2. it is licensed under the project's licence for that kind of material (GPL-3.0-or-later, CC-BY-SA-4.0 or CERN-OHL-S-2.0);
3. you also give the maintainer (C.Lee Taylor) a permanent, worldwide, royalty-free, non-exclusive right to use, change and license it under other terms as well, including commercial licences, so the project can offer [commercial licences](LICENSING.md#commercial-licences).

You keep the copyright in your contribution, and it stays available to everyone under the open licence. If you can't agree to point 3, say so in the issue or pull request before you start; small fixes can usually be redone another way.

Sign your commits off (`git commit -s`) to show you agree.

## AI assistance

Some of this project is written with AI coding assistants. Commits made with AI help carry an `AI-Tokens:` trailer recording the tokens used; see [AGENTS.md](AGENTS.md) for the conventions those assistants follow.

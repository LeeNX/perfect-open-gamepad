# Notes for AI assistants

Conventions for AI coding assistants (Claude Code, and others that read `AGENTS.md`) working in this repository. People are welcome to read them too: they are part of being transparent about how the project is made.

## Record AI token usage in commits

Every commit made with AI help ends with an `AI-Tokens:` trailer, giving the tokens used since the previous commit. Put it directly above the co-author line, with **no blank line between them**: git only treats the lines of the last paragraph as trailers.

```
Subject line

Body.

AI-Tokens: input=36 cache-write=17988 cache-read=1722667 output=17174 model=claude-opus-5-5 tool=claude-code
Co-Authored-By: …
```

Get the line from the tool's own records rather than estimating it:

```sh
python3 scripts/ai_usage.py            # since HEAD; --verbose for a per-model breakdown
```

Run it just before committing and paste its output into the trailer block. If it finds no records (another tool, or a different computer), write `AI-Tokens: unknown tool=<name>` rather than a guess.

What the numbers mean:

- **input:** new, uncached prompt tokens.
- **cache-write:** prompt tokens written to the prompt cache (new context: files read, tool output).
- **cache-read:** prompt tokens re-read from the cache on each turn. Usually by far the largest number, and the cheapest per token.
- **output:** tokens generated, including reasoning. The most expensive per token.

The count covers everything since the previous commit, including exploration and attempts that didn't make it into the commit, and work on things other than code (such as answering questions). Prices per token vary by model and change over time, so the trailer records tokens, not money. To total them over the project:

```sh
git log --format=%B | grep '^AI-Tokens:'
```

(This reads message bodies rather than `%(trailers)`, because the first commit to carry the line, `00f974a`, has a blank line before `Co-Authored-By`, so git doesn't count it as a trailer.)

This supports the project's aim of understanding what things cost, the AI help included.

## Working conventions

- **Names:** the project is the **Perfect Open Gamepad**, "POG" for short (spell it out once at the top of a document, then "POG"). The browser tool in `workbench/` is the **POG Workbench**, "WB" for short. The board's names ("POG PoC" over Bluetooth and USB) and technical identifiers (firmware profile `pog/poc`, marker `POGFW1:`, the `pog` settings store, `pog-*` file names) follow the project name, but changing one breaks existing boards or files, so only change them deliberately.
- **Changelog:** add a line under `## [Unreleased]` in `CHANGELOG.md` for each user-facing change, in the same commit. Releases follow [RELEASE.md](RELEASE.md); don't tag or publish one without the maintainer's go-ahead.
- **WB version:** bump `WB_VERSION` in `workbench/version.js` in the same commit as any WB change (minor for features, patch for fixes). It's shown on the page and in downloaded logs and settings files.
- **Checks:** run `scripts/check.sh` (or `scripts/check.sh fix` to format) before committing. CI runs the same checks.
- **Console commands** follow the [ESP32 BLE Gamepad HIL](https://github.com/LeeNX/ESP32-BLE-Gamepad-HIL) serial protocol. Keep [docs/command-set.md](docs/command-set.md) up to date; new commands are listed there as candidates for the HIL. Don't change the meaning of a command the HIL already defines.
- **Commits and pushes** go straight to `main` once the maintainer has agreed to them. Ask before committing, pushing, or anything else that changes shared state.
- **Firmware builds in CI** only run on `firmware-build/*` and `release/*` branches, `v*` tags, pull requests labelled `firmware-build`, and manual runs. Use one of those when a built image is needed.
- **Hardware facts:** record only what was verified, and how, in [docs/hardware-inventory.md](docs/hardware-inventory.md). Don't present an unverified pinout as fact.
- **TMR stick work** (parked, on the `tmr-stick` branch) is written up in [docs/tmr-stick-bench.md](docs/tmr-stick-bench.md): the bench method and log, the 1.8 V divider from the ESP32-C3's 3V3 (with values buildable from common resistors), and the first rig, one stick with X/Y and a ratiometric rail check. Read it before changing the stick's wiring, pins or supply, and log changes there rather than starting a separate doc.
- **Privacy:** don't put personal details (names, email addresses, device names that identify someone) into the code, docs, test data or commit messages beyond the normal git author fields.

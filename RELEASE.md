# Release process

A release is a `vX.Y.Z` git tag and a release on the project's host (GitLab, GitHub or Gitea) with these files, built by CI from the tag:

| File | What it is |
|---|---|
| `pog-poc-vX.Y.Z-esp32s3.bin` | Firmware for updates (WB Firmware card or `tools/fw_update.py`); keeps settings |
| `pog-poc-vX.Y.Z-esp32s3-factory.bin` | Whole flash image for a new or broken board; erases settings |
| `pog-workbench-vX.Y.Z.zip` | The POG Workbench, to serve locally |
| `pog-tools-vX.Y.Z.zip` | `fw_update.py` and `poc_check.py` |
| `SHA256SUMS` | SHA-256 of each file |

The release text is the version's section of [CHANGELOG.md](CHANGELOG.md), plus a table of the files. The firmware built for a release reports the tag as its version (`FW?`, `ID?`, the WB), and the packaging step checks that before anything is published. The project version is in [VERSION](VERSION); the WB keeps its own as well (`workbench/version.js`), listed in the release text.

## Before a release

- **Licences.** Releases distribute firmware binaries, which contain third-party libraries with their own terms. If a library was added or changed, update the table in [LICENSING.md](LICENSING.md). The zips carry `LICENSE`, `LICENSING.md` and `LICENSES/`. (`scripts/release.sh` refuses to release without a `LICENSE` file.)
- **The changelog.** Each change that matters to users has a line under `## [Unreleased]` in [CHANGELOG.md](CHANGELOG.md). Tidy them; they become the release text.
- **Hardware check.** Flash the build on a board and run the [manual and end-to-end checks](firmware/poc-gamepad/README.md#testing), including a firmware update over "COM" and Bluetooth. CI can't test hardware.

## Cutting a release

From a clean, up-to-date `main`:

```sh
scripts/release.sh 0.0.1 --dry-run     # what it would do
scripts/release.sh 0.0.1               # checks, bump VERSION, move the changelog, commit "Release v0.0.1", tag v0.0.1
git push origin main && git push origin v0.0.1
# or in one go, to one or more hosts:
scripts/release.sh 0.0.1 --push --remote origin --remote gitlab --remote github
```

`scripts/release.sh` runs `scripts/check.sh` first (skip with `--no-checks`), and refuses: a dirty tree, an existing tag, an empty `[Unreleased]`, a branch other than `main` (`--allow-branch` to override), a `main` behind the remote's, and no `LICENSE` file. A version with a suffix (`0.1.0-rc1`) is a prerelease: it bumps `VERSION` only, and its release notes come from `[Unreleased]`, which keeps its entries for the release itself.

**AI help.** Under the version's heading in the changelog, and so in the release notes, `scripts/release.sh` adds the AI tokens recorded in the `AI-Tokens:` lines of the commits since the last release (prereleases don't count as one), from [`scripts/ai_tokens_total.py`](scripts/ai_tokens_total.py); the dry run shows it. The release commit's own line goes in `RELEASE_TRAILERS` (see [AGENTS.md](AGENTS.md)), for example:

```sh
RELEASE_TRAILERS="$(python3 scripts/ai_usage.py)
Co-Authored-By: …" scripts/release.sh 0.1.0
```

**The WB website** isn't part of a release: GitHub Pages and GitLab Pages publish the WB from `main` whenever it changes (`.github/workflows/pages.yml`, GitLab's `pages` job, both using [`scripts/build-pages.sh`](scripts/build-pages.sh)). On GitHub, Pages has to be turned on once, with "GitHub Actions" as the source (Settings > Pages).

## What CI does with the tag

Pushing the tag starts the release job on whichever host has it:

| Host | Where | Publishes with |
|---|---|---|
| GitLab | [`.gitlab-ci.yml`](.gitlab-ci.yml), job `release` | The job token: files to the project's generic package registry, and a release linking to them |
| GitHub | [`.github/workflows/release.yml`](.github/workflows/release.yml) | `gh release`, with the workflow's token |
| Gitea | the same workflow, under Gitea Actions | The Gitea API, with the workflow's token; files attached to the release |

Each runs [`scripts/make-release-artifacts.sh`](scripts/make-release-artifacts.sh) (build the firmware with the tag as its version, check its identity marker, package, release notes, SHA-256 sums) and then [`scripts/publish-release.sh`](scripts/publish-release.sh). Running a release job again for the same tag replaces the files. The files are also kept as the job's artifact (`dist/`).

To rebuild a release on GitHub or Gitea, run the "Release" workflow by hand with the tag; on GitLab, retry the tag pipeline's `release` job.

## Trying it without a release

```sh
scripts/make-release-artifacts.sh v0.0.1-test   # builds and packages into dist/ (ignored by git); "-test" skips the VERSION check
```

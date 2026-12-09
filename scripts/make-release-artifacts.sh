#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later

# Build and package a release into dist/:
#
#   pog-poc-<tag>-esp32s3.bin           app image: updates (WB or tools/fw_update.py), or write at 0x10000
#   pog-poc-<tag>-esp32s3-factory.bin   whole flash (bootloader, partitions, app): write at 0x0 (erases settings)
#   pog-workbench-<tag>.zip             the WB, to serve locally (see its README)
#   pog-tools-<tag>.zip                 tools/fw_update.py and tools/poc_check.py
#   RELEASE-NOTES.md                             this version's CHANGELOG section, plus how to install
#   SHA256SUMS
#
# Used by every CI host's release job; runs the same locally for a dry run:
#   scripts/make-release-artifacts.sh v0.0.1-test
# Needs uv (for the pinned PlatformIO) and python3. The firmware is stamped with
# the tag as its version.
set -euo pipefail
cd "$(dirname "$0")/.."

TAG=${1:?usage: make-release-artifacts.sh <tag>}
VERSION=${TAG#v}
FW=firmware/poc-gamepad
PLATFORMIO=platformio==6.2.0 # same pin as scripts/check.sh

# A real release must match VERSION; "-test" style tags for dry runs needn't.
if [[ "$VERSION" != "$(cat VERSION)" && "$VERSION" != *-test* ]]; then
  echo "error: VERSION ($(cat VERSION)) doesn't match $TAG. Make releases with scripts/release.sh." >&2
  exit 1
fi

echo "== Building firmware $TAG"
(cd "$FW" && POG_FW_VERSION="$TAG" uvx -q --from "$PLATFORMIO" pio run -e esp32s3)

rm -rf dist
mkdir -p dist
base="pog-poc-$TAG-esp32s3"
cp "$FW/.pio/build/esp32s3/firmware.bin" "dist/$base.bin"
cp "$FW/.pio/build/esp32s3/firmware.factory.bin" "dist/$base-factory.bin"

# Check the image says what it is before shipping it.
marker="$(LC_ALL=C grep -ao "POGFW1:[!-~]*" "dist/$base.bin" | grep -v '^POGFW1:$' | head -1)"
echo "Image marker: $marker"
[[ "$marker" == "POGFW1:pog/poc:esp32s3:$TAG" ]] || {
  echo "error: unexpected firmware marker '$marker' (wanted version $TAG)" >&2
  exit 1
}

wb_version="$(sed -n "s/^export const WB_VERSION = '\(.*\)';/\1/p" workbench/version.js)"

python3 - "$TAG" <<'PY'
import sys, zipfile, pathlib
tag = sys.argv[1]
# Every zip carries the licence files (GPL: the licence text goes with the program).
legal = [pathlib.Path("LICENSE"), pathlib.Path("LICENSING.md"), *sorted(pathlib.Path("LICENSES").glob("*.txt"))]
def pack(name, files):
    top = name.removesuffix(".zip")
    with zipfile.ZipFile(f"dist/{name}", "w", zipfile.ZIP_DEFLATED) as z:
        for src, arc in files:
            z.write(src, arc)
        for p in legal:
            z.write(p, f"{top}/{p}")
wb = [(p, f"pog-workbench-{tag}/{p.relative_to('workbench')}")
      for p in sorted(pathlib.Path("workbench").rglob("*")) if p.is_file()]
pack(f"pog-workbench-{tag}.zip", wb)
tools = [(p, f"pog-tools-{tag}/{p.name}")
         for p in sorted(pathlib.Path("firmware/poc-gamepad/tools").glob("*.py"))]
pack(f"pog-tools-{tag}.zip", tools)
PY

# Release notes: the CHANGELOG section for this version (or [Unreleased] on a dry run).
python3 - "$VERSION" "$TAG" "$wb_version" > dist/RELEASE-NOTES.md <<'PY'
import re, sys
version, tag, wb = sys.argv[1:4]
text = open("CHANGELOG.md").read()
m = re.search(rf"^## \[{re.escape(version)}\][^\n]*\n(.*?)(?=^## \[|\Z)", text, re.S | re.M) or \
    re.search(r"^## \[Unreleased\][^\n]*\n(.*?)(?=^## \[|\Z)", text, re.S | re.M)
body = m.group(1).strip() if m else "(no changelog entry)"
print(f"""{body}

## Files

| File | What it is |
|---|---|
| `pog-poc-{tag}-esp32s3.bin` | Firmware for updates: install from the WB's Firmware card, or `tools/fw_update.py`. Keeps settings |
| `pog-poc-{tag}-esp32s3-factory.bin` | Whole flash image for a new or broken board: `esptool --chip esp32s3 write-flash 0x0 <file>`. **Erases settings and pairings** |
| `pog-workbench-{tag}.zip` | POG Workbench {wb}: unzip, run `python3 -m http.server 8000` in the folder, open http://localhost:8000 in Chrome or Edge |
| `pog-tools-{tag}.zip` | `fw_update.py` (updates from the command line) and `poc_check.py` (end-to-end check) |
| `SHA256SUMS` | SHA-256 of each file |

This is a proof of concept for one board (ESP32-S3 N16R8, dual USB-C); see the project README and docs.

Licences: GPL-3.0-or-later for the firmware, WB and tools; the firmware also contains third-party libraries under their own terms. See `LICENSING.md` (in each zip, and in the repository).""")
PY

if command -v sha256sum >/dev/null; then sum=(sha256sum); else sum=(shasum -a 256); fi # Linux / macOS
(cd dist && "${sum[@]}" -- *.bin *.zip > SHA256SUMS)
echo "== dist/"
ls -l dist
cat dist/SHA256SUMS

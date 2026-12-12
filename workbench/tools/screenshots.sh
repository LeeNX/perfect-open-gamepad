#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later

# Screenshots of the POG Workbench (WB) for the docs, taken on the simulated
# board (demo mode), so they can be redone whenever the WB changes:
#
#   workbench/tools/screenshots.sh            # all, into docs/images/wb/
#   workbench/tools/screenshots.sh card-ring  # just one
#
# Needs Google Chrome (or set CHROME) and ImageMagick (magick), and python3
# to serve the page. Each shot loads the WB with ?shot=<card id>, which shows
# only that card, connects to the simulated board and sets the card up
# (app.js, SHOT_SETUP). Chrome's virtual time runs the page for a while
# first, so the live cards have data.
set -euo pipefail
cd "$(dirname "$0")/../.."

CHROME=${CHROME:-"/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"}
[ -x "$CHROME" ] || CHROME=$(command -v google-chrome || command -v chromium || true)
[ -n "$CHROME" ] || { echo "Chrome not found; set CHROME" >&2; exit 1; }
command -v magick >/dev/null || { echo "ImageMagick (magick) not found" >&2; exit 1; }

OUT=docs/images/wb
mkdir -p "$OUT"
PORT=${PORT:-8765}

python3 -m http.server "$PORT" --bind 127.0.0.1 --directory workbench >/dev/null 2>&1 &
SERVER=$!
trap 'kill $SERVER 2>/dev/null' EXIT
for _ in $(seq 50); do curl -fs "http://127.0.0.1:$PORT/" >/dev/null && break; sleep 0.1; done

# name | width | virtual ms to run first | what it shows
SHOTS=(
  "page|1100|8000"
  "card-device|560|4000"
  "card-fw|560|4000"
  "card-live|560|6000"
  "card-cal|1100|8000"
  "card-control|560|4000"
  "card-ring|560|4000"
  "card-signal|1100|300000"
  "card-hosts|1100|8000"
  "card-settings|560|4000"
  "card-sim|1100|9000"
  "card-console|1100|6000"
)

shoot() {
  local name=$1 width=$2 budget=$3
  local raw
  raw=$(mktemp -t pog-shot).png
  "$CHROME" --headless=new --disable-gpu --hide-scrollbars --no-first-run --no-default-browser-check \
    --user-data-dir="$(mktemp -d -t pog-chrome)" --force-device-scale-factor=1 \
    --window-size="$width,$([ "$name" = page ] && echo 8000 || echo 4000)" --virtual-time-budget="$budget" \
    --screenshot="$raw" "http://127.0.0.1:$PORT/?shot=$name" >/dev/null 2>&1
  # Cut away the empty page below (and around) the content, keep a margin.
  # The whole page is long: scale it down to an overview.
  local resize=()
  [ "$name" = page ] && resize=(-resize 50%)
  magick "$raw" -trim +repage "${resize[@]}" -bordercolor '#f6f7f9' -border 12 -strip "$OUT/wb-$name.png"
  rm -f "$raw"
  echo "$OUT/wb-$name.png"
}

for shot in "${SHOTS[@]}"; do
  IFS='|' read -r name width budget <<<"$shot"
  if [ $# -eq 0 ] || [[ " $* " == *" $name "* ]]; then shoot "$name" "$width" "$budget"; fi
done

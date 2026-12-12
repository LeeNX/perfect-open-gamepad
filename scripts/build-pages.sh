#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later

# The POG Workbench as a static site, for GitHub Pages and GitLab Pages:
# copies workbench/ (the page has no build step) without its tools, into the
# directory given (default: public/, which GitLab Pages serves).
#
#   scripts/build-pages.sh            # into public/
#   scripts/build-pages.sh _site      # into _site/ (GitHub Pages)
set -euo pipefail
cd "$(dirname "$0")/.."

out=${1:-public}
rm -rf "$out"
mkdir -p "$out"
# Everything the page loads, plus its README and licence for anyone browsing.
cp workbench/*.html workbench/*.js workbench/*.css workbench/*.svg workbench/README.md "$out/"
cp LICENSE "$out/LICENSE.txt"
echo "Workbench site in $out/ ($(find "$out" -type f | wc -l | tr -d ' ') files)"

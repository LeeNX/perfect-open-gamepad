#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later

# Formatting, lint and unit-test checks, run locally and in CI.
#
#   scripts/check.sh            # everything
#   scripts/check.sh format     # formatting only
#   scripts/check.sh lint       # linters (and SPDX licence headers) only
#   scripts/check.sh test       # firmware unit tests (native)
#   scripts/check.sh fix        # apply the formatters
#
# Needs uv (for the pinned Python-packaged tools) and npm (run `npm ci` once).
# Tool versions are pinned here and in package.json, so results match CI.
set -euo pipefail
cd "$(dirname "$0")/.."

CLANG_FORMAT=clang-format@23.1.5
CPPCHECK=cppcheck==1.5.3 # cppcheck-wheel 1.5.3 = Cppcheck 2.22.0
RUFF=ruff@0.17.6
PLATFORMIO=platformio==6.2.0

FW=firmware/poc-gamepad
# Tracked files plus new ones not yet added (but not ignored ones), so a
# local run checks the same files CI will see after the next commit.
cpp_files() { git ls-files --cached --others --exclude-standard -- "$FW/*.cpp" "$FW/*.h"; }

step() { printf '\n== %s\n' "$*"; }

format() {
  step "clang-format (firmware)"
  cpp_files | xargs uvx -q "$CLANG_FORMAT" --dry-run --Werror
  step "prettier (workbench, workflows)"
  npx prettier --check workbench .github .gitlab-ci.yml
  step "ruff format (Python tools)"
  uvx -q "$RUFF" format --check .
}

# Source files without an SPDX licence header (LICENSING.md), in the first lines.
spdx() {
  step "SPDX licence headers"
  local missing=0 f
  while IFS= read -r f; do
    if ! head -n 6 "$f" | grep -q 'SPDX-License-Identifier:'; then
      echo "missing SPDX header: $f"
      missing=1
    fi
  done < <(git ls-files --cached --others --exclude-standard -- \
    '*.js' '*.cpp' '*.h' '*.py' '*.sh' '*.html' '*.css' '*.ini' '*.yml' '*.yaml' '*.toml' ':!LICENSES/')
  return "$missing"
}

lint() {
  spdx
  step "cppcheck (firmware)"
  uvx -q --from "$CPPCHECK" cppcheck --enable=warning,style,performance,portability \
    --std=c++17 --language=c++ --inline-suppr --error-exitcode=1 -q \
    --suppress=missingInclude --suppress=missingIncludeSystem \
    --suppress=unusedFunction --suppress=useStlAlgorithm \
    -I"$FW/src" -I"$FW/lib/stick_cal" "$FW/src" "$FW/lib" "$FW/test"
  step "eslint (workbench)"
  npx eslint workbench
  step "ruff check (Python tools)"
  uvx -q "$RUFF" check .
}

unit_tests() {
  step "firmware unit tests (pio test -e native)"
  (cd "$FW" && uvx -q --from "$PLATFORMIO" pio test -e native)
}

fix() {
  cpp_files | xargs uvx -q "$CLANG_FORMAT" -i
  npx prettier --write workbench .github .gitlab-ci.yml
  uvx -q "$RUFF" check --fix .
  uvx -q "$RUFF" format .
}

case "${1:-all}" in
  format) format ;;
  lint) lint ;;
  test) unit_tests ;;
  fix) fix ;;
  all) format; lint; unit_tests ;;
  *) echo "usage: $0 [all|format|lint|test|fix]" >&2; exit 2 ;;
esac

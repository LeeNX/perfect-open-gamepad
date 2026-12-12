#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later

# Cut a release: run the checks, bump VERSION, move the CHANGELOG [Unreleased]
# entries into a dated version section, commit "Release vX.Y.Z", and create the
# annotated tag. Pushing the tag starts the release pipeline on GitHub, Gitea or
# GitLab (build the firmware, package it with the WB and tools, publish the
# release). See RELEASE.md. Adapted from the ESP32 BLE Gamepad HIL's release.sh.
#
#   scripts/release.sh 0.0.1                 # check + bump + commit + tag, print push commands
#   scripts/release.sh 0.0.1 --push          # ... and push the branch and tag
#   scripts/release.sh 0.0.1 --dry-run       # show what it would do, change nothing
#   scripts/release.sh 0.0.1 --allow-branch  # not on main: release this branch anyway
#   scripts/release.sh 0.0.1 --no-checks     # skip scripts/check.sh (it has passed already)
#   RELEASE_VERSION=0.0.1 scripts/release.sh # version via the environment
#
# --remote may be repeated (or RELEASE_REMOTE set to a space- or comma-separated
# list) to push to more than one host:  --push --remote gitlab --remote origin
# RELEASE_TRAILERS, if set, ends the release commit's message (for example the
# AI-Tokens and Co-Authored-By lines that AGENTS.md asks for).
#
# Refuses: a dirty working tree, an existing tag, an empty [Unreleased], a branch
# other than main (or $RELEASE_BRANCH) unless --allow-branch, a main that's behind
# the remote's, and no LICENSE file (releases distribute binaries; see
# LICENSING.md) unless --allow-unlicensed, for private test releases only.
set -euo pipefail

usage() { sed -n '5,26p' "$0" | sed 's/^# \{0,1\}//'; }

push=false
dry_run=false
checks=true
allow_branch="${RELEASE_ALLOW_BRANCH:-}"
allow_unlicensed="${RELEASE_ALLOW_UNLICENSED:-}"
release_branch="${RELEASE_BRANCH:-main}"
version="${RELEASE_VERSION:-}"
remotes=()
[[ -n "${RELEASE_REMOTE:-}" ]] && read -r -a remotes <<< "${RELEASE_REMOTE//,/ }"

while [[ $# -gt 0 ]]; do
  case "$1" in
    --push) push=true; shift ;;
    --dry-run) dry_run=true; shift ;;
    --no-checks) checks=false; shift ;;
    --allow-branch) allow_branch=1; shift ;;
    --allow-unlicensed) allow_unlicensed=1; shift ;;
    --remote) remotes+=("${2:?--remote needs a value}"); shift 2 ;;
    --remote=*) remotes+=("${1#*=}"); shift ;;
    -h|--help) usage; exit 0 ;;
    -*) echo "unknown option: $1" >&2; usage >&2; exit 1 ;;
    *) version="$1"; shift ;;
  esac
done

[[ -n "$version" ]] || { echo "error: no version (argument or RELEASE_VERSION)" >&2; usage >&2; exit 1; }
if ! [[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z.-]+)?$ ]]; then
  echo "error: '$version' is not MAJOR.MINOR.PATCH[-prerelease]" >&2; exit 1
fi

cd "$(git rev-parse --show-toplevel)"
tag="v$version"
git rev-parse -q --verify "refs/tags/$tag" >/dev/null && { echo "error: tag $tag already exists" >&2; exit 1; }

if [[ ${#remotes[@]} -eq 0 ]]; then
  remote="$(git rev-parse --abbrev-ref --symbolic-full-name '@{u}' 2>/dev/null | cut -d/ -f1 || true)"
  [[ -n "$remote" ]] || { git remote | grep -qx origin && remote=origin; }
  [[ -n "$remote" ]] || { [[ "$(git remote | wc -l | tr -d ' ')" == 1 ]] && remote="$(git remote)"; }
  [[ -n "$remote" ]] && remotes=("$remote")
fi
if [[ ${#remotes[@]} -eq 0 ]]; then
  echo "error: no usable remote; pass --remote NAME. Have:" >&2; git remote -v >&2; exit 1
fi
for remote in "${remotes[@]}"; do
  git remote | grep -qx "$remote" || { echo "error: unknown remote '$remote'. Have:" >&2; git remote -v >&2; exit 1; }
done

if [[ -n "$(git status --porcelain)" ]]; then
  echo "error: working tree not clean:" >&2; git status --short >&2; exit 1
fi

if ! compgen -G 'LICENSE*' >/dev/null; then
  if [[ -z "$allow_unlicensed" ]]; then
    {
      echo "error: no LICENSE file. A release publishes firmware binaries, which include third-party libraries"
      echo "       with their own terms (see LICENSING.md). Choose a licence first, or pass --allow-unlicensed"
      echo "       for a private test release."
    } >&2
    exit 1
  fi
  echo "warning: releasing without a LICENSE file (--allow-unlicensed); keep this release private." >&2
fi

branch="$(git rev-parse --abbrev-ref HEAD)"
if [[ "$branch" != "$release_branch" ]]; then
  if [[ -z "$allow_branch" ]]; then
    {
      echo "error: on '$branch', not '$release_branch'. A release cut here tags a commit $release_branch doesn't have,"
      echo "       and $release_branch keeps the old VERSION and an [Unreleased] listing what already shipped."
      echo "       Merge to $release_branch and release from there, or pass --allow-branch to release from '$branch'."
    } >&2
    exit 1
  fi
  echo "warning: releasing from '$branch', not '$release_branch' (--allow-branch): merge the release commit back" \
    "to $release_branch afterwards, keeping the tagged commit (a merge commit, not a squash)." >&2
else
  # Not behind the remote's release branch: a stale checkout would tag without what's been merged since.
  remote="${remotes[0]}"
  if git fetch -q "$remote" "$release_branch" 2>/dev/null; then
    behind="$(git rev-list --count "HEAD..FETCH_HEAD")"
    ahead="$(git rev-list --count "FETCH_HEAD..HEAD")"
    if [[ "$behind" -gt 0 && -z "$allow_branch" ]]; then
      echo "error: $release_branch is $behind commit(s) behind $remote/$release_branch: pull first" \
        "(or --allow-branch to release this checkout as it is)" >&2
      exit 1
    fi
    if [[ "$ahead" -gt 0 ]]; then
      echo "note: $release_branch is $ahead commit(s) ahead of $remote/$release_branch; they go out with the release" >&2
    fi
  else
    echo "warning: couldn't fetch $remote/$release_branch to check this checkout is current" >&2
  fi
fi

grep -q '^## \[Unreleased\]' CHANGELOG.md || { echo "error: CHANGELOG.md has no '## [Unreleased]' section" >&2; exit 1; }
if ! awk '/^## \[Unreleased\]/{u=1;next} /^## \[/{u=0} u&&/^[-*] /{f=1} END{exit !f}' CHANGELOG.md; then
  echo "error: [Unreleased] in CHANGELOG.md is empty: nothing to release" >&2; exit 1
fi

current="$(cat VERSION)"
today="$(date -u +%Y-%m-%d)"
echo "Current: $current   New: $version   Tag: $tag   Remote(s): ${remotes[*]}"

if $dry_run; then
  if [[ "$version" == *-* ]]; then
    echo "(dry run) would: run scripts/check.sh, write VERSION (a prerelease: CHANGELOG stays in [Unreleased])," \
      "commit 'Release $tag', tag $tag"
    exit 0
  fi
  echo "(dry run) would: run scripts/check.sh, write VERSION, move CHANGELOG [Unreleased] to [$version] - $today," \
    "commit 'Release $tag', tag $tag"
  echo "(dry run) release notes would start with: $(python3 scripts/ai_tokens_total.py --markdown)"
  exit 0
fi

if $checks; then
  echo "Running scripts/check.sh (skip with --no-checks)…"
  scripts/check.sh
fi

printf '%s\n' "$version" > VERSION

# A prerelease (0.1.0-rc1) bumps VERSION only: its notes come from
# [Unreleased] (scripts/make-release-artifacts.sh), which keeps its entries
# for the release itself.
if [[ "$version" == *-* ]]; then
  git add VERSION
else
  # The AI tokens recorded since the last release (AGENTS.md), as a paragraph
  # under the version's heading, so the release notes carry it.
  ai_help="$(python3 scripts/ai_tokens_total.py --markdown)"

  python3 - "$version" "$today" "$ai_help" <<'PY'
import sys
version, today, ai_help = sys.argv[1], sys.argv[2], sys.argv[3]
t = open("CHANGELOG.md").read()
t = t.replace("## [Unreleased]\n", f"## [Unreleased]\n\n## [{version}] - {today}\n\n{ai_help}\n", 1)
open("CHANGELOG.md", "w").write(t)
PY
  git add VERSION CHANGELOG.md
fi
if [[ -n "${RELEASE_TRAILERS:-}" ]]; then
  git commit -m "Release $tag" -m "$RELEASE_TRAILERS"
else
  git commit -m "Release $tag"
fi
git tag -a "$tag" -m "$tag"
echo "Committed and tagged $tag on $branch."

if $push; then
  for remote in "${remotes[@]}"; do
    git push "$remote" "$branch" && git push "$remote" "$tag"
    echo "Pushed $branch and $tag to $remote."
  done
  echo "The release pipeline builds and publishes it (see RELEASE.md)."
else
  for remote in "${remotes[@]}"; do
    echo "Next: git push $remote $branch && git push $remote $tag"
  done
fi

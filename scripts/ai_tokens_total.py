#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later

"""Total the AI-Tokens lines (AGENTS.md) of the commits in a range.

    scripts/ai_tokens_total.py                 # since the last tag
    scripts/ai_tokens_total.py --since v0.0.1  # since a given commit or tag
    scripts/ai_tokens_total.py --markdown      # a line for the release notes

scripts/release.sh adds the --markdown line to the version's CHANGELOG
section, so each release says what AI help it took. Reads commit messages
(%B) rather than git trailers, because some commits have the line in their
body rather than as a trailer.
"""

import argparse
import re
import subprocess
import sys

FIELDS = ("input", "cache-write", "cache-read", "output")


def git(*args):
    return subprocess.run(["git", *args], check=True, capture_output=True, text=True).stdout


def last_tag():
    try:
        # Releases only: a release's total runs from the previous release, not
        # from its own release candidates (v0.1.0-rc1).
        return git("describe", "--tags", "--abbrev=0", "--exclude", "*-*", "HEAD").strip()
    except subprocess.CalledProcessError:
        return None


def total(since, until="HEAD"):
    rng = f"{since}..{until}" if since else until
    # One record per commit: the message, then a NUL.
    log = git("log", "--no-merges", "--format=%B%x00", rng)
    sums = dict.fromkeys(FIELDS, 0)
    models = set()
    counted = unknown = missing = 0
    for message in log.split("\0"):
        if not message.strip():
            continue
        lines = [ln for ln in message.splitlines() if ln.startswith("AI-Tokens:")]
        if not lines:
            missing += 1
            continue
        for line in lines:
            if "unknown" in line.split():
                unknown += 1
                continue
            counted += 1
            for key, value in re.findall(r"([a-z-]+)=(\S+)", line):
                if key in sums:
                    sums[key] += int(value)
                elif key == "model":
                    models.update(m for m in value.split(",") if m)
    return {"sums": sums, "models": sorted(models), "counted": counted, "unknown": unknown, "missing": missing}


def markdown(t, since):
    s = t["sums"]
    parts = ", ".join(f"{k} {s[k]:,}" for k in FIELDS)
    since_text = f" since {since}" if since else ""
    line = f"**AI help:** {t['counted']} commits{since_text} record AI tokens: {parts}"
    if t["models"]:
        line += f" ({', '.join(t['models'])})"
    line += "."
    notes = []
    if t["unknown"]:
        notes.append(f"{t['unknown']} recorded as unknown")
    if t["missing"]:
        notes.append(f"{t['missing']} without a record")
    if notes:
        line += " Not counted: " + ", ".join(notes) + "."
    line += " Tokens, not money: see AGENTS.md."
    return line


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--since", help="count commits after this one (default: the last tag)")
    ap.add_argument("--markdown", action="store_true", help="a paragraph for the release notes")
    args = ap.parse_args()
    since = args.since or last_tag()
    t = total(since)
    if args.markdown:
        print(markdown(t, since))
        return 0
    s = t["sums"]
    print(
        " ".join(f"{k}={s[k]}" for k in FIELDS),
        f"commits={t['counted']}",
        f"unknown={t['unknown']}",
        f"missing={t['missing']}",
        f"since={since or 'start'}",
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())

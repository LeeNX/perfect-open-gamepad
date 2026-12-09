#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 C.Lee Taylor and contributors
# SPDX-License-Identifier: GPL-3.0-or-later

"""Sum the AI tokens used since a commit, from Claude Code's session transcripts.

Prints a git trailer for the next commit message, for example:

    AI-Tokens: input=412 cache-write=210345 cache-read=9801230 output=45012 model=claude-opus-5-5 tool=claude-code

Usage:
    python3 scripts/ai_usage.py               # since the last commit (HEAD)
    python3 scripts/ai_usage.py --since REV   # since another commit
    python3 scripts/ai_usage.py --verbose     # also a per-model breakdown on stderr

Claude Code writes one usage record per model response to JSONL transcripts
under $CLAUDE_CONFIG_DIR/projects/<project path with / replaced by ->/ (by
default ~/.claude). Records written after the commit's time are counted,
across all sessions for this project, subagents included. Each response is
counted once, however many transcript lines it spans.

The count covers all AI work in the window, including exploration and
attempts that didn't end up in the commit. It is the tool's own record, not a
bill: see AGENTS.md for what the numbers mean.
"""

from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
from collections import defaultdict
from datetime import UTC, datetime
from pathlib import Path

FIELDS = ("input_tokens", "cache_creation_input_tokens", "cache_read_input_tokens", "output_tokens")
LABELS = ("input", "cache-write", "cache-read", "output")


def repo_root() -> Path:
    out = subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True, text=True, check=True)
    return Path(out.stdout.strip())


def commit_time(rev: str) -> datetime:
    out = subprocess.run(["git", "log", "-1", "--format=%cI", rev], capture_output=True, text=True, check=True)
    return datetime.fromisoformat(out.stdout.strip())


def transcript_dirs(root: Path) -> list[Path]:
    slug = str(root).replace("/", "-").replace("\\", "-").replace(":", "-").replace(".", "-")
    bases = []
    if os.environ.get("CLAUDE_CONFIG_DIR"):
        bases.append(Path(os.environ["CLAUDE_CONFIG_DIR"]))
    bases.append(Path.home() / ".claude")
    return [b / "projects" / slug for b in bases if (b / "projects" / slug).is_dir()]


def parse_time(value: str) -> datetime | None:
    try:
        return datetime.fromisoformat(value.replace("Z", "+00:00"))
    except (AttributeError, ValueError):
        return None


def collect(dirs: list[Path], since: datetime) -> dict[str, dict[str, int]]:
    # One entry per response (message id); a response split over several
    # transcript lines repeats its usage, so keep the largest output count.
    responses: dict[str, tuple[str, dict]] = {}
    for d in dirs:
        for path in d.rglob("*.jsonl"):
            with path.open(encoding="utf-8", errors="replace") as f:
                for line in f:
                    if '"usage"' not in line:
                        continue
                    try:
                        rec = json.loads(line)
                    except json.JSONDecodeError:
                        continue
                    msg = rec.get("message")
                    if rec.get("type") != "assistant" or not isinstance(msg, dict):
                        continue
                    usage = msg.get("usage")
                    when = parse_time(rec.get("timestamp", ""))
                    if not usage or not when or when <= since:
                        continue
                    key = msg.get("id") or rec.get("requestId") or rec.get("uuid")
                    prev = responses.get(key)
                    if prev is None or usage.get("output_tokens", 0) >= prev[1].get("output_tokens", 0):
                        responses[key] = (msg.get("model", "unknown"), usage)
    totals: dict[str, dict[str, int]] = defaultdict(lambda: dict.fromkeys(FIELDS, 0))
    for model, usage in responses.values():
        for field in FIELDS:
            totals[model][field] += int(usage.get(field) or 0)
        totals[model]["responses"] = totals[model].get("responses", 0) + 1
    return totals


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--since", default="HEAD", help="count usage after this commit's time (default: HEAD)")
    ap.add_argument("--verbose", action="store_true", help="per-model breakdown on stderr")
    args = ap.parse_args()

    root = repo_root()
    since = commit_time(args.since)
    dirs = transcript_dirs(root)
    if not dirs:
        print("No Claude Code transcripts found for this project.", file=sys.stderr)
        return 1
    totals = collect(dirs, since)
    if not totals:
        print(f"No AI usage recorded since {since.isoformat()}.", file=sys.stderr)
        return 1

    real_models = [m for m in totals if not m.startswith("<")]
    summed = {f: sum(t[f] for t in totals.values()) for f in FIELDS}
    parts = [f"{label}={summed[field]}" for field, label in zip(FIELDS, LABELS, strict=True)]
    print(f"AI-Tokens: {' '.join(parts)} model={','.join(sorted(real_models)) or 'unknown'} tool=claude-code")

    if args.verbose:
        now = datetime.now(UTC).isoformat(timespec="seconds")
        print(f"# window: {since.isoformat()} .. {now}", file=sys.stderr)
        for model, t in sorted(totals.items()):
            detail = " ".join(f"{label}={t[field]}" for field, label in zip(FIELDS, LABELS, strict=True))
            print(f"# {model}: responses={t.get('responses', 0)} {detail}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())

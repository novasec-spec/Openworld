#!/usr/bin/env python3
# Copyright Nova City Project. All Rights Reserved.
"""Turns a failed build/test log into GitHub Actions error annotations.

Annotations are visible on the job page and through the check-runs API, so failures can be diagnosed without
downloading log artifacts. Emits: up to 8 distinct compiler/test error lines, then the log tail.

Usage: annotate_failure.py <step-name> <log-file> [tail-lines]
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ERROR_PATTERNS = [
    re.compile(r"(?<!Log)\berror\b(?: C\d+)?:", re.IGNORECASE),
    re.compile(r"\bfatal\b", re.IGNORECASE),
    re.compile(r"Test Completed\. Result=\{Fail"),
    re.compile(r"denied|unauthorized|manifest unknown", re.IGNORECASE),
    re.compile(r"Critical error|Assertion failed|Unhandled Exception"),
    re.compile(r"No space left on device", re.IGNORECASE),
]
MAX_ERRORS = 8
MAX_MESSAGE = 3500


def escape(text: str) -> str:
    return text.replace("%", "%25").replace("\r", "%0D").replace("\n", "%0A")


def main(argv: list[str]) -> int:
    if len(argv) < 3:
        print(__doc__)
        return 2
    step, log_path = argv[1], Path(argv[2])
    tail_lines = int(argv[3]) if len(argv) > 3 else 40
    if not log_path.is_file():
        print(f"::error title={escape(step)}::log file {log_path} was not produced")
        return 0

    lines = log_path.read_text(encoding="utf-8", errors="replace").splitlines()
    seen: set[str] = set()
    errors: list[str] = []
    for line in lines:
        stripped = line.strip()
        if stripped and stripped not in seen and any(p.search(stripped) for p in ERROR_PATTERNS):
            seen.add(stripped)
            errors.append(stripped[:600])
            if len(errors) >= MAX_ERRORS:
                break

    for error in errors:
        print(f"::error title={escape(step)} error::{escape(error)}")

    tail = "\n".join(lines[-tail_lines:])[-MAX_MESSAGE:]
    print(f"::error title={escape(step)} log tail::{escape(tail)}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

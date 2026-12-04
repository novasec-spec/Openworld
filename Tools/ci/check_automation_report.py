#!/usr/bin/env python3
# Copyright Nova City Project. All Rights Reserved.
"""Reads an Unreal automation report (index.json) and fails if any test failed or none ran.

Usage: check_automation_report.py path/to/index.json
Also writes a Markdown summary to $GITHUB_STEP_SUMMARY when running in GitHub Actions.
"""
from __future__ import annotations

import json
import os
import sys
from pathlib import Path


def main(argv: list[str]) -> int:
    if len(argv) != 2:
        print(__doc__)
        return 2
    path = Path(argv[1])
    if not path.is_file():
        print(f"error: report not found: {path}")
        return 3

    report = json.loads(path.read_text(encoding="utf-8-sig"))
    passed = int(report.get("succeeded", 0)) + int(report.get("succeededWithWarnings", 0))
    failed = int(report.get("failed", 0))
    not_run = int(report.get("notRun", 0))

    lines = [f"Automation results: {passed} passed, {failed} failed, {not_run} not run."]
    for test in report.get("tests", []):
        if test.get("state") == "Fail":
            lines.append(f"FAILED: {test.get('fullTestPath', '?')}")
            for entry in test.get("entries", []):
                event = entry.get("event", {})
                if event.get("type") == "Error":
                    lines.append(f"    {event.get('message', '')}")
    print("\n".join(lines))

    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        with open(summary, "a", encoding="utf-8") as handle:
            handle.write("### Unreal automation tests\n\n```\n" + "\n".join(lines) + "\n```\n")

    if failed > 0:
        return 1
    if passed == 0:
        print("error: no tests ran")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

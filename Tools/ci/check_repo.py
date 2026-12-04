#!/usr/bin/env python3
# Copyright Nova City Project. All Rights Reserved.
"""Repository hygiene checks that need no Unreal Engine install. Run by the Lint workflow and locally.

Checks:
  1. .uproject / .uplugin files are valid JSON with the required fields, and every module listed has a
     matching Build.cs file.
  2. No generated or per-machine folders (Binaries, Intermediate, Saved, DerivedDataCache) are tracked.
  3. Binary asset types are stored as Git LFS pointers, and no non-LFS file exceeds the size limit.
  4. No obvious secrets (private keys, GitHub / AWS tokens) are committed.
  5. Every C++ source file starts with the copyright header.

Exit code 0 = clean, 1 = problems found (all listed).
"""
from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MAX_NON_LFS_BYTES = 5 * 1024 * 1024
FORBIDDEN_DIRS = {"Binaries", "Intermediate", "Saved", "DerivedDataCache", ".vs"}
LFS_EXTENSIONS = {
    ".uasset", ".umap", ".ubulk", ".uexp", ".fbx", ".obj", ".abc", ".usd", ".usdz", ".blend", ".png", ".jpg",
    ".jpeg", ".tga", ".exr", ".hdr", ".psd", ".tif", ".tiff", ".wav", ".ogg", ".mp3", ".flac", ".mp4", ".mov",
    ".ttf", ".otf", ".zip",
}
LFS_POINTER_PREFIX = b"version https://git-lfs.github.com/spec/v1"
SECRET_PATTERNS = {
    "private key": re.compile(rb"-----BEGIN (?:RSA |EC |OPENSSH |DSA )?PRIVATE KEY-----"),
    "GitHub token": re.compile(rb"\b(?:ghp|gho|ghu|ghs|ghr)_[A-Za-z0-9]{36}\b|\bgithub_pat_[A-Za-z0-9_]{60,}\b"),
    "AWS access key": re.compile(rb"\bAKIA[0-9A-Z]{16}\b"),
}
COPYRIGHT = "// Copyright Nova City Project. All Rights Reserved."


def tracked_files() -> list[Path]:
    out = subprocess.run(["git", "ls-files", "-z"], cwd=ROOT, check=True, capture_output=True).stdout
    return [Path(p) for p in out.decode("utf-8").split("\0") if p]


def check_descriptors(files: list[Path], errors: list[str]) -> None:
    build_files = {f.name for f in files if f.name.endswith(".Build.cs")}
    for rel in files:
        if rel.suffix not in {".uproject", ".uplugin"}:
            continue
        try:
            data = json.loads((ROOT / rel).read_text(encoding="utf-8"))
        except (json.JSONDecodeError, UnicodeDecodeError) as exc:
            errors.append(f"{rel}: invalid JSON ({exc})")
            continue
        if data.get("FileVersion") != 3:
            errors.append(f"{rel}: FileVersion must be 3")
        if rel.suffix == ".uproject" and not data.get("EngineAssociation"):
            errors.append(f"{rel}: EngineAssociation is empty; pin the engine version")
        for module in data.get("Modules", []):
            name = module.get("Name")
            if not name or not module.get("Type"):
                errors.append(f"{rel}: module entry needs Name and Type ({module})")
            elif f"{name}.Build.cs" not in build_files:
                errors.append(f"{rel}: module '{name}' has no {name}.Build.cs")


def check_paths_and_sizes(files: list[Path], errors: list[str]) -> None:
    for rel in files:
        parts = set(rel.parts)
        bad = parts & FORBIDDEN_DIRS
        if bad:
            errors.append(f"{rel}: generated folder '{sorted(bad)[0]}' must not be committed")
            continue
        path = ROOT / rel
        if not path.is_file():
            continue
        with path.open("rb") as handle:
            head = handle.read(len(LFS_POINTER_PREFIX))
        is_pointer = head == LFS_POINTER_PREFIX
        if rel.suffix.lower() in LFS_EXTENSIONS and not is_pointer and not lfs_tracked_in_index(rel):
            errors.append(f"{rel}: binary asset is not stored in Git LFS (check .gitattributes)")
        if not is_pointer and path.stat().st_size > MAX_NON_LFS_BYTES:
            errors.append(f"{rel}: {path.stat().st_size // 1024} KiB exceeds the non-LFS limit; add it to LFS")


def lfs_tracked_in_index(rel: Path) -> bool:
    """When LFS objects are checked out (smudged), ask git whether the file is LFS-filtered."""
    out = subprocess.run(["git", "check-attr", "filter", "--", str(rel)], cwd=ROOT, capture_output=True, text=True)
    return out.stdout.strip().endswith(": lfs")


def check_secrets(files: list[Path], errors: list[str]) -> None:
    for rel in files:
        path = ROOT / rel
        if not path.is_file() or path.stat().st_size > MAX_NON_LFS_BYTES:
            continue
        content = path.read_bytes()
        if content.startswith(LFS_POINTER_PREFIX):
            continue
        for label, pattern in SECRET_PATTERNS.items():
            if pattern.search(content):
                errors.append(f"{rel}: looks like it contains a {label}")


def check_headers(files: list[Path], errors: list[str]) -> None:
    for rel in files:
        if rel.suffix not in {".h", ".cpp", ".cs"}:
            continue
        first_line = (ROOT / rel).read_text(encoding="utf-8-sig").splitlines()[:1]
        if first_line != [COPYRIGHT]:
            errors.append(f"{rel}: first line must be '{COPYRIGHT}'")


def main() -> int:
    files = tracked_files()
    errors: list[str] = []
    check_descriptors(files, errors)
    check_paths_and_sizes(files, errors)
    check_secrets(files, errors)
    check_headers(files, errors)

    if errors:
        print(f"Repository checks failed ({len(errors)} problem(s)):")
        for error in errors:
            print(f"  - {error}")
        return 1
    print(f"Repository checks passed ({len(files)} tracked files).")
    return 0


if __name__ == "__main__":
    sys.exit(main())

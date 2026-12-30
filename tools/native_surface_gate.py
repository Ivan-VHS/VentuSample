#!/usr/bin/env python3
"""Fail when browser presentation/runtime files are tracked in the native app repository.

JavaScript modules used only by CI, tests or build tooling are not application
runtime files and remain outside this gate.
"""
from __future__ import annotations

import subprocess
import sys
from pathlib import PurePosixPath

FORBIDDEN_SUFFIXES = {".html", ".htm", ".xhtml", ".css", ".js", ".jsx", ".tsx"}
FORBIDDEN_PACKAGE_FILES = {"package.json", "package-lock.json"}


def main() -> int:
    try:
        result = subprocess.run(
            ["git", "ls-files", "-z"], check=True, capture_output=True
        )
    except (OSError, subprocess.CalledProcessError) as exc:
        print(f"Native surface gate cannot list tracked files: {exc}", file=sys.stderr)
        return 2

    paths = [
        item.decode("utf-8", errors="surrogateescape")
        for item in result.stdout.split(b"\0")
        if item
    ]
    violations = []
    for raw_path in paths:
        path = PurePosixPath(raw_path)
        if path.suffix.lower() in FORBIDDEN_SUFFIXES:
            violations.append(f"browser presentation file: {raw_path}")
        if path.name.lower() in FORBIDDEN_PACKAGE_FILES:
            violations.append(f"browser runtime package manifest: {raw_path}")

    if violations:
        print("Native-only surface gate failed:")
        for item in violations:
            print(f"- {item}")
        return 1

    print(
        f"Native-only surface gate passed: {len(paths)} tracked files; "
        "no HTML/CSS/JavaScript application files or Node package manifests."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

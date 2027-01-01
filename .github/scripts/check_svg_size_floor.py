#!/usr/bin/env python3
"""Read-only SVG size and XML integrity gate. Never rewrites or pads assets."""
from __future__ import annotations

import argparse
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

MIN_BYTES = 205 * 1024
ROOT = Path(__file__).resolve().parents[2]


def tracked_svg_paths() -> list[Path]:
    result = subprocess.run(
        ["git", "-C", str(ROOT), "ls-files", "-z", "--", "*.svg", "*.SVG"],
        check=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    raw = [item for item in result.stdout.split(b"\0") if item]
    return [ROOT / item.decode("utf-8", errors="strict") for item in raw]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="validate without modifying files")
    parser.add_argument(
        "--fix",
        action="store_true",
        help="deprecated and deliberately disabled; SVGs require meaningful manual design work",
    )
    args = parser.parse_args()

    if args.fix:
        print(
            "ERROR: automatic SVG padding is disabled. Add meaningful vector content, "
            "metadata or documented variants, then run --check.",
            file=sys.stderr,
        )
        return 2

    try:
        files = tracked_svg_paths()
    except (OSError, subprocess.CalledProcessError) as exc:
        print(f"ERROR: unable to enumerate tracked SVG files: {exc}", file=sys.stderr)
        return 2

    failures: list[str] = []
    for path in files:
        try:
            data = path.read_bytes()
        except OSError as exc:
            failures.append(f"{path.relative_to(ROOT)}: cannot read: {exc}")
            continue

        relative = path.relative_to(ROOT).as_posix()
        if len(data) < MIN_BYTES:
            failures.append(
                f"{relative}: {len(data)} bytes; minimum is {MIN_BYTES} (205 × 1024)"
            )

        try:
            root = ET.fromstring(data)
            tag = root.tag.rsplit("}", 1)[-1].lower()
            if tag != "svg":
                failures.append(f"{relative}: root element is <{tag}>, expected <svg>")
        except ET.ParseError as exc:
            failures.append(f"{relative}: malformed SVG/XML: {exc}")

        if b"ivh-svg-size-floor-manifest" in data:
            failures.append(
                f"{relative}: obsolete auto-padding manifest detected; replace it with meaningful content"
            )

    if failures:
        print(f"FAIL: {len(failures)} SVG issue(s) across {len(files)} tracked file(s)")
        for item in failures:
            print(f" - {item}")
        return 1

    print(f"PASS: {len(files)} tracked SVG files meet the 205 KiB floor and parse as SVG/XML")
    print("NOTE: visual rendering and accessibility still require dedicated evidence/review.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

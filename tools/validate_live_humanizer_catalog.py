#!/usr/bin/env python3
"""Validate the checked-in live humanizer descriptor catalog."""

from __future__ import annotations

import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "src" / "live_humanizer_catalog.inc"
EXPECTED_COUNT = 133

ROW = re.compile(
    r'^\s*\{(?P<id>\d+)u,\s*"(?P<slug>[^"]+)",\s*"(?P<name>[^"]+)",'
    r'\s*"[^"]*",\s*LiveHumanizerFamily::[A-Za-z_][A-Za-z0-9_]*,\s*'
    r'\{(?P<values>[^}]+)\}\},?\s*$'
)
FLOAT = re.compile(r"^-?(?:\d+\.\d*|\.\d+)(?:[eE][+-]?\d+)?f$")
INTEGER_FLOAT_SUFFIX = re.compile(r"(?<![A-Za-z0-9_.])-?\d+f\b")


def main() -> int:
    if not CATALOG.is_file():
        print(f"missing catalog: {CATALOG}", file=sys.stderr)
        return 1

    text = CATALOG.read_text(encoding="utf-8")
    invalid = INTEGER_FLOAT_SUFFIX.findall(text)
    if invalid:
        print(
            "invalid C++ float literals (add a decimal point): "
            + ", ".join(invalid[:12]),
            file=sys.stderr,
        )
        return 1

    rows = []
    malformed = []
    for line_number, line in enumerate(text.splitlines(), start=1):
        if not line.strip():
            continue
        match = ROW.fullmatch(line)
        if match is None:
            malformed.append(line_number)
            continue
        values = [value.strip() for value in match.group("values").split(",")]
        if len(values) != 5 or any(FLOAT.fullmatch(value) is None for value in values):
            print(f"line {line_number}: expected five valid float parameters", file=sys.stderr)
            return 1
        rows.append((int(match.group("id")), match.group("slug")))

    if malformed:
        print(f"malformed catalog rows at lines: {malformed[:12]}", file=sys.stderr)
        return 1
    if len(rows) != EXPECTED_COUNT:
        print(f"expected {EXPECTED_COUNT} descriptors, found {len(rows)}", file=sys.stderr)
        return 1
    if [row[0] for row in rows] != list(range(1, EXPECTED_COUNT + 1)):
        print("descriptor ids must be unique and contiguous from 1 to 133", file=sys.stderr)
        return 1
    slugs = [row[1] for row in rows]
    if len(set(slugs)) != len(slugs):
        print("descriptor slugs must be unique", file=sys.stderr)
        return 1

    print(f"live humanizer catalog: {len(rows)} descriptors, 5 valid float parameters each")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

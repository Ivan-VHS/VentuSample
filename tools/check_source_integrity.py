#!/usr/bin/env python3
"""Fail fast on duplicate public declarations and duplicate CMake targets.

Stable diagnostics:
  VNT-BLD-0001: a CMake target name is declared more than once.
  VNT-API-0001: a public enum type is declared more than once.
  VNT-API-0002: a struct contains duplicate member declarations.

This is a source-integrity gate, not a C++ parser. It intentionally validates
the hand-maintained public generator contract and CMake target registry.
"""
from __future__ import annotations

import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TARGET_PATTERN = re.compile(
    r"^\s*add_(?:library|executable|custom_target)\s*\(\s*([A-Za-z0-9_.+-]+)",
    re.MULTILINE,
)
ENUM_PATTERN = re.compile(
    r"^\s*enum\s+class\s+([A-Za-z_]\w*)\b",
    re.MULTILINE,
)
STRUCT_PATTERN = re.compile(
    r"^struct\s+([A-Za-z_]\w*)\s*\{(.*?)^\};",
    re.MULTILINE | re.DOTALL,
)
FIELD_PATTERN = re.compile(
    r"^\s*(?:const\s+)?[A-Za-z_]\w*(?:::\w+)*(?:\s*<[^;{}]+>)?"
    r"(?:\s*[*&])?\s+([A-Za-z_]\w*)\s*"
    r"(?:\{[^{}]*\}|=\s*[^;{}]+)?\s*;\s*$",
    re.MULTILINE,
)


def duplicates(values: list[str]) -> dict[str, int]:
    counts: dict[str, int] = defaultdict(int)
    for value in values:
        counts[value] += 1
    return {name: count for name, count in counts.items() if count > 1}


def inspect() -> list[str]:
    errors: list[str] = []
    cmake_path = ROOT / "CMakeLists.txt"
    header_path = ROOT / "src" / "generator.hpp"

    if not cmake_path.is_file():
        return ["VNT-BLD-0002: CMakeLists.txt is missing."]
    if not header_path.is_file():
        return ["VNT-API-0003: src/generator.hpp is missing."]

    cmake_paths = [cmake_path, *sorted((ROOT / "modules").glob("*/CMakeLists.txt"))]
    targets: list[str] = []
    for path in cmake_paths:
        if path.is_file():
            targets.extend(
                match.group(1)
                for match in TARGET_PATTERN.finditer(path.read_text(encoding="utf-8"))
            )
    for name, count in sorted(duplicates(targets).items()):
        errors.append(
            f"VNT-BLD-0001: CMake target '{name}' is declared {count} times; "
            "keep one owner and attach consumers with target_link_libraries()."
        )

    header = header_path.read_text(encoding="utf-8")
    enums = [match.group(1) for match in ENUM_PATTERN.finditer(header)]
    for name, count in sorted(duplicates(enums).items()):
        errors.append(
            f"VNT-API-0001: enum '{name}' is declared {count} times; "
            "keep one canonical declaration."
        )

    for struct_name, body in STRUCT_PATTERN.findall(header):
        members = [match.group(1) for match in FIELD_PATTERN.finditer(body)]
        for name, count in sorted(duplicates(members).items()):
            errors.append(
                f"VNT-API-0002: struct '{struct_name}' contains member '{name}' "
                f"{count} times; preserve one source of truth for the field."
            )

    return errors


def main() -> int:
    errors = inspect()
    if errors:
        print("\n".join(errors), file=sys.stderr)
        return 1
    print("Source integrity passed: CMake targets and generator declarations are unique.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

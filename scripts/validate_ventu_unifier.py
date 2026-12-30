#!/usr/bin/env python3
"""Enforce VentuSample's unified native application wiring.

This is a structural build-graph check, not a substitute for compiling or
running the C++ integration suite.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CMAKE_PATH = ROOT / "CMakeLists.txt"


def commands(source: str, command: str) -> list[tuple[str, str]]:
    pattern = re.compile(
        rf"(?ms)^\s*{re.escape(command)}\s*\(\s*([A-Za-z0-9_.+-]+)\b([^)]*)\)"
    )
    return [(match.group(1), match.group(2)) for match in pattern.finditer(source)]


def target_body(source: str, command: str, target: str) -> str | None:
    matches = [body for name, body in commands(source, command) if name == target]
    if len(matches) != 1:
        return None
    return matches[0]


def main() -> int:
    errors: list[str] = []
    if not CMAKE_PATH.is_file():
        print(f"ERROR: missing {CMAKE_PATH}")
        return 1

    cmake = CMAKE_PATH.read_text(encoding="utf-8")
    libraries = commands(cmake, "add_library")
    executables = commands(cmake, "add_executable")

    daw = target_body(cmake, "add_library", "ventusample_daw")
    core = target_body(cmake, "add_library", "ventusample_core")
    core_links = target_body(cmake, "target_link_libraries", "ventusample_core")
    facade_test = target_body(cmake, "add_executable", "ventusample_facade_tests")
    facade_test_links = target_body(cmake, "target_link_libraries", "ventusample_facade_tests")

    if daw is None or "src/daw_engine.cpp" not in daw:
        errors.append("ventusample_daw must be the owner of src/daw_engine.cpp")

    owners = sorted(
        name for name, body in libraries + executables
        if re.search(r"(?<![A-Za-z0-9_./-])src/daw_engine\.cpp(?![A-Za-z0-9_./-])", body)
    )
    if owners != ["ventusample_daw"]:
        errors.append(
            "src/daw_engine.cpp must have exactly one build owner "
            f"(ventusample_daw); found {owners or 'none'}"
        )

    if core is None or "src/facade.cpp" not in core or "src/facade.hpp" not in core:
        errors.append("ventusample_core must compile the shared src/facade.cpp gateway")

    if core_links is None or "ventusample_daw" not in core_links:
        errors.append("ventusample_core must link the canonical ventusample_daw target")

    if core_links is None or "ventusample_audio_telemetry" not in core_links:
        errors.append("ventusample_core must retain the shared audio telemetry contract")

    if facade_test is None or "tests/test_facade.cpp" not in facade_test:
        errors.append("the cross-domain facade integration test target is missing")

    if facade_test_links is None or "ventusample_core" not in facade_test_links:
        errors.append("ventusample_facade_tests must link the real application core")

    if not re.search(
        r"(?is)add_test\s*\(\s*NAME\s+ventusample-facade-integration\s+COMMAND\s+ventusample_facade_tests\s*\)",
        cmake,
    ):
        errors.append("the facade integration executable must be registered with CTest")

    if not re.search(r"(?is)add_test\s*\(\s*NAME\s+ventusample-unifier-wiring\b", cmake):
        errors.append("the unifier wiring audit must run under CTest when Python is available")

    for relative in (
        "src/facade.cpp",
        "src/facade.hpp",
        "src/daw_engine.cpp",
        "src/daw_engine.hpp",
        "tests/test_facade.cpp",
    ):
        if not (ROOT / relative).is_file():
            errors.append(f"declared integration source is missing: {relative}")

    if errors:
        for error in errors:
            print(f"ERROR: {error}")
        print("VentuSample unifier wiring: FAIL")
        return 1

    print("VentuSample unifier wiring: PASS")
    print("- one canonical DAW implementation owner")
    print("- shared facade compiled into the application core")
    print("- application core links DAW and telemetry contracts")
    print("- cross-domain facade test is registered with CTest")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

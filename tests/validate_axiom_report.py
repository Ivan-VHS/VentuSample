#!/usr/bin/env python3
"""Validate the real Axiom JSON emitted by the compiled native regression target."""

from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path

import jsonschema


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: validate_axiom_report.py <axiom-test-executable>", file=sys.stderr)
        return 2

    executable = Path(sys.argv[1])
    if not executable.is_file():
        print(f"Axiom test executable not found: {executable}", file=sys.stderr)
        return 2

    repository_root = Path(__file__).resolve().parents[1]
    schema_path = repository_root / "schemas" / "ventusample.axiom-verifier.v1.schema.json"
    schema = json.loads(schema_path.read_text(encoding="utf-8"))
    output = subprocess.check_output(
        [str(executable), "--emit-report"],
        cwd=repository_root,
        text=True,
        encoding="utf-8",
    )
    report = json.loads(output)
    jsonschema.validate(instance=report, schema=schema)

    if report.get("valid") is not True or report.get("compliant") is not True:
        raise AssertionError("The deterministic one-shot fixture must pass its own release profile.")
    if report.get("integrated_lufs") is not None:
        raise AssertionError("A 20 ms one-shot must not invent integrated LUFS.")
    print("Axiom report JSON schema validation passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

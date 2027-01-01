#!/usr/bin/env python3
"""Validate the VentuSample history catalog and its repository evidence links."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CATALOG_PATH = ROOT / "docs" / "VENTUSAMPLE_HISTORY_CATALOG_V1.json"
ROADMAP_PATH = ROOT / "docs" / "VENTUSAMPLE_V7_V14_ROADMAP_V1.md"
HISTORY_PATH = ROOT / "docs" / "VENTUSAMPLE_HISTORY_AND_PRODUCT_CANON_V1.md"


def fail(message: str) -> None:
    raise SystemExit(f"history-catalog: FAIL: {message}")


def main() -> int:
    try:
        catalog = json.loads(CATALOG_PATH.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"cannot load catalog: {exc}")

    if catalog.get("schema") != "ventusample.history-catalog.v1":
        fail("unexpected catalog schema identifier")

    workstreams = catalog.get("workstreams")
    if not isinstance(workstreams, list) or not workstreams:
        fail("workstreams must be a non-empty array")

    identifiers: set[str] = set()
    evidence_count = 0
    for item in workstreams:
        if not isinstance(item, dict):
            fail("workstream entry must be an object")
        identifier = item.get("id")
        if not isinstance(identifier, str) or not re.fullmatch(r"[a-z0-9-]+", identifier):
            fail(f"invalid workstream id: {identifier!r}")
        if identifier in identifiers:
            fail(f"duplicate workstream id: {identifier}")
        identifiers.add(identifier)

        if item.get("status") not in {
            "implemented", "partial", "catalogue-mixed", "planned", "unverified"
        }:
            fail(f"invalid status for {identifier}")

        evidence = item.get("evidence")
        if not isinstance(evidence, list) or not evidence:
            fail(f"{identifier} has no evidence paths")
        for relative_path in evidence:
            candidate = ROOT / relative_path
            if not candidate.exists():
                fail(f"{identifier} evidence path does not exist: {relative_path}")
            evidence_count += 1

    versions = catalog.get("roadmap", {}).get("versions", [])
    expected_versions = [f"V{number}" for number in range(7, 15)]
    if versions != expected_versions:
        fail(f"roadmap versions must be exactly {expected_versions}")

    for path in (ROADMAP_PATH, HISTORY_PATH):
        if not path.is_file():
            fail(f"missing companion document: {path.relative_to(ROOT)}")

    roadmap = ROADMAP_PATH.read_text(encoding="utf-8")
    for version in expected_versions:
        if not re.search(rf"^## {version} — ", roadmap, flags=re.MULTILINE):
            fail(f"roadmap heading missing for {version}")

    readme = (ROOT / "README.md").read_text(encoding="utf-8")
    if "VENTUSAMPLE_HISTORY_AND_PRODUCT_CANON_V1.md" not in readme:
        fail("root README does not link the historical product canon")
    if "VENTUSAMPLE_V7_V14_ROADMAP_V1.md" not in readme:
        fail("root README does not link the V7–V14 roadmap")

    print(
        "history-catalog: PASS "
        f"({len(workstreams)} workstreams, {evidence_count} evidence paths, "
        f"{len(expected_versions)} roadmap stages)"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())

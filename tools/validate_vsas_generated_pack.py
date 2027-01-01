#!/usr/bin/env python3
"""Validate a real generated Creative Pack against VSAS and its final file bytes."""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path

from jsonschema import Draft202012Validator


def fail(message: str) -> int:
    print(f"VSAS VALIDATION FAILED: {message}", file=sys.stderr)
    return 1


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pack-root", required=True, type=Path)
    parser.add_argument(
        "--schema",
        type=Path,
        default=Path("schemas/ventusample.industry-assurance.v1.schema.json"),
    )
    args = parser.parse_args()

    pack_root = args.pack_root.resolve()
    schema_path = args.schema.resolve()
    if not pack_root.is_dir():
        return fail(f"pack directory does not exist: {pack_root}")
    if not schema_path.is_file():
        return fail(f"VSAS schema does not exist: {schema_path}")

    manifests = sorted(pack_root.rglob("creative_pack.json"))
    if len(manifests) != 1:
        return fail(f"expected exactly one creative_pack.json, found {len(manifests)}")

    try:
        manifest = json.loads(manifests[0].read_text(encoding="utf-8"))
        schema = json.loads(schema_path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        return fail(f"cannot read JSON manifest/schema: {exc}")

    assurance = manifest.get("industry_assurance")
    if not isinstance(assurance, dict):
        return fail("creative_pack.json is missing industry_assurance")

    validator = Draft202012Validator(schema)
    errors = sorted(validator.iter_errors(assurance), key=lambda error: list(error.absolute_path))
    if errors:
        for error in errors[:20]:
            location = "/".join(str(part) for part in error.absolute_path) or "<root>"
            print(f"schema error at {location}: {error.message}", file=sys.stderr)
        return fail(f"{len(errors)} schema validation error(s)")

    if assurance["automatic_best_mode"] is not True:
        return fail("automatic_best_mode must be true")
    if assurance["human_approval_required"] is not False:
        return fail("human_approval_required must be false")

    assets = assurance["assets"]
    root = manifests[0].parent.resolve()
    listed: set[Path] = set()
    total_bytes = 0

    for asset in assets:
        relative = Path(asset["path"])
        if relative.is_absolute() or ".." in relative.parts:
            return fail(f"unsafe asset path: {asset['path']}")
        final_path = (root / relative).resolve()
        if root not in final_path.parents or not final_path.is_file():
            return fail(f"asset is missing or escapes the package: {asset['path']}")
        if final_path in listed:
            return fail(f"duplicate asset evidence: {asset['path']}")
        listed.add(final_path)

        size = final_path.stat().st_size
        if size != asset["file_bytes"]:
            return fail(f"file size mismatch for {asset['path']}")
        hasher = hashlib.sha256()
        with final_path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                hasher.update(chunk)
        digest = hasher.hexdigest()
        if digest != asset["sha256"]:
            return fail(f"SHA-256 mismatch for {asset['path']}")
        total_bytes += size

    actual_wavs = {
        path.resolve()
        for path in root.rglob("*")
        if path.is_file() and path.suffix.lower() == ".wav"
    }
    if actual_wavs != listed:
        missing = sorted(str(path.relative_to(root)) for path in actual_wavs - listed)
        extra = sorted(str(path.relative_to(root)) for path in listed - actual_wavs)
        return fail(f"WAV evidence set differs from package; missing={missing}, extra={extra}")

    summary = assurance["summary"]
    if summary["audio_assets_total"] != len(actual_wavs):
        return fail("summary audio_assets_total does not match actual WAV count")
    if summary["post_export_verified_assets"] != len(actual_wavs):
        return fail("summary verified count does not match actual WAV count")
    if summary["failed_assets"] != 0 or summary["sha256_failures"] != 0:
        return fail("manifest records failed assets or digest failures")

    print(
        "VENTUSAMPLE_VSAS_MANIFEST:PASS "
        f"assets={len(actual_wavs)} bytes={total_bytes} "
        f"release={assurance['distribution_disposition']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

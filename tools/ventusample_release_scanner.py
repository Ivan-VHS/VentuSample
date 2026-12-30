#!/usr/bin/env python3
"""Scan a VentuSample release directory and create a VRA-26 evidence report.

The scanner reads every declared WAV with the native VentuSample analyzer,
hashes the actual bytes, checks package inventory and validates explicit
review/provenance attestations. It is offline and never modifies source assets.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import os
import re
import subprocess
import sys
import tempfile
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath
from typing import Any

MANIFEST_SCHEMA = "ventusample.industry-release-manifest.v1"
REPORT_SCHEMA = "ventusample.industry-release-report.vra26"
REPORT_VERSION = "1.0.0"
PROFILE_ID = "sample-pack-2026"
MAX_ASSETS = 256
MAX_FILES = 10_000
MAX_FILE_BYTES = 128 * 1024 * 1024
MAX_TOTAL_BYTES = 2 * 1024 * 1024 * 1024
HEX_256 = re.compile(r"^[0-9a-f]{64}$")
TOKEN = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._:/#-]{0,255}$")


class ReleaseScanError(ValueError):
    """Invalid release input or unsafe filesystem state."""


def _unique_object(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    result: dict[str, Any] = {}
    for key, value in pairs:
        if key in result:
            raise ReleaseScanError(f"duplicate JSON key: {key}")
        result[key] = value
    return result


def _reject_constant(value: str) -> None:
    raise ReleaseScanError(f"non-finite JSON number is not allowed: {value}")


def _read_json(path: Path) -> Any:
    try:
        with path.open("r", encoding="utf-8") as stream:
            return json.load(stream, object_pairs_hook=_unique_object,
                             parse_constant=_reject_constant)
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as error:
        raise ReleaseScanError(f"cannot read JSON manifest: {error}") from error


def _fields(value: Any, required: set[str], label: str) -> dict[str, Any]:
    if not isinstance(value, dict):
        raise ReleaseScanError(f"{label} must be a JSON object")
    missing = required - set(value)
    extra = set(value) - required
    if missing or extra:
        raise ReleaseScanError(
            f"{label} fields mismatch; missing={sorted(missing)}, extra={sorted(extra)}"
        )
    return value


def _integer(value: Any, label: str, minimum: int, maximum: int) -> int:
    if isinstance(value, bool) or not isinstance(value, int):
        raise ReleaseScanError(f"{label} must be an integer")
    if not minimum <= value <= maximum:
        raise ReleaseScanError(f"{label} must be within {minimum}..{maximum}")
    return value


def _number(value: Any, label: str, minimum: float, maximum: float) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ReleaseScanError(f"{label} must be a number")
    result = float(value)
    if not math.isfinite(result) or not minimum <= result <= maximum:
        raise ReleaseScanError(f"{label} must be finite and within {minimum}..{maximum}")
    return result


def _text(value: Any, label: str, maximum: int = 256) -> str:
    if not isinstance(value, str) or not value.strip() or len(value) > maximum:
        raise ReleaseScanError(f"{label} must be non-empty text of at most {maximum} characters")
    return value


def _relative_path(value: Any, label: str) -> str:
    text = _text(value, label, 2048)
    if "\\" in text or "\x00" in text or ":" in text:
        raise ReleaseScanError(f"{label} contains a forbidden path character")
    path = PurePosixPath(text)
    if path.is_absolute() or path.as_posix() != text:
        raise ReleaseScanError(f"{label} must be a normalized relative POSIX path")
    if any(part in {"", ".", ".."} for part in path.parts):
        raise ReleaseScanError(f"{label} contains an unsafe path component")
    return text


def _timestamp(value: Any, label: str) -> str:
    text = _text(value, label, 64)
    normalized = text[:-1] + "+00:00" if text.endswith("Z") else text
    try:
        parsed = datetime.fromisoformat(normalized)
    except ValueError as error:
        raise ReleaseScanError(f"{label} must be an ISO-8601 timestamp") from error
    if parsed.tzinfo is None:
        raise ReleaseScanError(f"{label} must include an explicit timezone")
    return parsed.isoformat()


def _attestation(value: Any, label: str, extra: set[str] | None = None) -> dict[str, Any]:
    fields = {"status", "reviewer", "reviewed_at"} | (extra or set())
    item = _fields(value, fields, label)
    status = _text(item["status"], f"{label}.status", 16)
    if status not in {"passed", "failed", "pending"}:
        raise ReleaseScanError(f"{label}.status must be passed, failed or pending")
    item["status"] = status
    if item["status"] == "passed":
        _text(item["reviewer"], f"{label}.reviewer", 128)
        _timestamp(item["reviewed_at"], f"{label}.reviewed_at")
    else:
        if item["reviewer"] is not None:
            _text(item["reviewer"], f"{label}.reviewer", 128)
        if item["reviewed_at"] is not None:
            _timestamp(item["reviewed_at"], f"{label}.reviewed_at")
    for key in extra or set():
        _text(item[key], f"{label}.{key}", 128)
    return item


def _safe_file(root: Path, relative: str) -> Path:
    candidate = root
    for part in PurePosixPath(relative).parts:
        candidate = candidate / part
        if candidate.is_symlink():
            raise ReleaseScanError(f"symbolic links are forbidden in release packages: {relative}")
    try:
        resolved = candidate.resolve(strict=True)
        resolved.relative_to(root.resolve(strict=True))
    except (OSError, ValueError) as error:
        raise ReleaseScanError(f"file is missing or escapes package root: {relative}") from error
    if not resolved.is_file():
        raise ReleaseScanError(f"package entry is not a regular file: {relative}")
    return resolved


def _hash_file(path: Path) -> tuple[int, str]:
    digest = hashlib.sha256()
    total = 0
    with path.open("rb") as stream:
        while chunk := stream.read(1024 * 1024):
            total += len(chunk)
            if total > MAX_FILE_BYTES:
                raise ReleaseScanError(f"file exceeds the {MAX_FILE_BYTES}-byte scan limit: {path.name}")
            digest.update(chunk)
    return total, digest.hexdigest()


def asset_set_sha256(records: list[dict[str, Any]]) -> str:
    canonical = [
        {"path": item["path"], "size_bytes": item["size_bytes"], "sha256": item["sha256"]}
        for item in sorted(records, key=lambda entry: entry["path"].casefold())
    ]
    encoded = json.dumps(canonical, sort_keys=True, separators=(",", ":"),
                         ensure_ascii=True, allow_nan=False).encode("utf-8")
    return hashlib.sha256(encoded).hexdigest()


def _inventory(root: Path) -> tuple[dict[str, Path], int]:
    entries: dict[str, Path] = {}
    total_bytes = 0
    count = 0
    for current, directories, files in os.walk(root, followlinks=False):
        current_path = Path(current)
        for directory in list(directories):
            child = current_path / directory
            if child.is_symlink():
                raise ReleaseScanError(f"symbolic directory is forbidden: {child.relative_to(root)}")
        for filename in files:
            path = current_path / filename
            if path.is_symlink():
                raise ReleaseScanError(f"symbolic file is forbidden: {path.relative_to(root)}")
            if not path.is_file():
                raise ReleaseScanError(f"non-regular filesystem entry is forbidden: {path.relative_to(root)}")
            relative = path.relative_to(root).as_posix()
            count += 1
            if count > MAX_FILES:
                raise ReleaseScanError(f"package exceeds the {MAX_FILES}-file inventory limit")
            try:
                total_bytes += path.stat().st_size
            except OSError as error:
                raise ReleaseScanError(f"cannot stat package file: {relative}") from error
            if total_bytes > MAX_TOTAL_BYTES:
                raise ReleaseScanError(f"package exceeds the {MAX_TOTAL_BYTES}-byte total limit")
            entries[relative] = path
    return entries, total_bytes


def _run_native(analyzer: Path, asset: Path) -> tuple[dict[str, Any] | None, str | None]:
    try:
        completed = subprocess.run(
            [str(analyzer), str(asset)],
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=120,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        return None, f"native analyzer could not complete: {error}"
    try:
        report = json.loads(completed.stdout)
    except json.JSONDecodeError:
        return None, (
            f"native analyzer returned no valid JSON (exit {completed.returncode}): "
            f"{completed.stderr[-500:]}"
        )
    if not isinstance(report, dict) or report.get("schema") != "ventusample.native-sample-analysis.v1":
        return None, "native analyzer returned an unsupported report schema"
    if not report.get("valid"):
        return report, str(report.get("message") or report.get("error_code") or "invalid WAV")
    if completed.returncode != 0:
        return report, f"native analyzer exited with status {completed.returncode}"
    return report, None


def _add_finding(findings: list[dict[str, str]], code: str, message: str,
                 path: str | None = None) -> None:
    item = {"code": code, "severity": "error", "message": message}
    if path is not None:
        item["path"] = path
    findings.append(item)


def _parse_profile(value: Any) -> dict[str, Any]:
    profile = _fields(value, {
        "id", "sample_rate_hz", "bit_depth", "encoding", "container",
        "max_true_peak_estimate_dbtp", "max_dc_offset", "minimum_bpm", "maximum_bpm",
    }, "profile")
    if profile["id"] != PROFILE_ID:
        raise ReleaseScanError(f"profile.id must be {PROFILE_ID}")
    _integer(profile["sample_rate_hz"], "profile.sample_rate_hz", 44100, 48000)
    if profile["sample_rate_hz"] not in {44100, 48000}:
        raise ReleaseScanError("profile.sample_rate_hz must be 44100 or 48000")
    if profile["bit_depth"] != 24 or profile["encoding"] != "pcm" or profile["container"] != "wav":
        raise ReleaseScanError("VRA-26 commercial profile requires 24-bit PCM WAV")
    _number(profile["max_true_peak_estimate_dbtp"],
            "profile.max_true_peak_estimate_dbtp", -12.0, -1.0)
    _number(profile["max_dc_offset"], "profile.max_dc_offset", 0.0, 0.005)
    minimum_bpm = _integer(profile["minimum_bpm"], "profile.minimum_bpm", 20, 400)
    maximum_bpm = _integer(profile["maximum_bpm"], "profile.maximum_bpm", 20, 400)
    if minimum_bpm > maximum_bpm:
        raise ReleaseScanError("profile minimum_bpm must not exceed maximum_bpm")
    return profile


def _validate_manifest(manifest: Any) -> dict[str, Any]:
    value = _fields(manifest, {
        "schema", "version", "pack_id", "pack_version", "render_instance_id",
        "profile", "seed", "assets", "documents", "reproducibility", "compatibility",
    }, "manifest")
    if value["schema"] != MANIFEST_SCHEMA:
        raise ReleaseScanError(f"manifest schema must be {MANIFEST_SCHEMA}")
    _integer(value["version"], "manifest.version", 1, 1)
    _text(value["pack_id"], "pack_id", 128)
    _text(value["pack_version"], "pack_version", 80)
    _text(value["render_instance_id"], "render_instance_id", 128)
    if not TOKEN.fullmatch(value["render_instance_id"]):
        raise ReleaseScanError("render_instance_id must be a stable token")
    value["profile"] = _parse_profile(value["profile"])
    value["seed"] = _integer(value["seed"], "seed", 0, 2**32 - 1)
    if not isinstance(value["assets"], list) or not 1 <= len(value["assets"]) <= MAX_ASSETS:
        raise ReleaseScanError(f"assets must contain 1..{MAX_ASSETS} entries")

    seen: set[str] = set()
    normalized_assets: list[dict[str, Any]] = []
    required_asset_fields = {
        "path", "kind", "bpm", "key", "bars", "beats_per_bar",
        "expected_size_bytes", "expected_sha256", "provenance_ref",
        "rights", "audition", "edit_review",
    }
    for index, raw in enumerate(value["assets"]):
        item = _fields(raw, required_asset_fields, f"assets[{index}]")
        path = _relative_path(item["path"], f"assets[{index}].path")
        if not path.lower().endswith(".wav"):
            raise ReleaseScanError(f"assets[{index}].path must identify a WAV file")
        if path.casefold() in seen:
            raise ReleaseScanError(f"duplicate asset path: {path}")
        seen.add(path.casefold())
        kind = _text(item["kind"], f"assets[{index}].kind", 16)
        if kind not in {"one-shot", "loop", "stem", "fx"}:
            raise ReleaseScanError(f"assets[{index}].kind is unsupported")
        key = _text(item["key"], f"assets[{index}].key", 64)
        _text(item["provenance_ref"], f"assets[{index}].provenance_ref", 256)
        if not TOKEN.fullmatch(item["provenance_ref"]):
            raise ReleaseScanError(f"assets[{index}].provenance_ref is not a stable reference token")
        _integer(item["expected_size_bytes"], f"assets[{index}].expected_size_bytes", 1, MAX_FILE_BYTES)
        if not isinstance(item["expected_sha256"], str) or not HEX_256.fullmatch(item["expected_sha256"]):
            raise ReleaseScanError(f"assets[{index}].expected_sha256 must be lowercase SHA-256")
        rights = _fields(item["rights"], {"status", "license_ref"}, f"assets[{index}].rights")
        _text(rights["license_ref"], f"assets[{index}].rights.license_ref", 512)
        audition = _attestation(item["audition"], f"assets[{index}].audition")
        edit_review = _attestation(item["edit_review"], f"assets[{index}].edit_review",
                                   {"method", "version"})
        if kind in {"loop", "stem"}:
            _integer(item["bpm"], f"assets[{index}].bpm", 20, 400)
            _integer(item["bars"], f"assets[{index}].bars", 1, 16)
            _integer(item["beats_per_bar"], f"assets[{index}].beats_per_bar", 1, 12)
            if key.lower() == "atonal":
                raise ReleaseScanError(f"assets[{index}] loop/stem must declare a musical key")
        else:
            if item["bpm"] is not None or item["bars"] != 0 or item["beats_per_bar"] != 0:
                raise ReleaseScanError(f"assets[{index}] one-shot/fx must use null BPM and zero bars/meter")
        normalized_assets.append({
            **item, "path": path, "kind": kind, "key": key,
            "rights": rights, "audition": audition, "edit_review": edit_review,
        })
    value["assets"] = normalized_assets

    documents = _fields(value["documents"], {"license", "readme", "preview"}, "documents")
    for name in ("license", "readme", "preview"):
        documents[name] = _relative_path(documents[name], f"documents.{name}")
    if len(set(documents.values())) != 3:
        raise ReleaseScanError("license, readme and preview paths must be different")
    if set(documents.values()) & {item["path"] for item in normalized_assets}:
        raise ReleaseScanError("support-document paths must not overlap declared audio assets")
    value["documents"] = documents

    reproducibility = _fields(value["reproducibility"], {
        "seed", "baseline_asset_set_sha256", "replay_asset_set_sha256",
    }, "reproducibility")
    _integer(reproducibility["seed"], "reproducibility.seed", 0, 2**32 - 1)
    for name in ("baseline_asset_set_sha256", "replay_asset_set_sha256"):
        if not isinstance(reproducibility[name], str) or not HEX_256.fullmatch(reproducibility[name]):
            raise ReleaseScanError(f"reproducibility.{name} must be lowercase SHA-256")
    value["reproducibility"] = reproducibility

    compatibility = value["compatibility"]
    if not isinstance(compatibility, list) or not 1 <= len(compatibility) <= 64:
        raise ReleaseScanError("compatibility must contain 1..64 host test records")
    normalized_compatibility = []
    for index, raw in enumerate(compatibility):
        record = _fields(raw, {
            "host", "version", "status", "test_id", "tester", "verified_at", "report_ref",
        }, f"compatibility[{index}]")
        _text(record["host"], f"compatibility[{index}].host", 128)
        _text(record["version"], f"compatibility[{index}].version", 64)
        _text(record["status"], f"compatibility[{index}].status", 32)
        _text(record["test_id"], f"compatibility[{index}].test_id", 128)
        _text(record["tester"], f"compatibility[{index}].tester", 128)
        _timestamp(record["verified_at"], f"compatibility[{index}].verified_at")
        _text(record["report_ref"], f"compatibility[{index}].report_ref", 256)
        normalized_compatibility.append(record)
    value["compatibility"] = normalized_compatibility
    return value


def _asset_recipe(asset: dict[str, Any]) -> tuple[Any, ...]:
    return (
        asset["path"], asset["kind"], asset["bpm"], asset["key"],
        asset["bars"], asset["beats_per_bar"], asset["provenance_ref"],
    )


def _verify_replay_directory(
    package_root: Path,
    replay_directory: str | Path | None,
    manifest_name: str,
    manifest: dict[str, Any],
    original_hashes: dict[str, tuple[int, str]],
    original_asset_set_sha256: str,
    findings: list[dict[str, str]],
) -> tuple[bool, str, str, int, str]:
    """Verify a second, separately rendered package from its actual WAV bytes."""
    findings_before = len(findings)
    if replay_directory is None:
        _add_finding(findings, "pack.replay_directory_missing",
                     "A separately rendered replay directory is required for READY.")
        return False, "", "", 0, ""

    replay_root = Path(replay_directory)
    if replay_root.is_symlink() or not replay_root.is_dir():
        _add_finding(findings, "pack.replay_directory_invalid",
                     "Replay output must be an existing, non-symbolic directory.")
        return False, "", "", 0, ""
    replay_root = replay_root.resolve(strict=True)
    if replay_root == package_root:
        _add_finding(findings, "pack.replay_not_independent",
                     "Replay output must be a separate directory from the release package.")
        return False, "", "", 0, ""
    try:
        replay_root.relative_to(package_root)
        nested = True
    except ValueError:
        nested = False
    try:
        package_root.relative_to(replay_root)
        replay_is_parent = True
    except ValueError:
        replay_is_parent = False
    if nested or replay_is_parent:
        _add_finding(findings, "pack.replay_not_independent",
                     "Replay and release directories must not contain one another.")
        return False, "", "", 0, ""

    try:
        replay_manifest_path = _safe_file(replay_root, manifest_name)
        if replay_manifest_path.stat().st_size > 1024 * 1024:
            raise ReleaseScanError("replay manifest exceeds the 1 MiB limit")
        replay_manifest_sha256 = _hash_file(replay_manifest_path)[1]
        replay_manifest = _validate_manifest(_read_json(replay_manifest_path))
        replay_inventory, _ = _inventory(replay_root)
    except (ReleaseScanError, OSError, TypeError, KeyError, OverflowError) as error:
        _add_finding(findings, "pack.replay_manifest_invalid",
                     f"Second render manifest or inventory is invalid: {error}")
        return False, "", "", 0, ""

    if replay_manifest["pack_id"] != manifest["pack_id"] or \
       replay_manifest["pack_version"] != manifest["pack_version"]:
        _add_finding(findings, "pack.replay_identity_mismatch",
                     "Second render pack id/version does not match the release package.")
    if replay_manifest["render_instance_id"] == manifest["render_instance_id"]:
        _add_finding(findings, "pack.replay_instance_not_independent",
                     "Second render must have a distinct render-instance identifier.")
    if replay_manifest["seed"] != manifest["seed"] or \
       replay_manifest["reproducibility"]["seed"] != manifest["seed"]:
        _add_finding(findings, "pack.replay_seed_mismatch",
                     "Second render must declare the same seed as the release package.")
    if replay_manifest["profile"] != manifest["profile"]:
        _add_finding(findings, "pack.replay_profile_mismatch",
                     "Second render uses a different VRA-26 export profile.")

    original_recipes = sorted(_asset_recipe(item) for item in manifest["assets"])
    replay_recipes = sorted(_asset_recipe(item) for item in replay_manifest["assets"])
    if replay_recipes != original_recipes:
        _add_finding(findings, "pack.replay_recipe_mismatch",
                     "Second render asset list or musical/source metadata differs from the release manifest.")

    expected_asset_paths = {item["path"] for item in manifest["assets"]}
    preview_path = manifest["documents"]["preview"]
    expected_wav_paths = expected_asset_paths | (
        {preview_path} if preview_path.lower().endswith(".wav") else set()
    )
    replay_wav_paths = {
        relative for relative in replay_inventory if relative.lower().endswith(".wav")
    }
    if replay_wav_paths != expected_wav_paths:
        _add_finding(findings, "pack.replay_inventory_mismatch",
                     "Second render WAV inventory does not match its declared assets and preview.")

    replay_hashes: dict[str, tuple[int, str]] = {}
    replay_records: list[dict[str, Any]] = []
    for item in manifest["assets"]:
        relative = item["path"]
        try:
            replay_path = _safe_file(replay_root, relative)
            size, digest = _hash_file(replay_path)
        except (ReleaseScanError, OSError) as error:
            _add_finding(findings, "pack.replay_asset_missing",
                         f"Second render asset is missing or unreadable: {error}", relative)
            continue
        replay_hashes[relative] = (size, digest)
        replay_records.append({"path": relative, "size_bytes": size, "sha256": digest})
        expected_replay = next(
            (entry for entry in replay_manifest["assets"] if entry["path"] == relative),
            None,
        )
        if expected_replay is None or \
           size != expected_replay["expected_size_bytes"] or \
           digest != expected_replay["expected_sha256"]:
            _add_finding(findings, "pack.replay_manifest_hash_mismatch",
                         "Second render bytes do not match its own release manifest.", relative)
        original = original_hashes.get(relative)
        if original is None or (size, digest) != original:
            _add_finding(findings, "pack.replay_output_mismatch",
                         "Second render bytes differ from the release output.", relative)

    replay_asset_set_sha256 = asset_set_sha256(replay_records)
    replay_reproducibility = replay_manifest["reproducibility"]
    if replay_reproducibility["baseline_asset_set_sha256"] != replay_asset_set_sha256 or \
       replay_reproducibility["replay_asset_set_sha256"] != replay_asset_set_sha256:
        _add_finding(findings, "pack.replay_manifest_asset_set_mismatch",
                     "Second render reproducibility hashes do not match the actual replay files.")

    release_reproducibility = manifest["reproducibility"]
    if release_reproducibility["baseline_asset_set_sha256"] != original_asset_set_sha256:
        _add_finding(findings, "pack.baseline_hash_mismatch",
                     "Release manifest baseline hash does not match actual first-render files.")
    if release_reproducibility["replay_asset_set_sha256"] != replay_asset_set_sha256:
        _add_finding(findings, "pack.replay_hash_mismatch",
                     "Release manifest replay hash does not match actual second-render files.")
    if original_asset_set_sha256 != replay_asset_set_sha256:
        _add_finding(findings, "pack.deterministic_replay_mismatch",
                     "Independent render outputs are not byte-identical.")

    # Re-scan the second directory after hashing so a concurrent mutation cannot pass.
    try:
        final_replay_inventory, _ = _inventory(replay_root)
        if set(final_replay_inventory) != set(replay_inventory):
            _add_finding(findings, "pack.replay_inventory_changed",
                         "Second render package inventory changed during verification.")
        for relative, before in replay_hashes.items():
            after = _hash_file(final_replay_inventory[relative]) \
                if relative in final_replay_inventory else None
            if after != before:
                _add_finding(findings, "pack.replay_asset_changed_during_scan",
                             "Second render asset changed during verification.", relative)
        replay_manifest_relative = replay_manifest_path.relative_to(replay_root).as_posix()
        final_manifest_hash = (
            _hash_file(final_replay_inventory[replay_manifest_relative])[1]
            if replay_manifest_relative in final_replay_inventory else ""
        )
        if final_manifest_hash != replay_manifest_sha256:
            _add_finding(findings, "pack.replay_manifest_changed_during_scan",
                         "Second render manifest changed during verification.")
    except (ReleaseScanError, OSError) as error:
        _add_finding(findings, "pack.replay_inventory_unstable",
                     f"Second render package could not be revalidated: {error}")

    return (
        len(findings) == findings_before,
        replay_asset_set_sha256,
        replay_manifest_sha256,
        len(replay_hashes),
        replay_manifest["render_instance_id"],
    )


def scan_release(
    pack_directory: str | Path,
    analyzer: str | Path,
    manifest_name: str = "ventusample-release.json",
    replay_directory: str | Path | None = None,
) -> dict[str, Any]:
    root = Path(pack_directory)
    if root.is_symlink() or not root.is_dir():
        raise ReleaseScanError("pack directory must be an existing, non-symbolic directory")
    root = root.resolve(strict=True)
    analyzer_path = Path(analyzer)
    if not analyzer_path.is_file():
        raise ReleaseScanError("native VentuSample release analyzer does not exist")
    manifest_relative = _relative_path(manifest_name, "manifest_name")
    manifest_path = _safe_file(root, manifest_relative)
    if manifest_path.stat().st_size > 1024 * 1024:
        raise ReleaseScanError("release manifest exceeds the 1 MiB limit")
    manifest_hash_at_start = _hash_file(manifest_path)[1]
    manifest = _validate_manifest(_read_json(manifest_path))
    profile = manifest["profile"]
    findings: list[dict[str, str]] = []
    inventory, total_bytes = _inventory(root)

    asset_paths = [item["path"] for item in manifest["assets"]]
    document_paths = list(manifest["documents"].values())
    allowed_paths = {manifest_relative, *asset_paths, *document_paths}
    actual_paths = set(inventory)
    missing_paths = sorted(allowed_paths - actual_paths)
    unlisted_paths = sorted(actual_paths - allowed_paths)
    for path in missing_paths:
        _add_finding(findings, "package.file_missing", "Required package file is missing.", path)
    for path in unlisted_paths:
        _add_finding(findings, "package.file_unlisted", "Package contains a file not declared by its manifest.", path)

    file_records: list[dict[str, Any]] = []
    actual_hashes: dict[str, tuple[int, str]] = {}
    for relative, path in sorted(inventory.items()):
        try:
            size, digest = _hash_file(path)
        except ReleaseScanError as error:
            _add_finding(findings, "package.file_unreadable", str(error), relative)
            continue
        actual_hashes[relative] = (size, digest)
        role = "manifest" if relative == manifest_relative else (
            "asset" if relative in asset_paths else (
                next((name for name, doc_path in manifest["documents"].items()
                      if doc_path == relative), "unlisted")
            )
        )
        file_records.append({"path": relative, "role": role,
                             "size_bytes": size, "sha256": digest})

    document_checks: dict[str, bool] = {}
    document_texts: dict[str, str] = {}
    for role, relative in manifest["documents"].items():
        record = actual_hashes.get(relative)
        ok = record is not None and record[0] > 0
        if ok and role in {"license", "readme"}:
            try:
                content = inventory[relative].read_text(encoding="utf-8")
                ok = bool(content.strip())
                if ok:
                    document_texts[role] = content
            except (OSError, UnicodeDecodeError):
                ok = False
        if ok and role == "preview":
            ok = Path(relative).suffix.lower() in {".wav", ".mp3", ".flac", ".aiff", ".aif"}
        document_checks[role] = ok
        if not ok:
            _add_finding(findings, f"package.{role}_invalid",
                         f"Required {role} document is missing, empty or invalid.", relative)

    duplicate_names = 0
    casefold_names: set[str] = set()
    checksum_failures = 0
    rights_failures = 0
    audition_failures = 0
    provenance_complete = True
    scanned_assets: list[dict[str, Any]] = []
    policy_assets: list[list[Any]] = []

    for item in manifest["assets"]:
        relative = item["path"]
        actual = actual_hashes.get(relative)
        checksum_ok = (
            actual is not None
            and actual[0] == item["expected_size_bytes"]
            and actual[1] == item["expected_sha256"]
        )
        if actual is not None:
            marker = Path(relative).name.casefold()
            if marker in casefold_names:
                duplicate_names += 1
                _add_finding(findings, "asset.duplicate_name",
                             "Asset filename is duplicated, ignoring directory.", relative)
            casefold_names.add(marker)
        if not checksum_ok:
            checksum_failures += 1
            _add_finding(findings, "asset.checksum_mismatch",
                         "Actual file size/SHA-256 does not match the release manifest.", relative)

        rights = item["rights"]
        license_path = manifest["documents"]["license"]
        license_ref = rights.get("license_ref")
        license_anchor = (
            license_ref[len(license_path) + 1:]
            if isinstance(license_ref, str)
            and license_ref.startswith(license_path + "#")
            else ""
        )
        rights_ok = (
            rights.get("status") == "cleared"
            and bool(license_anchor)
            and document_checks.get("license", False)
            and license_anchor in document_texts.get("license", "")
            and bool(item["provenance_ref"])
        )
        if not rights_ok:
            rights_failures += 1
            provenance_complete = False
            _add_finding(findings, "asset.rights_unverified",
                         "Rights clearance must reference the included license and a provenance record.",
                         relative)

        audition_ok = item["audition"]["status"] == "passed"
        if not audition_ok:
            audition_failures += 1
            _add_finding(findings, "asset.audition_missing",
                         "A recorded human audition is required for every asset.", relative)

        edit_review_ok = item["edit_review"]["status"] == "passed"
        if not edit_review_ok:
            _add_finding(findings, "asset.edit_review_missing",
                         "A recorded edit-integrity review is required for every asset.", relative)

        analysis: dict[str, Any] | None = None
        native_error: str | None = None
        wav_info: dict[str, Any] = {}
        metrics: dict[str, Any] = {
            "frames": 0, "sample_peak_dbfs": -120.0,
            "true_peak_estimate_dbtp": 6.0, "dc_offset_linear": 1.0,
            "clipped_samples": 1, "mono_fold_down_rms_ratio": 0.0,
            "stereo_correlation": None, "technical_score": 0,
            "grade": "Rejected", "converged": False, "passed": False,
            "integrated_lufs": None, "issues": [],
        }

        if actual is not None and actual[0] <= MAX_FILE_BYTES:
            analysis, native_error = _run_native(analyzer_path, inventory[relative])
            if analysis and analysis.get("valid") is True:
                wav_info = analysis.get("wav", {})
                native_metrics = analysis.get("analysis", {})
                metrics.update(native_metrics)
                metrics["frames"] = wav_info.get("frames", 0)
                metrics["sample_rate_hz"] = wav_info.get("sample_rate_hz")
                metrics["channels"] = wav_info.get("channels")
                metrics["bit_depth"] = wav_info.get("bit_depth")
                metrics["encoding"] = wav_info.get("encoding")
            else:
                _add_finding(findings, "asset.native_analysis_failed",
                             native_error or "Native signal analysis failed.", relative)
        else:
            _add_finding(findings, "asset.native_analysis_unavailable",
                         "Asset is missing or exceeds the native analyzer's per-file bound.", relative)

        format_ok = (
            wav_info.get("container") == profile["container"]
            and wav_info.get("encoding") == profile["encoding"]
            and wav_info.get("bit_depth") == profile["bit_depth"]
            and wav_info.get("sample_rate_hz") == profile["sample_rate_hz"]
            and wav_info.get("channels") in {1, 2}
            and isinstance(wav_info.get("frames"), int)
            and wav_info["frames"] > 0
        )
        if analysis and analysis.get("valid") and not format_ok:
            _add_finding(findings, "asset.audio_format_mismatch",
                         "Measured WAV format differs from the selected VRA-26 profile.", relative)

        native_pass = (
            metrics.get("valid") is True
            and metrics.get("passed") is True
            and metrics.get("converged") is True
            and metrics.get("round_safety_cap_reached") is False
        )
        if analysis and analysis.get("valid") and not native_pass:
            _add_finding(findings, "asset.native_quality_rejected",
                         "Native Sample Quality Gate did not produce a converged passing report.", relative)

        frames = int(wav_info.get("frames") or 0)
        channels = int(wav_info.get("channels") or 0)
        sample_rate = int(wav_info.get("sample_rate_hz") or 0)
        measured_bit_depth = int(wav_info.get("bit_depth") or 0)
        measured_encoding = wav_info.get("encoding") or ""
        measured_container = wav_info.get("container") or ""
        sample_peak = float(metrics.get("sample_peak_dbfs", -120.0))
        true_peak = float(metrics.get("true_peak_estimate_dbtp", 6.0))
        clipped_samples = int(metrics.get("clipped_samples", 1))
        dc_offset = float(metrics.get("dc_offset_linear", 1.0))
        mono_ratio = (
            1.0 if channels == 1 else
            float(metrics.get("mono_fold_down_rms_ratio") or 0.0)
        )

        grid_ok = True
        expected_loop_frames = 0
        bpm = item["bpm"] if item["bpm"] is not None else 0
        bars = item["bars"]
        beats_per_bar = item["beats_per_bar"]
        if item["kind"] in {"loop", "stem"} and frames > 0:
            raw_expected = sample_rate * 60.0 * beats_per_bar * bars / bpm
            expected_loop_frames = int(round(raw_expected))
            grid_ok = abs(frames - expected_loop_frames) <= 1
            if not grid_ok:
                _add_finding(findings, "asset.loop_grid_mismatch",
                             f"Loop length differs from the declared grid by {abs(frames - expected_loop_frames)} frames.",
                             relative)
            if not profile["minimum_bpm"] <= bpm <= profile["maximum_bpm"]:
                grid_ok = False
                _add_finding(findings, "asset.bpm_out_of_profile",
                             "Loop BPM is outside the release profile.", relative)

        peak_ok = sample_peak <= 0.0 and true_peak <= profile["max_true_peak_estimate_dbtp"]
        clipping_ok = clipped_samples == 0
        dc_ok = dc_offset <= profile["max_dc_offset"]
        stereo_ok = channels == 1 or mono_ratio >= 0.10
        if analysis and analysis.get("valid"):
            if not peak_ok:
                _add_finding(findings, "asset.peak_headroom_failed",
                             "Measured sample/inter-sample peak exceeds the profile ceiling.", relative)
            if not clipping_ok:
                _add_finding(findings, "asset.clipping_detected",
                             "Native analysis found clipped sample frames.", relative)
            if not dc_ok:
                _add_finding(findings, "asset.dc_offset_failed",
                             "Measured DC offset exceeds the profile ceiling.", relative)
            if not stereo_ok:
                _add_finding(findings, "asset.mono_compatibility_failed",
                             "Stereo asset loses too much energy in mono fold-down.", relative)

        edit_ok = edit_review_ok and grid_ok
        scanned_asset = {
            "path": relative,
            "kind": item["kind"],
            "size_bytes": actual[0] if actual else 0,
            "sha256": actual[1] if actual else "",
            "checksum_verified": checksum_ok,
            "measured_wav": wav_info,
            "native_sample_quality": {
                "passed": native_pass,
                "converged": bool(metrics.get("converged")),
                "technical_score": metrics.get("technical_score", 0),
                "grade": metrics.get("grade", "Rejected"),
                "sample_peak_dbfs": sample_peak,
                "true_peak_estimate_dbtp": true_peak,
                "rms_dbfs": metrics.get("rms_dbfs", -120.0),
                "dc_offset_linear": dc_offset,
                "clipped_samples": clipped_samples,
                "stereo_correlation": metrics.get("stereo_correlation"),
                "mono_fold_down_rms_ratio": mono_ratio,
                "integrated_lufs": metrics.get("integrated_lufs"),
                "issues": metrics.get("issues", []),
            },
            "musical_metadata": {
                "bpm": item["bpm"], "key": item["key"],
                "bars": bars, "beats_per_bar": beats_per_bar,
                "expected_loop_frames": expected_loop_frames,
                "loop_grid_passed": grid_ok,
            },
            "attestations": {
                "rights_cleared": rights_ok,
                "license_ref": rights.get("license_ref"),
                "provenance_ref": item["provenance_ref"],
                "human_audition_passed": audition_ok,
                "audition_reviewer": item["audition"]["reviewer"],
                "audition_reviewed_at": item["audition"]["reviewed_at"],
                "edit_integrity_passed": edit_ok,
                "edit_reviewer": item["edit_review"]["reviewer"],
                "edit_method": item["edit_review"]["method"],
            },
        }
        scanned_assets.append(scanned_asset)
        policy_assets.append([
            relative, item["kind"], sample_rate, channels, measured_bit_depth,
            measured_encoding, measured_container, frames, sample_peak, true_peak,
            clipped_samples, dc_offset, bpm, item["key"], bars, beats_per_bar,
            expected_loop_frames, actual[1] if actual else "0" * 64,
            checksum_ok, rights_ok, audition_ok, native_pass, mono_ratio,
            edit_ok, item["provenance_ref"],
        ])

    # Re-hash every inventoried file and re-check the tree after native analysis.
    # The native decoder reads files independently; this closes the ordinary TOCTOU window.
    changed_during_scan = False
    for relative, path in inventory.items():
        before = actual_hashes.get(relative)
        if before is None:
            continue
        try:
            after = _hash_file(path)
        except (OSError, ReleaseScanError):
            after = None
        if after != before:
            changed_during_scan = True
            _add_finding(findings, "package.file_changed_during_scan",
                         "File changed while release evidence was being collected.", relative)
            checksum_failures += 1
            if relative in asset_paths:
                asset_index = asset_paths.index(relative)
                scanned_assets[asset_index]["checksum_verified"] = False
                policy_assets[asset_index][18] = False
            if relative == manifest_relative:
                _add_finding(findings, "manifest.changed_during_scan",
                             "Release manifest changed while the scanner was running.", relative)
            for role, document_path in manifest["documents"].items():
                if document_path == relative:
                    document_checks[role] = False
                    if role == "license":
                        rights_failures = max(1, rights_failures)
                        provenance_complete = False

    final_inventory, final_total_bytes = _inventory(root)
    late_missing_paths = sorted(set(inventory) - set(final_inventory))
    late_unlisted_paths = sorted(set(final_inventory) - set(inventory))
    for relative in late_missing_paths:
        _add_finding(findings, "package.file_removed_during_scan",
                     "Package file disappeared while the scan was running.", relative)
    for relative in late_unlisted_paths:
        _add_finding(findings, "package.file_added_during_scan",
                     "A new package file appeared while the scan was running.", relative)

    asset_set_records = [
        {"path": item["path"], "size_bytes": actual_hashes[item["path"]][0],
         "sha256": actual_hashes[item["path"]][1]}
        for item in manifest["assets"] if item["path"] in actual_hashes
    ]
    actual_asset_set_digest = asset_set_sha256(asset_set_records)
    reproducibility = manifest["reproducibility"]
    replay_verified, replay_asset_set_digest, replay_manifest_sha256, replay_asset_count, \
        replay_render_instance_id = \
        _verify_replay_directory(
            root, replay_directory, manifest_relative, manifest, actual_hashes,
            actual_asset_set_digest, findings,
        )
    reproducibility_ok = (
        reproducibility["seed"] == manifest["seed"]
        and replay_verified
        and len(asset_set_records) == len(manifest["assets"])
        and replay_asset_count == len(manifest["assets"])
        and not changed_during_scan
        and not late_missing_paths
        and not late_unlisted_paths
    )
    if not reproducibility_ok:
        _add_finding(findings, "pack.reproducibility_unverified",
                     "Independent second-render evidence is missing, inconsistent or unstable.")

    compatibility_ok = all(item["status"] == "passed" for item in manifest["compatibility"])
    if not compatibility_ok:
        _add_finding(findings, "pack.compatibility_failed",
                     "One or more declared DAW/sampler import tests did not pass.")

    missing_count = len(missing_paths) + len(late_missing_paths)
    unlisted_count = len(unlisted_paths) + len(late_unlisted_paths)
    provenance_complete = provenance_complete and len(scanned_assets) == len(manifest["assets"])
    pack_tuple = [
        "ventusample.industry-release-evidence.v1", PROFILE_ID,
        len(manifest["assets"]), len(manifest["assets"]),
        missing_count, unlisted_count, duplicate_names, checksum_failures,
        rights_failures, audition_failures,
        document_checks.get("license", False),
        document_checks.get("readme", False),
        document_checks.get("preview", False),
        reproducibility_ok, compatibility_ok, provenance_complete,
    ]
    policy_profile = [
        PROFILE_ID, profile["sample_rate_hz"], profile["bit_depth"],
        profile["encoding"], profile["container"],
        profile["max_true_peak_estimate_dbtp"], profile["max_dc_offset"],
        profile["minimum_bpm"], profile["maximum_bpm"], True,
    ]

    release_allowed = not findings
    report: dict[str, Any] = {
        "schema": REPORT_SCHEMA,
        "version": REPORT_VERSION,
        "scanned_at": datetime.now(timezone.utc).isoformat(),
        "scanner": {
            "name": "VentuSample Release Scanner",
            "version": REPORT_VERSION,
            "native_analyzer": "ventusample_release_analyze",
            "native_analyzer_schema": "ventusample.native-sample-analysis.v1",
            "execution_mode": "offline_read_only",
        },
        "release": {
            "pack_id": manifest["pack_id"],
            "pack_version": manifest["pack_version"],
            "render_instance_id": manifest["render_instance_id"],
            "replay_render_instance_id": replay_render_instance_id or "unknown",
            "profile_id": PROFILE_ID,
            "seed": manifest["seed"],
            "asset_count": len(manifest["assets"]),
            "assets_scanned": sum(1 for asset in scanned_assets if asset["measured_wav"]),
            "inventory_file_count": len(final_inventory),
            "inventory_bytes": final_total_bytes,
            "asset_set_sha256": actual_asset_set_digest,
            "manifest_sha256": manifest_hash_at_start,
            "replay_asset_set_sha256": replay_asset_set_digest or "0" * 64,
            "replay_manifest_sha256": replay_manifest_sha256 or "0" * 64,
            "replay_assets_scanned": replay_asset_count,
            "replay_verified": replay_verified,
            "replay_verification_mode": "independent_second_render",
            "documents": document_checks,
            "reproducibility_passed": reproducibility_ok,
            "compatibility_passed": compatibility_ok,
        },
        "verdict": "READY" if release_allowed else "BLOCKED",
        "release_allowed": release_allowed,
        "files": file_records,
        "assets": scanned_assets,
        "findings": findings,
        "policy_input": {
            "profile": policy_profile,
            "assets": policy_assets,
            "pack": pack_tuple,
        },
    }
    canonical = json.dumps(report, sort_keys=True, separators=(",", ":"),
                           ensure_ascii=True, allow_nan=False).encode("utf-8")
    report["report_sha256"] = hashlib.sha256(canonical).hexdigest()
    return report


def write_report(report: dict[str, Any], destination: str | Path) -> Path:
    target = Path(destination)
    target.parent.mkdir(parents=True, exist_ok=True)
    temporary_name: str | None = None
    try:
        with tempfile.NamedTemporaryFile(
            mode="w", encoding="utf-8", dir=target.parent,
            prefix=f".{target.name}.", suffix=".tmp", delete=False,
        ) as stream:
            temporary_name = stream.name
            json.dump(report, stream, ensure_ascii=False, sort_keys=True,
                      indent=2, allow_nan=False)
            stream.write("\n")
        os.replace(temporary_name, target)
        return target
    except OSError:
        if temporary_name:
            try:
                os.unlink(temporary_name)
            except OSError:
                pass
        raise


def _blocked_input_report(message: str) -> dict[str, Any]:
    """Produce a durable BLOCKED report even when the manifest cannot be parsed."""
    dummy_asset = [
        "unavailable.wav", "one-shot", 48000, 1, 24, "pcm", "wav", 0,
        -120.0, 6.0, 1, 1.0, 0, "atonal", 0, 0, 0,
        "0" * 64, False, False, False, False, 1.0, False,
        "unknown:unavailable",
    ]
    report: dict[str, Any] = {
        "schema": REPORT_SCHEMA,
        "version": REPORT_VERSION,
        "scanned_at": datetime.now(timezone.utc).isoformat(),
        "scanner": {
            "name": "VentuSample Release Scanner",
            "version": REPORT_VERSION,
            "native_analyzer": "ventusample_release_analyze",
            "native_analyzer_schema": "ventusample.native-sample-analysis.v1",
            "execution_mode": "offline_read_only",
        },
        "release": {
            "pack_id": "unknown",
            "pack_version": "unknown",
            "render_instance_id": "unknown",
            "replay_render_instance_id": "unknown",
            "profile_id": PROFILE_ID,
            "seed": 0,
            "asset_count": 1,
            "assets_scanned": 0,
            "inventory_file_count": 0,
            "inventory_bytes": 0,
            "asset_set_sha256": "0" * 64,
            "manifest_sha256": "0" * 64,
            "replay_asset_set_sha256": "0" * 64,
            "replay_manifest_sha256": "0" * 64,
            "replay_assets_scanned": 0,
            "replay_verified": False,
            "replay_verification_mode": "independent_second_render",
            "documents": {"license": False, "readme": False, "preview": False},
            "reproducibility_passed": False,
            "compatibility_passed": False,
        },
        "verdict": "BLOCKED",
        "release_allowed": False,
        "files": [],
        "assets": [{
            "path": "unavailable.wav",
            "kind": "one-shot",
            "size_bytes": 0,
            "sha256": "0" * 64,
            "checksum_verified": False,
            "measured_wav": {},
            "native_sample_quality": {
                "passed": False, "converged": False, "technical_score": 0,
                "grade": "Rejected", "sample_peak_dbfs": -120.0,
                "true_peak_estimate_dbtp": 6.0, "rms_dbfs": -120.0,
                "dc_offset_linear": 1.0, "clipped_samples": 1,
                "stereo_correlation": None, "mono_fold_down_rms_ratio": 1.0,
                "integrated_lufs": None, "issues": [],
            },
            "musical_metadata": {
                "bpm": None, "key": "atonal", "bars": 0,
                "beats_per_bar": 0, "expected_loop_frames": 0,
                "loop_grid_passed": False,
            },
            "attestations": {
                "rights_cleared": False, "license_ref": None,
                "provenance_ref": "unknown:unavailable",
                "human_audition_passed": False, "audition_reviewer": None,
                "audition_reviewed_at": None, "edit_integrity_passed": False,
                "edit_reviewer": None, "edit_method": "unavailable",
            },
        }],
        "findings": [{
            "code": "scan.input_invalid",
            "severity": "error",
            "message": message,
        }],
        "policy_input": {
            "profile": [PROFILE_ID, 48000, 24, "pcm", "wav", -1.0, 0.005, 20, 400, True],
            "assets": [dummy_asset],
            "pack": [
                "ventusample.industry-release-evidence.v1", PROFILE_ID,
                1, 1, 1, 0, 0, 1, 1, 1, False, False, False, False, False, False,
            ],
        },
    }
    canonical = json.dumps(report, sort_keys=True, separators=(",", ":"),
                           ensure_ascii=True, allow_nan=False).encode("utf-8")
    report["report_sha256"] = hashlib.sha256(canonical).hexdigest()
    return report


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pack_directory", type=Path)
    parser.add_argument("--analyzer", type=Path,
                        default=Path(os.environ.get("VENTU_RELEASE_ANALYZER", "")))
    parser.add_argument("--manifest", default="ventusample-release.json")
    parser.add_argument("--replay-directory", type=Path,
                        help="separate directory produced by an independent second render")
    parser.add_argument("--report", type=Path)
    args = parser.parse_args(argv)
    if not str(args.analyzer):
        parser.error("--analyzer or VENTU_RELEASE_ANALYZER is required")
    report_path = args.report or (
        args.pack_directory.resolve().parent /
        f"{args.pack_directory.name}.vra26-report.json"
    )
    try:
        report = scan_release(
            args.pack_directory, args.analyzer, args.manifest, args.replay_directory
        )
        pack_root = args.pack_directory.resolve(strict=True)
        try:
            report_path.resolve().relative_to(pack_root)
        except ValueError:
            pass
        else:
            raise ReleaseScanError("release report must be written outside the input package")
        if args.replay_directory is not None:
            replay_root = args.replay_directory.resolve(strict=True)
            try:
                report_path.resolve().relative_to(replay_root)
            except ValueError:
                pass
            else:
                raise ReleaseScanError("release report must be written outside the replay package")
        write_report(report, report_path)
    except (ReleaseScanError, OSError, TypeError, KeyError, OverflowError) as error:
        try:
            pack_root = args.pack_directory.resolve(strict=True)
            report_path.resolve().relative_to(pack_root)
        except (OSError, ValueError):
            pass
        else:
            print("ventusample-release-scan: release report must be written outside the input package",
                  file=sys.stderr)
            return 2
        if args.replay_directory is not None:
            try:
                replay_root = args.replay_directory.resolve(strict=True)
                report_path.resolve().relative_to(replay_root)
            except (OSError, ValueError):
                pass
            else:
                print("ventusample-release-scan: release report must be written outside the replay package",
                      file=sys.stderr)
                return 2
        try:
            blocked = _blocked_input_report(str(error))
            write_report(blocked, report_path)
        except OSError as write_error:
            print(f"ventusample-release-scan: {error}; report write failed: {write_error}",
                  file=sys.stderr)
            return 2
        print(json.dumps({
            "verdict": "BLOCKED",
            "release_allowed": False,
            "report": str(report_path),
            "report_sha256": blocked["report_sha256"],
            "findings": 1,
        }, ensure_ascii=False, indent=2))
        return 3
    print(json.dumps({
        "verdict": report["verdict"],
        "release_allowed": report["release_allowed"],
        "report": str(report_path),
        "report_sha256": report["report_sha256"],
        "findings": len(report["findings"]),
    }, ensure_ascii=False, indent=2))
    return 0 if report["release_allowed"] else 3


if __name__ == "__main__":
    raise SystemExit(main())

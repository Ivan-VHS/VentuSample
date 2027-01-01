#!/usr/bin/env python3
"""Validate the versioned VentuSample music-style atlas using only the stdlib."""
from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_CATALOG = ROOT / "vocabulary" / "music_style_atlas.v1.json"
EXPECTED_NATIVE = {
    "boom_bap", "east_coast", "harlem_dip_trap", "g_unit", "modern_trap",
    "atlanta_trap", "uk_drill", "uk_grime", "memphis", "jazz_rap",
    "g_funk", "boom_trap", "cripple_trill", "billionaire_golden_era",
}
MBID = re.compile(r"^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$")


def validate(path: Path) -> list[str]:
    errors: list[str] = []
    try:
        catalog = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        return [f"Cannot read JSON catalogue: {exc}"]

    if catalog.get("schema") != "ventusample.music-style-atlas.v1":
        errors.append("schema must be ventusample.music-style-atlas.v1")
    if catalog.get("hierarchy") != ["family", "genre", "style"]:
        errors.append("hierarchy must be exactly family → genre → style")
    entries = catalog.get("entries")
    if not isinstance(entries, list):
        return errors + ["entries must be an array"]
    if catalog.get("entry_count") != len(entries):
        errors.append("entry_count does not match entries length")
    imported_expected = catalog.get("source_catalog", {}).get("imported_entries")
    imported_actual = sum(isinstance(e, dict) and e.get("source") == "musicbrainz" for e in entries)
    if imported_actual != imported_expected:
        errors.append("MusicBrainz imported_entries does not match actual source rows")
    if imported_actual < 2200:
        errors.append("catalogue snapshot is unexpectedly incomplete (< 2200 MusicBrainz entries)")

    seen_ids: set[str] = set()
    seen_source_ids: set[tuple[str, str]] = set()
    native_ids: set[str] = set()
    statuses: Counter[str] = Counter()
    for index, entry in enumerate(entries):
        prefix = f"entries[{index}]"
        if not isinstance(entry, dict):
            errors.append(f"{prefix} must be an object")
            continue
        for field in ("id", "family", "genre", "style", "source_name", "source", "source_id",
                      "generation_support", "native_profile_id", "classification_status"):
            if not isinstance(entry.get(field), str) or not entry[field].strip():
                errors.append(f"{prefix}.{field} must be a non-empty string")
        if not all(isinstance(entry.get(k), str) for k in ("family", "genre", "style")):
            continue
        if not entry["family"].strip() or not entry["genre"].strip() or not entry["style"].strip():
            errors.append(f"{prefix} has an empty hierarchy cell")
        entry_id = entry.get("id")
        if entry_id in seen_ids:
            errors.append(f"duplicate id: {entry_id}")
        seen_ids.add(entry_id)
        source_key = (str(entry.get("source")), str(entry.get("source_id")))
        if source_key in seen_source_ids:
            errors.append(f"duplicate source identity: {source_key}")
        seen_source_ids.add(source_key)
        statuses[entry.get("classification_status", "")] += 1

        source = entry.get("source")
        support = entry.get("generation_support")
        native_id = entry.get("native_profile_id")
        if source == "musicbrainz":
            if not MBID.fullmatch(str(entry.get("source_id", ""))):
                errors.append(f"{prefix}.source_id is not a canonical MusicBrainz UUID")
            if entry_id != f"mb:{entry.get('source_id')}":
                errors.append(f"{prefix}.id must be mb:<source_id>")
            if entry.get("source_url") != f"https://musicbrainz.org/genre/{entry.get('source_id')}":
                errors.append(f"{prefix}.source_url does not match source_id")
        elif source == "ventusample-native":
            if entry_id != f"ventusample:{entry.get('native_profile_id')}":
                errors.append(f"{prefix}.id must be ventusample:<native_profile_id>")
            if support != "native_profile":
                errors.append(f"{prefix} native entry must be native_profile")
        else:
            errors.append(f"{prefix}.source is not recognized")

        if support == "catalog_only" and native_id != "none":
            errors.append(f"{prefix} catalog_only rows must use native_profile_id=none")
        elif support == "native_profile":
            if not isinstance(native_id, str) or native_id == "none":
                errors.append(f"{prefix} native_profile rows require native_profile_id")
            elif native_id in native_ids:
                errors.append(f"duplicate native profile mapping: {native_id}")
            else:
                native_ids.add(native_id)
        else:
            errors.append(f"{prefix}.generation_support is not recognized")

        if entry.get("classification_status") not in {
            "classified_by_rule", "provisional", "review_required", "native_profile_curated"
        }:
            errors.append(f"{prefix}.classification_status is not recognized")
        if not isinstance(entry.get("aliases"), list) or not all(
            isinstance(alias, str) and alias.strip() for alias in entry.get("aliases", [])
        ):
            errors.append(f"{prefix}.aliases must be an array of non-empty strings")
        if source == "ventusample-native" and entry.get("classification_status") != "native_profile_curated":
            errors.append(f"{prefix} custom native rows must be curated")

    if native_ids != EXPECTED_NATIVE:
        errors.append(
            "native profile set mismatch: missing="
            + ",".join(sorted(EXPECTED_NATIVE - native_ids))
            + "; unexpected="
            + ",".join(sorted(native_ids - EXPECTED_NATIVE))
        )
    if catalog.get("native_profiles", {}).get("total") != len(native_ids):
        errors.append("native_profiles.total does not match native profile rows")

    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="validate the catalogue and exit")
    parser.add_argument("--catalog", type=Path, default=DEFAULT_CATALOG)
    args = parser.parse_args()
    errors = validate(args.catalog)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    data = json.loads(args.catalog.read_text(encoding="utf-8"))
    print(
        f"VentuSample Music Style Atlas: PASS — {data['entry_count']} rows; "
        f"{data['source_catalog']['imported_entries']} MusicBrainz terms; "
        f"{data['native_profiles']['total']} native renderer profiles."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

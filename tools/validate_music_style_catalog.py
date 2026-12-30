#!/usr/bin/env python3
"""Validate VentuSample's versioned, three-level music style catalogue."""

from __future__ import annotations

import json
import sys
import unicodedata
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
CATALOG_PATH = ROOT / "catalog" / "music-style-catalog.v1.json"
EXPECTED_SCHEMA = "ventusample.music-style-catalog.v1"
EXPECTED_SOURCE_COUNT = 757
EXPECTED_MUSICBRAINZ_COUNT = 2233
EXPECTED_BROWSER_ROWS = 2493
EXPECTED_RENDERER_STYLES = [
    "BoomBap",
    "EastCoast",
    "HarlemDipTrap",
    "GUnit",
    "ModernTrap",
    "AtlantaTrap",
    "UKDrill",
    "UKGrime",
    "Memphis",
    "JazzRap",
    "Gfunk",
    "BoomTrap",
    "CrippleTrill",
    "BillionaireGoldenEra",
]


def normalize_label(value: str) -> str:
    """Return a comparison key without changing the stored display label."""
    return " ".join(unicodedata.normalize("NFKC", value).casefold().split())


def validate_catalog(catalog: dict[str, Any]) -> tuple[list[str], dict[str, int]]:
    errors: list[str] = []
    metrics = {"families": 0, "genres": 0, "styles": 0, "source_labels": 0, "native_profiles": 0, "musicbrainz_genres": 0, "browser_rows": 0}

    if catalog.get("schema") != EXPECTED_SCHEMA:
        errors.append(f"schema must be {EXPECTED_SCHEMA!r}")
    if catalog.get("table_columns") != ["family", "genre", "style"]:
        errors.append("table_columns must be exactly ['family', 'genre', 'style']")

    snapshot = catalog.get("snapshot")
    if not isinstance(snapshot, dict):
        errors.append("snapshot must be an object")
        snapshot = {}
    if snapshot.get("source_style_count") != EXPECTED_SOURCE_COUNT:
        errors.append(f"source_style_count must be {EXPECTED_SOURCE_COUNT}")
    if snapshot.get("dataset_license") != "CC0-1.0":
        errors.append("the imported Discogs-derived data must retain its CC0-1.0 licence marker")
    musicbrainz_source = snapshot.get("musicbrainz_source")
    if not isinstance(musicbrainz_source, dict):
        errors.append("snapshot.musicbrainz_source must identify the MusicBrainz source snapshot")
    else:
        if musicbrainz_source.get("reported_genre_count") != EXPECTED_MUSICBRAINZ_COUNT:
            errors.append(f"MusicBrainz must report {EXPECTED_MUSICBRAINZ_COUNT} genres")
        if musicbrainz_source.get("imported_genre_count") != EXPECTED_MUSICBRAINZ_COUNT:
            errors.append(f"MusicBrainz import must retain {EXPECTED_MUSICBRAINZ_COUNT} genres")
        if musicbrainz_source.get("dataset_license") != "CC0-1.0":
            errors.append("MusicBrainz genre snapshot must retain its CC0-1.0 licence marker")
        pagination = musicbrainz_source.get("pagination", {})
        if not isinstance(pagination, dict):
            errors.append("MusicBrainz pagination metadata must be an object")
        else:
            offsets = pagination.get("offsets", [])
            if pagination.get("limit") != 100 or pagination.get("page_count") != 23:
                errors.append("MusicBrainz pagination metadata must describe 23 pages of 100")
            if offsets != list(range(0, EXPECTED_MUSICBRAINZ_COUNT, 100)):
                errors.append("MusicBrainz pagination offsets do not cover the full snapshot")

    families = catalog.get("families")
    genres = catalog.get("genres")
    styles = catalog.get("styles")
    native_profiles = catalog.get("native_profiles")
    musicbrainz_genres = catalog.get("musicbrainz_genres")
    for key, value in (("families", families), ("genres", genres), ("styles", styles), ("native_profiles", native_profiles), ("musicbrainz_genres", musicbrainz_genres)):
        if not isinstance(value, list):
            errors.append(f"{key} must be an array")
    if not all(isinstance(value, list) for value in (families, genres, styles, native_profiles, musicbrainz_genres)):
        return errors, metrics

    metrics.update(
        families=len(families),
        genres=len(genres),
        styles=len(styles),
        native_profiles=len(native_profiles),
        musicbrainz_genres=len(musicbrainz_genres),
    )

    def index_records(records: list[Any], collection: str) -> dict[str, dict[str, Any]]:
        indexed: dict[str, dict[str, Any]] = {}
        for position, item in enumerate(records):
            if not isinstance(item, dict):
                errors.append(f"{collection}[{position}] must be an object")
                continue
            item_id = item.get("id")
            if not isinstance(item_id, str) or not item_id:
                errors.append(f"{collection}[{position}] must have a non-empty id")
                continue
            if item_id in indexed:
                errors.append(f"{collection} contains duplicate id {item_id!r}")
            else:
                indexed[item_id] = item
        return indexed

    family_by_id = index_records(families, "families")
    genre_by_id = index_records(genres, "genres")
    style_by_id = index_records(styles, "styles")

    if len(family_by_id) < 15:
        errors.append("at least 15 primary family entries are required")
    if len(genre_by_id) == 0:
        errors.append("at least one genre grouping is required")

    for genre_id, genre in genre_by_id.items():
        family_id = genre.get("family_id")
        if family_id not in family_by_id:
            errors.append(f"genre {genre_id!r} references missing family {family_id!r}")

    normalized_labels: dict[str, str] = {}
    source_indices: list[int] = []
    source_labels: list[str] = []
    native_style_ids: dict[str, str] = {}

    for style_id, style in style_by_id.items():
        label = style.get("label")
        if not isinstance(label, str) or not label.strip():
            errors.append(f"style {style_id!r} must have a non-empty label")
        else:
            normalized = normalize_label(label)
            previous = normalized_labels.get(normalized)
            if previous is not None:
                errors.append(f"styles {previous!r} and {style_id!r} have duplicate canonical labels")
            else:
                normalized_labels[normalized] = style_id

        genre_id = style.get("genre_id")
        if genre_id not in genre_by_id:
            errors.append(f"style {style_id!r} references missing genre {genre_id!r}")

        related_family_ids = style.get("related_family_ids", [])
        if not isinstance(related_family_ids, list):
            errors.append(f"style {style_id!r} related_family_ids must be an array")
        else:
            if len(set(related_family_ids)) != len(related_family_ids):
                errors.append(f"style {style_id!r} has duplicate related family links")
            primary_family = genre_by_id.get(genre_id, {}).get("family_id")
            for family_id in related_family_ids:
                if family_id not in family_by_id:
                    errors.append(f"style {style_id!r} references missing related family {family_id!r}")
                if family_id == primary_family:
                    errors.append(f"style {style_id!r} repeats its primary family in related_family_ids")

        aliases = style.get("aliases", [])
        if not isinstance(aliases, list) or any(not isinstance(alias, str) or not alias.strip() for alias in aliases):
            errors.append(f"style {style_id!r} aliases must be non-empty strings")

        support = style.get("generation_support")
        renderer_id = style.get("native_renderer_style_id")
        if support == "native_pattern":
            if not isinstance(renderer_id, str) or not renderer_id:
                errors.append(f"native style {style_id!r} must name its renderer style id")
            elif renderer_id in native_style_ids:
                errors.append(f"renderer style {renderer_id!r} is mapped more than once")
            else:
                native_style_ids[renderer_id] = style_id
        elif support == "catalog_only":
            if renderer_id is not None:
                errors.append(f"catalog-only style {style_id!r} must not claim a native renderer id")
        else:
            errors.append(f"style {style_id!r} has unsupported generation_support {support!r}")

        classification = style.get("classification")
        if not isinstance(classification, dict) or classification.get("confidence") not in {"high", "medium", "low"}:
            errors.append(f"style {style_id!r} must carry a classification confidence")

        source = style.get("source")
        if not isinstance(source, dict):
            errors.append(f"style {style_id!r} must carry source provenance")
            continue
        origin = source.get("origin")
        indices = source.get("source_indices")
        labels = source.get("source_labels")
        if not isinstance(indices, list) or not isinstance(labels, list):
            errors.append(f"style {style_id!r} source_indices and source_labels must be arrays")
            continue
        if len(indices) != len(labels):
            errors.append(f"style {style_id!r} source index/label counts differ")
        if origin == "discogs-data-dump":
            if source.get("license") != "CC0-1.0":
                errors.append(f"Discogs style {style_id!r} is missing its CC0-1.0 marker")
            if not labels:
                errors.append(f"Discogs style {style_id!r} lost its original source label")
            if label not in labels and label not in aliases:
                errors.append(f"Discogs style {style_id!r} does not retain its canonical source label")
            for index in indices:
                if not isinstance(index, int) or isinstance(index, bool):
                    errors.append(f"style {style_id!r} has a non-integer source index")
                else:
                    source_indices.append(index)
            for original_label in labels:
                if not isinstance(original_label, str) or not original_label:
                    errors.append(f"style {style_id!r} has an empty source label")
                else:
                    source_labels.append(original_label)
        elif origin == "ventusample-native-profile":
            if indices or labels:
                errors.append(f"Ventu-native style {style_id!r} must not fabricate external source indices")
        else:
            errors.append(f"style {style_id!r} has unknown source origin {origin!r}")

    if len(source_labels) != EXPECTED_SOURCE_COUNT:
        errors.append(f"expected {EXPECTED_SOURCE_COUNT} retained source labels, found {len(source_labels)}")
    metrics["source_labels"] = len(source_labels)
    if sorted(source_indices) != list(range(EXPECTED_SOURCE_COUNT)):
        errors.append("Discogs source indices must cover every source row exactly once")
    if len(source_labels) != len(set(source_labels)):
        errors.append("an exact upstream source label was imported more than once")

    browser_match_keys = set(normalized_labels)
    for style in styles:
        aliases = style.get("aliases", [])
        if isinstance(aliases, list):
            browser_match_keys.update(
                normalize_label(alias) for alias in aliases
                if isinstance(alias, str) and alias.strip()
            )

    browser_additions = 0
    musicbrainz_ids: set[str] = set()
    musicbrainz_names: set[str] = set()
    for position, genre in enumerate(musicbrainz_genres):
        if not isinstance(genre, dict):
            errors.append(f"musicbrainz_genres[{position}] must be an object")
            continue
        genre_id = genre.get("id")
        name = genre.get("name")
        genre_parent_id = genre.get("genre_id")
        if not isinstance(genre_id, str) or not genre_id:
            errors.append(f"musicbrainz_genres[{position}] must have a stable source id")
        elif genre_id in musicbrainz_ids:
            errors.append(f"duplicate MusicBrainz genre id {genre_id!r}")
        else:
            musicbrainz_ids.add(genre_id)
        if not isinstance(name, str) or not name.strip():
            errors.append(f"musicbrainz_genres[{position}] must have an exact display name")
        else:
            normalized_name = normalize_label(name)
            if normalized_name in musicbrainz_names:
                errors.append(f"duplicate normalized MusicBrainz genre name {name!r}")
            musicbrainz_names.add(normalized_name)
            if normalized_name not in browser_match_keys:
                browser_additions += 1
                browser_match_keys.add(normalized_name)
        if genre_parent_id not in genre_by_id:
            errors.append(f"MusicBrainz genre {name!r} references missing genre group {genre_parent_id!r}")
        if genre.get("classification_confidence") not in {"high", "medium", "low"}:
            errors.append(f"MusicBrainz genre {name!r} is missing classification confidence")
        if not isinstance(genre.get("classification_method"), str) or not genre.get("classification_method"):
            errors.append(f"MusicBrainz genre {name!r} is missing classification method")
        if genre.get("entry_kind") not in {"musical_style", "musical_descriptor", "non_musical_adjacent"}:
            errors.append(f"MusicBrainz genre {name!r} has an unsupported entry kind")

    if len(musicbrainz_ids) != EXPECTED_MUSICBRAINZ_COUNT:
        errors.append(f"expected {EXPECTED_MUSICBRAINZ_COUNT} MusicBrainz IDs, found {len(musicbrainz_ids)}")
    metrics["musicbrainz_genres"] = len(musicbrainz_ids)
    metrics["browser_rows"] = len(style_by_id) + browser_additions
    if metrics["browser_rows"] != EXPECTED_BROWSER_ROWS:
        errors.append(
            f"expected {EXPECTED_BROWSER_ROWS} normalized browser rows, "
            f"found {metrics['browser_rows']}"
        )

    expected_renderer_ids = set(EXPECTED_RENDERER_STYLES)
    if set(native_style_ids) != expected_renderer_ids:
        missing = sorted(expected_renderer_ids - set(native_style_ids))
        extra = sorted(set(native_style_ids) - expected_renderer_ids)
        errors.append(f"native renderer profile parity failed (missing={missing}, extra={extra})")

    native_profile_ids: set[str] = set()
    mapped_style_ids: set[str] = set()
    mapped_renderer_ids: set[str] = set()
    for position, profile in enumerate(native_profiles):
        if not isinstance(profile, dict):
            errors.append(f"native_profiles[{position}] must be an object")
            continue
        profile_id = profile.get("id")
        style_id = profile.get("style_id")
        renderer_id = profile.get("renderer_style_id")
        if not isinstance(profile_id, str) or not profile_id:
            errors.append(f"native_profiles[{position}] must have an id")
        elif profile_id in native_profile_ids:
            errors.append(f"duplicate native profile id {profile_id!r}")
        else:
            native_profile_ids.add(profile_id)
        if style_id not in style_by_id:
            errors.append(f"native profile {profile_id!r} references missing style {style_id!r}")
            continue
        if style_id in mapped_style_ids:
            errors.append(f"native style {style_id!r} is mapped by more than one profile")
        mapped_style_ids.add(style_id)
        style = style_by_id[style_id]
        if style.get("generation_support") != "native_pattern":
            errors.append(f"native profile {profile_id!r} points to a catalog-only style")
        if style.get("native_renderer_style_id") != renderer_id:
            errors.append(f"native profile {profile_id!r} disagrees with its style renderer id")
        if renderer_id in mapped_renderer_ids:
            errors.append(f"renderer id {renderer_id!r} appears in more than one native profile")
        mapped_renderer_ids.add(renderer_id)

    if mapped_renderer_ids != expected_renderer_ids:
        errors.append("native profile table does not cover the current renderer enum exactly")
    if mapped_style_ids != set(native_style_ids.values()):
        errors.append("native profile table and native style rows are not one-to-one")

    return errors, metrics


def main() -> int:
    try:
        catalog = json.loads(CATALOG_PATH.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"INVALID: cannot load catalogue: {exc}", file=sys.stderr)
        return 1

    errors, metrics = validate_catalog(catalog)
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1

    print(
        "VALID: "
        f"{metrics['styles']} style rows, "
        f"{metrics['source_labels']} retained upstream labels, "
        f"{metrics['families']} families, "
        f"{metrics['genres']} genres, "
        f"{metrics['native_profiles']} native renderer profiles, "
        f"{metrics['musicbrainz_genres']} MusicBrainz genre records, "
        f"{metrics['browser_rows']} deduplicated browser rows"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

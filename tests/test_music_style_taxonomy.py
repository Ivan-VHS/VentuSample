from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from sync_music_style_taxonomy import GENERATOR_PROFILES, build_catalog, classify_style


class MusicStyleTaxonomyTests(unittest.TestCase):
    def test_catalog_preserves_three_named_axes(self) -> None:
        catalog = build_catalog(["boom bap", "acid house", "Carnatic classical"])
        self.assertEqual(catalog["columns"], ["family", "genre", "style"])
        self.assertEqual(catalog["entry_count"], len(catalog["entries"]))
        self.assertTrue(all(row["family"] and row["genre"] and row["style"] for row in catalog["entries"]))

    def test_major_music_families_are_mapped(self) -> None:
        self.assertEqual(classify_style("boom bap")[0], "Hip-Hop & Rap")
        self.assertEqual(classify_style("deep house")[0], "Electronic & Dance")
        self.assertEqual(classify_style("baroque")[0], "Classical & Art Music")
        self.assertEqual(classify_style("cumbia villera")[0], "Latin & Caribbean")

    def test_known_parent_genres_are_normalized_without_losing_style_name(self) -> None:
        family, genre, confidence = classify_style("acid house")
        self.assertEqual(family, "Electronic & Dance")
        self.assertEqual(genre, "House")
        self.assertEqual(confidence, "high")

    def test_local_renderer_profiles_are_never_lost(self) -> None:
        catalog = build_catalog(["boom bap"])
        ids = {entry.get("generator_profile_id") for entry in catalog["entries"]}
        self.assertEqual(len(GENERATOR_PROFILES), catalog["generator_profile_count"])
        self.assertTrue({profile[0] for profile in GENERATOR_PROFILES}.issubset(ids))

    def test_unique_ids_and_sources(self) -> None:
        catalog = build_catalog(["boom bap", "boom bap", "ambient"])
        entries = catalog["entries"]
        identifiers = [entry["id"] for entry in entries]
        self.assertEqual(len(identifiers), len(set(identifiers)))
        self.assertEqual(catalog["source_snapshot_count"], 2)
        self.assertTrue(all(entry["source"] in {"musicbrainz", "ventusample_local"} for entry in entries))

    def test_checked_in_snapshot_has_thousands_of_styles(self) -> None:
        path = ROOT / "data" / "music-style-taxonomy.v1.json"
        data = json.loads(path.read_text(encoding="utf-8"))
        self.assertGreaterEqual(data["source_snapshot_count"], 2000)
        self.assertEqual(data["entry_count"], len(data["entries"]))
        self.assertEqual(data["columns"], ["family", "genre", "style"])
        self.assertEqual(data["generator_profile_count"], 14)


if __name__ == "__main__":
    unittest.main()

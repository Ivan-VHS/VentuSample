from __future__ import annotations

import copy
import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from tools.validate_music_style_catalog import CATALOG_PATH, validate_catalog  # noqa: E402


class MusicStyleCatalogTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.catalog = json.loads(CATALOG_PATH.read_text(encoding="utf-8"))

    def test_catalog_has_a_three_column_hierarchy(self) -> None:
        errors, metrics = validate_catalog(self.catalog)
        self.assertEqual(errors, [])
        self.assertEqual(metrics["families"], 16)
        self.assertGreaterEqual(metrics["genres"], 60)
        self.assertEqual(metrics["source_labels"], 757)
        self.assertEqual(metrics["native_profiles"], 14)
        self.assertEqual(metrics["browser_rows"], 2493)

    def test_musicbrainz_snapshot_contains_all_source_genres(self) -> None:
        errors, metrics = validate_catalog(self.catalog)
        self.assertEqual(errors, [])
        self.assertEqual(metrics["musicbrainz_genres"], 2233)
        genres = self.catalog["musicbrainz_genres"]
        self.assertEqual(len({item["id"] for item in genres}), 2233)
        self.assertEqual(len({item["name"].casefold() for item in genres}), 2233)
        known_genres = {item["id"] for item in self.catalog["genres"]}
        self.assertTrue(all(item["genre_id"] in known_genres for item in genres))

    def test_browser_merges_both_sources_without_duplicate_rows(self) -> None:
        errors, metrics = validate_catalog(self.catalog)
        self.assertEqual(errors, [])
        self.assertEqual(metrics["styles"], 768)
        self.assertEqual(metrics["musicbrainz_genres"], 2233)
        self.assertEqual(metrics["browser_rows"], 2493)

    def test_missing_musicbrainz_term_is_rejected(self) -> None:
        broken = copy.deepcopy(self.catalog)
        broken["musicbrainz_genres"].pop()
        errors, _ = validate_catalog(broken)
        self.assertTrue(any("expected 2233 MusicBrainz IDs" in error for error in errors))

    def test_all_existing_renderer_styles_are_mapped(self) -> None:
        errors, _ = validate_catalog(self.catalog)
        self.assertEqual(errors, [])
        native_ids = {profile["renderer_style_id"] for profile in self.catalog["native_profiles"]}
        self.assertEqual(
            native_ids,
            {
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
            },
        )

    def test_duplicate_style_ids_are_rejected(self) -> None:
        broken = copy.deepcopy(self.catalog)
        broken["styles"].append(copy.deepcopy(broken["styles"][0]))
        errors, _ = validate_catalog(broken)
        self.assertTrue(any("duplicate id" in error for error in errors))

    def test_missing_genre_parent_is_rejected(self) -> None:
        broken = copy.deepcopy(self.catalog)
        broken["styles"][0]["genre_id"] = "genre_that_does_not_exist"
        errors, _ = validate_catalog(broken)
        self.assertTrue(any("references missing genre" in error for error in errors))

    def test_catalog_only_style_cannot_claim_native_renderer(self) -> None:
        broken = copy.deepcopy(self.catalog)
        catalog_only = next(style for style in broken["styles"] if style["generation_support"] == "catalog_only")
        catalog_only["native_renderer_style_id"] = "PretendNativeStyle"
        errors, _ = validate_catalog(broken)
        self.assertTrue(any("must not claim a native renderer id" in error for error in errors))

    def test_missing_source_row_is_rejected(self) -> None:
        broken = copy.deepcopy(self.catalog)
        discogs_style = next(style for style in broken["styles"] if style["source"]["origin"] == "discogs-data-dump")
        discogs_style["source"]["source_indices"].pop()
        errors, _ = validate_catalog(broken)
        self.assertTrue(any("source index/label counts differ" in error for error in errors))

    def test_source_label_case_variant_is_preserved_as_alias(self) -> None:
        style = next(style for style in self.catalog["styles"] if style["label"] == "Crossover Thrash")
        self.assertIn("Crossover thrash", style["aliases"])
        self.assertIn("Crossover thrash", style["source"]["source_labels"])


if __name__ == "__main__":
    unittest.main()

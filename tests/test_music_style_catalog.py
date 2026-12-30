#!/usr/bin/env python3
import csv,json,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CATALOG=ROOT/"vocabulary"/"music_style_catalog.v1.json"
CSV_PATH=ROOT/"data"/"music_style_catalog.v1.csv"
class CatalogTests(unittest.TestCase):
 @classmethod
 def setUpClass(cls):
  cls.c=json.loads(CATALOG.read_text(encoding="utf-8"));cls.s=cls.c["styles"];cls.ids={x["id"]:x for x in cls.s};cls.f={x["id"]:x for x in cls.c["families"]};cls.d={x["id"]:x for x in cls.c["directions"]}
 def test_three_columns_and_directions(self):
  self.assertEqual(self.c["schema"],"ventusample.music-style-catalog.v1");self.assertEqual([x["level"] for x in self.c["hierarchy"]["levels"]],[1,2,3]);self.assertEqual(len(self.d),9)
 def test_ids_and_relation_integrity(self):
  self.assertEqual(len(self.ids),len(self.s));self.assertEqual(len(self.f),len(self.c["families"]))
  for x in self.s:
   self.assertIn(x["direction_id"],self.d);self.assertIn(x["family_id"],self.f);self.assertEqual(self.f[x["family_id"]]["direction_id"],x["direction_id"])
   for field in ("broader_style_ids","narrower_style_ids","fusion_of_style_ids","fusion_genre_ids","influenced_by_style_ids","influenced_style_ids"):
    for ref in x[field]:self.assertIn(ref,self.ids,(x["id"],field,ref))
 def test_musicbrainz_source_completeness(self):
  c=self.c["counts"];v=[x for x in self.s if any(z.startswith("musicbrainz:") for z in x["source_ids"])]
  self.assertEqual((c["musicbrainz_source_records"],c["musicbrainz_musical_styles"],c["musicbrainz_non_musical_excluded"]),(2212,2186,26));self.assertEqual(len(v),2186)
 def test_provenance_present(self):
  sources={x["id"] for x in self.c["sources"]}
  for x in self.s:
   self.assertTrue(x["source_ids"]);self.assertIn(x["classification_method"],{"musicbrainz_broader_relation","editorial_browse_family","lexical_inference","ventusample_renderer_profile","ventusample_curated_blend"})
   for ref in x["source_ids"]:self.assertIn(ref.split(":",1)[0],sources)
 def test_fourteen_real_renderer_profiles(self):
  ps=self.c["renderer_profiles"];self.assertEqual(len(ps),14);self.assertEqual(len({x["id"] for x in ps}),14)
  for p in ps:self.assertEqual(p["status"],"implemented");self.assertIn(p["style_id"],self.ids);self.assertIn(p["id"],self.ids[p["style_id"]]["render_profile_ids"])
 def test_twenty_four_mix_presets(self):
  ps=self.c["workstation_presets"];self.assertEqual(len(ps),24)
  for p in ps:self.assertEqual(p["kind"],"mix_and_mastering_preset");self.assertIn(p["direction_id"],self.d);[self.assertIn(v,self.ids) for v in p["mapped_style_ids"]]
 def test_csv_has_three_columns(self):
  with CSV_PATH.open(encoding="utf-8",newline="") as stream:rows=list(csv.reader(stream))
  self.assertEqual(rows[0],["Direction","Family","Style"]);self.assertEqual(len(rows)-1,len(self.s));self.assertEqual(sorted(x[2] for x in rows[1:]),sorted(x["name"] for x in self.s))
 def test_aggregate_counts(self):
  c=self.c["counts"];self.assertEqual(c["total_styles"],len(self.s));self.assertEqual(c["total_families"],len(self.f));self.assertEqual(c["ventusample_renderer_profiles"],len(self.c["renderer_profiles"]));self.assertEqual(c["workstation_presets"],len(self.c["workstation_presets"]))
  for d,n in c["styles_by_direction"].items():self.assertEqual(n,sum(x["direction_id"]==d for x in self.s))
if __name__=="__main__":unittest.main(verbosity=2)

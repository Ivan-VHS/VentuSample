import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
STANDARD_PATH = ROOT / "distribution" / "industry-delivery-standard-2026.v1.json"
SCHEMA_PATH = ROOT / "schemas" / "industry-delivery-standard-2026.v1.schema.json"


class IndustryDeliveryStandard2026Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.standard = json.loads(STANDARD_PATH.read_text(encoding="utf-8"))
        cls.schema = json.loads(SCHEMA_PATH.read_text(encoding="utf-8"))

    def test_contract_identity_and_schema_are_versioned(self):
        self.assertEqual(self.standard["schema"], "ventusample.industry-delivery-standard.v1")
        self.assertEqual(self.standard["version"], 1)
        self.assertEqual(self.standard["standard_year"], 2026)
        self.assertEqual(self.schema["$schema"], "https://json-schema.org/draft/2020-12/schema")

    def test_default_sample_delivery_is_pcm24_wav_at_48khz(self):
        delivery = self.standard["global_delivery"]
        self.assertEqual(delivery["container"], "WAV")
        self.assertEqual(delivery["encoding"], "integer_pcm")
        self.assertEqual(delivery["bit_depth"], 24)
        self.assertEqual(delivery["preferred_sample_rate_hz"], 48000)
        self.assertIn(44100, delivery["accepted_sample_rates_hz"])
        self.assertIn(48000, delivery["accepted_sample_rates_hz"])
        self.assertEqual(delivery["accepted_channels"], [1, 2])

    def test_sample_assets_do_not_receive_broadcast_loudness_target(self):
        loudness = self.standard["global_delivery"]["loudness"]
        self.assertIsNone(loudness["target_lufs"])
        self.assertEqual(loudness["mode"], "preserve_source_dynamics")
        broadcast = self.standard["profiles"]["broadcast_programme"]["loudness"]
        self.assertEqual(broadcast["standard"], "EBU R 128")
        self.assertEqual(broadcast["integrated_target_lufs"], -23.0)
        self.assertEqual(broadcast["maximum_true_peak_dbtp"], -1.0)

    def test_true_peak_requires_qualified_measurement(self):
        true_peak = self.standard["global_delivery"]["true_peak"]
        self.assertLessEqual(true_peak["maximum_dbtp"], -1.0)
        self.assertGreaterEqual(true_peak["minimum_oversampling_factor"], 4)
        self.assertTrue(true_peak["evidence_required"])

    def test_release_requires_rights_and_file_identity_evidence(self):
        manifest = self.standard["manifest"]
        self.assertTrue(manifest["sha256_must_match_file_bytes"])
        self.assertTrue(manifest["paths_must_be_relative_and_contained"])
        self.assertTrue(manifest["rights_must_allow_redistribution"])
        self.assertTrue(manifest["rights_must_allow_derivatives"])
        self.assertEqual(
            manifest["rights_release_statuses"],
            ["original", "licensed", "public_domain"],
        )

    def test_loop_and_stem_profiles_have_specific_invariants(self):
        loop = self.standard["profiles"]["loop"]
        self.assertIn("loop_grid_verified", loop["required_metadata"])
        self.assertEqual(loop["grid_alignment"]["tolerance_frames"], 1)
        self.assertTrue(loop["grid_alignment"]["manual_loop_audition"])

        stems = self.standard["profiles"]["stem_bundle"]
        self.assertEqual(stems["alignment_tolerance_frames"], 0)
        self.assertTrue(any("identical frame count" in item for item in stems["bundle_invariants"]))

    def test_splice_destination_policy_is_not_misrepresented_as_global(self):
        splice = self.standard["profiles"]["splice_sounds_2026"]
        self.assertEqual(splice["destination"], "Splice Sounds")
        self.assertFalse(splice["content_origin"]["generative_ai_audio_allowed"])
        self.assertTrue(splice["content_origin"]["human_made_content_required"])
        self.assertIn("Destination-specific", self.standard["positioning"]["rule"])

    def test_technical_score_cannot_override_mandatory_failures(self):
        decision = self.standard["quality_decision"]
        self.assertEqual(decision["technical_score"], "diagnostic_only")
        self.assertEqual(decision["release_statuses"], ["PASS", "HOLD", "FAIL"])
        self.assertIn("rights_unknown_or_restricted", decision["fail_conditions"])
        self.assertIn("hash_mismatch", decision["fail_conditions"])
        self.assertIn("human_listening_review_approved", decision["pass_requires"])

    def test_receipt_is_evidence_not_a_signed_certificate(self):
        receipt = self.standard["quality_decision"]["receipt"]
        self.assertEqual(receipt["filename"], "ventusample_quality_receipt.json")
        self.assertIn("future capability", receipt["signed_release_receipt"])


if __name__ == "__main__":
    unittest.main()

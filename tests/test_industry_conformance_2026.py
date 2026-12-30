from __future__ import annotations

import hashlib
import json
import math
import struct
import sys
import tempfile
import unittest
from jsonschema import Draft202012Validator
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from industry_conformance_2026 import audit_pack, inspect_wav

PROFILE = ROOT / "profiles" / "industry-2026.sample-pack.v1.json"
PACK_SCHEMA = ROOT / "schemas" / "ventusample.pack.v3.schema.json"


def write_pcm24_stereo(path: Path, frames: int = 96_000) -> None:
    values = bytearray()
    for index in range(frames):
        value = int(0.2 * 8_388_607 * math.sin(2.0 * math.pi * 440.0 * index / 48_000))
        encoded = (value & 0xFFFFFF).to_bytes(3, "little")
        values.extend(encoded)
        values.extend(encoded)
    block_align = 6
    fmt = struct.pack("<HHIIHH", 1, 2, 48_000, 48_000 * block_align, block_align, 24)
    data = bytes(values)
    body = b"WAVE" + b"fmt " + struct.pack("<I", len(fmt)) + fmt
    body += b"data" + struct.pack("<I", len(data)) + data
    path.write_bytes(b"RIFF" + struct.pack("<I", len(body)) + body)


def pack_manifest(filename: str) -> dict:
    return {
        "schema": "ventusample.pack.v3",
        "generator": "VentuSample-test",
        "audio_format": "wav_pcm24_stereo",
        "parameters": {
            "style": "East Coast",
            "target": "Full Loop",
            "bpm": 120,
            "key": "C",
            "scale": "Natural Minor",
            "bars": 1,
            "variations": 1,
            "swing_percent": 58,
            "density_percent": 64,
            "grit_percent": 22,
            "saturation_percent": 24,
            "stereo_percent": 72,
            "high_pass_hz": 32,
            "low_pass_hz": 18000,
            "snare_offset_ms": 15,
            "bus_compression_ratio": 4.0,
            "triplet_rolls": True,
            "micro_humanize": True,
            "vinyl_dust": False,
            "seed": 2500,
            "sample_rate": 48000,
            "sampler": "MPC 3000XL",
            "timbre": "Keys",
            "source_mix_percent": 65,
            "source_pitch_semitones": 0,
            "source_chop_steps": 4,
            "musical_key": "C Natural Minor",
            "mode_family": "minor",
            "export_sample_format": "pcm24",
            "tpdf_dither": True,
            "mastering_enabled": True,
            "mastering_oversampling": 4,
            "studio_maximum_quality_enabled": True
        },
        "source_sample": "",
        "files": [{
            "file": filename,
            "peak": 0.2,
            "rms": 0.14142136,
            "crest_db": 3.0,
            "variation": 1,
            "musical_key": "C Natural Minor",
            "scale": "Natural Minor",
            "mode_family": "minor",
            "seed_streams": {
                "algorithm": "vhs-domain-mix32-mt19937-v1",
                "pattern": 1, "pitch": 2, "envelope": 3,
                "noise": 4, "modulation": 5, "jitter": 6
            },
            "scale": "Natural Minor",
            "mode_family": "minor",
            "seed_streams": {
                "algorithm": "vhs-domain-mix32-mt19937-v1",
                "pattern": 1,
                "pitch": 2,
                "envelope": 3,
                "noise": 4,
                "modulation": 5,
                "jitter": 6
            },
            "sample_rate": 48000,
            "sample_format": "pcm24",
            "bit_depth": 24,
            "true_peak_dbtp": -13.98,
            "dither": "tpdf",
            "signal_quality": {
                "stage": "post-dsp-pre-quantization",
                "valid": True,
                "passed": True,
                "converged": True,
                "rounds_executed": 3,
                "technical_score": 100,
                "grade": "Excellent",
                "sample_peak_dbfs": -13.98,
                "true_peak_dbtp": -13.98,
                "rms_dbfs": -16.99,
                "crest_db": 3.0,
                "dc_offset": 0.0,
                "clipping_ratio": 0.0,
                "attack_to_body_ratio": 0.5,
                "stereo_correlation": 1.0,
                "stereo_correlation_valid": True,
                "mono_fold_down_rms_ratio": 1.0,
                "mono_fold_down_available": True,
                "integrated_lufs": -17.0,
                "spectrum": {
                    "valid": True, "centroid_hz": 440.0, "flatness": 0.0,
                    "band_energy_ratio": [0.0, 0.0, 1.0, 0.0, 0.0]
                },
                "issues": []
            },
            "automatic_remediation": {
                "status": "converged",
                "passes": 0,
                "actions": []
            }
        }]
    }


def rights_attestation(filename: str, source_sample: str = "") -> dict:
    result = {
        "schema": "ventusample.rights-attestation.v1",
        "attestation": {"attested_by": "VentuSample test", "date": "2026-12-30"},
        "assets": [{
            "file": filename,
            "status": "original",
            "source_ref": "procedural-test-fixture",
            "redistribution_allowed": True,
            "derivatives_allowed": True
        }]
    }
    if source_sample:
        result["sources"] = [{
            "file": source_sample,
            "status": "licensed",
            "license_id": "TEST-LICENSE-1",
            "redistribution_allowed": True,
            "derivatives_allowed": True
        }]
    return result


class IndustryConformanceTests(unittest.TestCase):
    def test_v3_json_schema_enforces_machine_quality_and_binary_release(self) -> None:
        schema = json.loads(PACK_SCHEMA.read_text(encoding="utf-8"))
        validator = Draft202012Validator(schema)
        pack = pack_manifest("loop.wav")
        self.assertEqual(list(validator.iter_errors(pack)), [])
        pack["files"][0]["signal_quality"]["passed"] = False
        self.assertTrue(list(validator.iter_errors(pack)))
        pack = pack_manifest("loop.wav")
        pack["production_quality_profile"] = {
            "id": "ventu.maximum-studio-quality.v1",
            "enabled": True,
            "target_integrated_lufs": -11.0,
            "maximum_loudness_gain_db": 9.0,
            "true_peak_ceiling_dbtp": -1.0,
            "true_peak_oversampling": 8,
            "sample_format": "pcm24",
            "tpdf_dither": True,
            "quality_audit": "automatic-remediation-and-remeasurement",
            "release_gate": "pass-or-blocked",
            "human_review": True,
            "deterministic": True,
        }
        self.assertTrue(list(validator.iter_errors(pack)),
                        "the v3 schema must reject a profile that re-enables human review")

    def test_v3_manifest_rejects_unconverged_or_manually_reviewed_quality(self) -> None:
        pack = pack_manifest("loop.wav")
        metrics = __import__("ventusample_pack_audit").ventusample_metrics
        self.assertTrue(metrics(pack))
        pack["files"][0]["signal_quality"]["passed"] = False
        with self.assertRaises(ValueError):
            metrics(pack)
        pack = pack_manifest("loop.wav")
        pack["files"][0]["automatic_remediation"]["status"] = "review"
        with self.assertRaises(ValueError):
            metrics(pack)

    def test_streaming_inspection_reports_format_hash_and_signal_metrics(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "loop.wav"
            write_pcm24_stereo(path)
            report = inspect_wav(path)
            self.assertEqual(report["sample_rate_hz"], 48_000)
            self.assertEqual(report["sample_width_bits"], 24)
            self.assertEqual(report["channels"], 2)
            self.assertEqual(report["frames"], 96_000)
            self.assertEqual(len(report["sha256"]), 64)
            self.assertEqual(report["sha256"], hashlib.sha256(path.read_bytes()).hexdigest())
            self.assertGreater(report["sample_peak_linear"], 0.19)
            self.assertEqual(report["true_peak_measurement"], "not_measured_by_this_gate")

    def test_manifest_and_media_mismatch_blocks_pack(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            write_pcm24_stereo(root / "loop.wav")
            manifest = pack_manifest("loop.wav")
            manifest["files"][0]["sample_rate"] = 44_100
            (root / "ventusample_manifest.json").write_text(
                json.dumps(manifest), encoding="utf-8"
            )
            report = audit_pack(root, Path("ventusample_manifest.json"), PROFILE)
            self.assertEqual(report["status"], "BLOCKED")
            self.assertFalse(report["commercial_release_eligible"])

    def test_native_generated_pack_passes_without_manual_rights_review(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            write_pcm24_stereo(root / "loop.wav")
            manifest = pack_manifest("loop.wav")
            (root / "ventusample_manifest.json").write_text(
                json.dumps(manifest), encoding="utf-8"
            )
            report = audit_pack(root, Path("ventusample_manifest.json"), PROFILE)
            self.assertEqual(report["technical_status"], "PASS")
            self.assertEqual(report["status"], "PASS")
            self.assertTrue(report["commercial_release_eligible"])
            self.assertEqual(report["rights_attestation"]["status"], "native_generated")
            self.assertEqual(report["reaper_policy_projection"], [
                "PASS", "PASS", True, 0, 0, "native_generated"
            ])

    def test_imported_source_without_machine_rights_data_is_blocked(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            write_pcm24_stereo(root / "loop.wav")
            manifest = pack_manifest("loop.wav")
            manifest["source_sample"] = "imported-source.wav"
            (root / "ventusample_manifest.json").write_text(
                json.dumps(manifest), encoding="utf-8"
            )
            report = audit_pack(root, Path("ventusample_manifest.json"), PROFILE)
            self.assertEqual(report["status"], "BLOCKED")
            self.assertFalse(report["commercial_release_eligible"])
            self.assertIn(
                "RIGHTS-SOURCE-PROVENANCE-MISSING",
                {item["code"] for item in report["issues"]}
            )

    def test_imported_source_with_complete_machine_rights_data_passes(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            write_pcm24_stereo(root / "loop.wav")
            manifest = pack_manifest("loop.wav")
            manifest["source_sample"] = "imported-source.wav"
            (root / "ventusample_manifest.json").write_text(
                json.dumps(manifest), encoding="utf-8"
            )
            rights = root / "rights.json"
            rights.write_text(
                json.dumps(rights_attestation("loop.wav", "imported-source.wav")),
                encoding="utf-8"
            )
            report = audit_pack(
                root, Path("ventusample_manifest.json"), PROFILE, rights
            )
            self.assertEqual(report["status"], "PASS")
            self.assertTrue(report["commercial_release_eligible"])

    def test_complete_pack_with_attestation_passes(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            write_pcm24_stereo(root / "loop.wav")
            manifest = pack_manifest("loop.wav")
            (root / "ventusample_manifest.json").write_text(
                json.dumps(manifest), encoding="utf-8"
            )
            rights = root / "rights.json"
            rights.write_text(json.dumps(rights_attestation("loop.wav")), encoding="utf-8")
            report = audit_pack(
                root, Path("ventusample_manifest.json"), PROFILE, rights
            )
            self.assertEqual(report["status"], "PASS")
            self.assertTrue(report["commercial_release_eligible"])
            self.assertEqual(report["reaper_policy_projection"], [
                "PASS", "PASS", True, 0, 0, "attested"
            ])

    def test_native_generator_v2_manifest_is_accepted(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            write_pcm24_stereo(root / "loop.wav")
            manifest = pack_manifest("loop.wav")
            manifest["schema"] = "ventusample.pack.v2"
            (root / "ventusample_manifest.json").write_text(
                json.dumps(manifest), encoding="utf-8"
            )
            rights = root / "rights.json"
            rights.write_text(json.dumps(rights_attestation("loop.wav")), encoding="utf-8")
            report = audit_pack(
                root, Path("ventusample_manifest.json"), PROFILE, rights
            )
            self.assertEqual(report["technical_status"], "PASS")
            self.assertEqual(report["status"], "PASS")
            self.assertEqual(report["manifest"]["audit"], "native_generator_v2_contract_passed")

    def test_unlisted_wav_blocks_pack(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            write_pcm24_stereo(root / "loop.wav")
            write_pcm24_stereo(root / "leftover.wav")
            (root / "ventusample_manifest.json").write_text(
                json.dumps(pack_manifest("loop.wav")), encoding="utf-8"
            )
            report = audit_pack(root, Path("ventusample_manifest.json"), PROFILE)
            self.assertEqual(report["status"], "BLOCKED")
            self.assertIn(
                "PACK-FILE-SET-MISMATCH",
                {item["code"] for item in report["issues"]}
            )

    def test_corrupt_wav_is_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "broken.wav"
            path.write_bytes(b"not a wave file")
            with self.assertRaises(ValueError):
                inspect_wav(path)


if __name__ == "__main__":
    unittest.main()

from __future__ import annotations

import hashlib
import json
import math
import struct
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from industry_conformance_2026 import audit_pack, inspect_wav

PROFILE = ROOT / "profiles" / "industry-2026.sample-pack.v1.json"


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
            "mastering_oversampling": 4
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
            "dither": "tpdf"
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

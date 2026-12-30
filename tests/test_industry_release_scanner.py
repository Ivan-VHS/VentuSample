from __future__ import annotations

import hashlib
import io
import json
import math
import os
import sys
import tempfile
import unittest
import wave
from contextlib import redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import create_vra26_fixture
import emit_vra26_policy_input
import ventusample_release_scanner as scanner


class VentuSampleIndustryReleaseScannerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        analyzer = os.environ.get("VENTU_RELEASE_ANALYZER")
        if not analyzer:
            raise unittest.SkipTest("VENTU_RELEASE_ANALYZER is not configured")
        cls.analyzer = Path(analyzer)
        if not cls.analyzer.is_file():
            raise RuntimeError(f"native release analyzer does not exist: {cls.analyzer}")

    def setUp(self) -> None:
        self.temporary = tempfile.TemporaryDirectory(prefix="ventusample-vra26-")
        self.addCleanup(self.temporary.cleanup)
        self.base = Path(self.temporary.name)
        self.pack = create_vra26_fixture.create_fixture(self.base / "pack")
        self.replay = create_vra26_fixture.create_fixture(self.base / "replay")

    def scan(self) -> dict[str, object]:
        return scanner.scan_release(self.pack, self.analyzer, replay_directory=self.replay)

    def read_manifest(self) -> dict[str, object]:
        path = self.pack / "ventusample-release.json"
        return json.loads(path.read_text(encoding="utf-8"))

    def write_manifest(self, manifest: dict[str, object]) -> None:
        (self.pack / "ventusample-release.json").write_text(
            json.dumps(manifest, sort_keys=True, indent=2) + "\n",
            encoding="utf-8",
        )

    def test_real_pcm24_loop_is_scanned_and_ready(self) -> None:
        report = self.scan()
        self.assertEqual(report["schema"], scanner.REPORT_SCHEMA)
        self.assertEqual(report["verdict"], "READY")
        self.assertTrue(report["release_allowed"])
        self.assertEqual(len(report["assets"]), 1)
        asset = report["assets"][0]
        self.assertEqual(asset["measured_wav"]["sample_rate_hz"], 48000)
        self.assertEqual(asset["measured_wav"]["bit_depth"], 24)
        self.assertEqual(asset["measured_wav"]["channels"], 1)
        self.assertEqual(asset["measured_wav"]["frames"], 96000)
        self.assertTrue(asset["native_sample_quality"]["passed"])
        self.assertTrue(asset["musical_metadata"]["loop_grid_passed"])
        self.assertTrue(asset["attestations"]["rights_cleared"])
        self.assertTrue(asset["attestations"]["human_audition_passed"])
        self.assertTrue(asset["attestations"]["edit_integrity_passed"])
        self.assertEqual(report["policy_input"]["assets"][0][2], 48000)
        self.assertTrue(report["policy_input"]["assets"][0][18])
        self.assertEqual(report["policy_input"]["pack"][0],
                         "ventusample.industry-release-evidence.v1")

    def test_missing_second_render_keeps_release_blocked(self) -> None:
        report = scanner.scan_release(self.pack, self.analyzer)
        self.assertEqual(report["verdict"], "BLOCKED")
        self.assertFalse(report["release"]["replay_verified"])
        self.assertFalse(report["policy_input"]["pack"][13])
        self.assertIn("pack.replay_directory_missing",
                      {item["code"] for item in report["findings"]})

    def test_copied_render_instance_id_is_not_independent(self) -> None:
        primary_manifest = self.read_manifest()
        replay_manifest_path = self.replay / "ventusample-release.json"
        replay_manifest = json.loads(replay_manifest_path.read_text(encoding="utf-8"))
        replay_manifest["render_instance_id"] = primary_manifest["render_instance_id"]
        replay_manifest_path.write_text(
            json.dumps(replay_manifest, sort_keys=True, indent=2) + "\n",
            encoding="utf-8",
        )
        report = self.scan()
        self.assertEqual(report["verdict"], "BLOCKED")
        self.assertIn("pack.replay_instance_not_independent",
                      {item["code"] for item in report["findings"]})
        self.assertFalse(report["release"]["replay_verified"])

    def test_different_second_render_bytes_block_release(self) -> None:
        replay_asset = self.replay / "Audio" / "Loop_Fminor_120BPM_1bar.wav"
        changed = bytearray(replay_asset.read_bytes())
        changed[-1] ^= 0x01
        replay_asset.write_bytes(changed)
        report = self.scan()
        self.assertEqual(report["verdict"], "BLOCKED")
        self.assertIn("pack.replay_output_mismatch",
                      {item["code"] for item in report["findings"]})
        self.assertFalse(report["policy_input"]["pack"][13])

    def test_report_sha_is_reproducible_and_binds_policy_input(self) -> None:
        report = self.scan()
        digest = report["report_sha256"]
        canonical = json.dumps(
            {key: value for key, value in report.items() if key != "report_sha256"},
            sort_keys=True, separators=(",", ":"), ensure_ascii=True, allow_nan=False
        ).encode("utf-8")
        import hashlib
        self.assertEqual(digest, hashlib.sha256(canonical).hexdigest())
        source = emit_vra26_policy_input.render_policy_source(report)
        self.assertIn("industry_pack_release_admission", source)
        self.assertIn('VENTUSAMPLE_VRA26_RELEASE_POLICY:READY', source)

        changed = dict(report)
        changed["release_allowed"] = False
        with self.assertRaisesRegex(emit_vra26_policy_input.PolicyInputError,
                                    "SHA-256 verification failed"):
            emit_vra26_policy_input.render_policy_source(changed)

    def test_changed_asset_bytes_block_release(self) -> None:
        path = self.pack / "Audio" / "Loop_Fminor_120BPM_1bar.wav"
        payload = bytearray(path.read_bytes())
        payload[-1] ^= 0x01
        path.write_bytes(payload)
        report = self.scan()
        self.assertEqual(report["verdict"], "BLOCKED")
        codes = {item["code"] for item in report["findings"]}
        self.assertIn("asset.checksum_mismatch", codes)
        self.assertFalse(report["policy_input"]["assets"][0][18])
        self.assertGreater(report["policy_input"]["pack"][7], 0)

    def test_unlisted_files_block_pack_admission(self) -> None:
        (self.pack / "unexpected.txt").write_text("not in manifest", encoding="utf-8")
        report = self.scan()
        self.assertEqual(report["verdict"], "BLOCKED")
        self.assertIn("package.file_unlisted",
                      {item["code"] for item in report["findings"]})
        self.assertEqual(report["policy_input"]["pack"][5], 1)

    def test_rights_clearance_must_resolve_to_license_content(self) -> None:
        manifest = self.read_manifest()
        manifest["assets"][0]["rights"]["license_ref"] = "LICENSE.txt#unlisted-clearance-id"
        self.write_manifest(manifest)
        report = self.scan()
        self.assertEqual(report["verdict"], "BLOCKED")
        self.assertIn("asset.rights_unverified",
                      {item["code"] for item in report["findings"]})
        self.assertFalse(report["policy_input"]["assets"][0][19])
        self.assertGreater(report["policy_input"]["pack"][8], 0)

    def test_manifest_cannot_relax_house_signal_thresholds(self) -> None:
        manifest = self.read_manifest()
        manifest["profile"]["max_true_peak_estimate_dbtp"] = -0.5
        self.write_manifest(manifest)
        with self.assertRaisesRegex(scanner.ReleaseScanError,
                                    "max_true_peak_estimate_dbtp"):
            scanner.scan_release(self.pack, self.analyzer)

    def test_missing_license_blocks_pack_admission(self) -> None:
        (self.pack / "LICENSE.txt").unlink()
        report = self.scan()
        self.assertEqual(report["verdict"], "BLOCKED")
        self.assertIn("package.file_missing",
                      {item["code"] for item in report["findings"]})
        self.assertFalse(report["policy_input"]["pack"][10])
        self.assertGreater(report["policy_input"]["pack"][8], 0)

    def test_pending_human_audition_is_a_visible_release_block(self) -> None:
        manifest = self.read_manifest()
        manifest["assets"][0]["audition"] = {
            "status": "pending",
            "reviewer": None,
            "reviewed_at": None,
        }
        self.write_manifest(manifest)
        report = self.scan()
        self.assertEqual(report["verdict"], "BLOCKED")
        self.assertIn("asset.audition_missing",
                      {item["code"] for item in report["findings"]})
        self.assertFalse(report["policy_input"]["assets"][0][20])
        self.assertEqual(report["policy_input"]["pack"][9], 1)

    def test_measured_pcm16_is_not_promoted_to_pcm24_by_manifest(self) -> None:
        asset_path = self.pack / "Audio" / "Loop_Fminor_120BPM_1bar.wav"
        frames = 96000
        pcm16 = bytearray()
        for frame in range(frames):
            value = int(round(0.20 * math.sin(2.0 * math.pi * 110.0 * frame / 48000) * 32767))
            pcm16.extend(value.to_bytes(2, byteorder="little", signed=True))
        with wave.open(str(asset_path), "wb") as output:
            output.setnchannels(1)
            output.setsampwidth(2)
            output.setframerate(48000)
            output.writeframes(pcm16)

        digest = hashlib.sha256(asset_path.read_bytes()).hexdigest()
        manifest = self.read_manifest()
        manifest["assets"][0]["expected_size_bytes"] = asset_path.stat().st_size
        manifest["assets"][0]["expected_sha256"] = digest
        asset_set_digest = scanner.asset_set_sha256([{
            "path": manifest["assets"][0]["path"],
            "size_bytes": asset_path.stat().st_size,
            "sha256": digest,
        }])
        manifest["reproducibility"]["baseline_asset_set_sha256"] = asset_set_digest
        manifest["reproducibility"]["replay_asset_set_sha256"] = asset_set_digest
        self.write_manifest(manifest)

        report = self.scan()
        self.assertEqual(report["verdict"], "BLOCKED")
        self.assertIn("asset.audio_format_mismatch",
                      {item["code"] for item in report["findings"]})
        self.assertEqual(report["policy_input"]["assets"][0][4], 16)
        self.assertEqual(report["policy_input"]["assets"][0][5], "pcm")

    def test_malformed_manifest_still_writes_a_hashed_blocked_report(self) -> None:
        manifest = self.read_manifest()
        manifest["assets"][0]["kind"] = []
        self.write_manifest(manifest)
        report_path = self.base / "malformed.vra26-report.json"
        with redirect_stdout(io.StringIO()):
            exit_code = scanner.main([
                str(self.pack), "--analyzer", str(self.analyzer),
                "--replay-directory", str(self.replay),
                "--report", str(report_path),
            ])
        self.assertEqual(exit_code, 3)
        report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(report["verdict"], "BLOCKED")
        self.assertFalse(report["release_allowed"])
        self.assertEqual(len(report["findings"]), 1)
        policy_source = emit_vra26_policy_input.render_policy_source(report)
        self.assertIn('VENTUSAMPLE_VRA26_RELEASE_POLICY:BLOCKED', policy_source)

    def test_loop_grid_mismatch_is_rejected(self) -> None:
        manifest = self.read_manifest()
        manifest["assets"][0]["bpm"] = 100
        self.write_manifest(manifest)
        report = self.scan()
        self.assertEqual(report["verdict"], "BLOCKED")
        self.assertIn("asset.loop_grid_mismatch",
                      {item["code"] for item in report["findings"]})
        self.assertFalse(report["policy_input"]["assets"][0][23])

    def test_native_decoder_failure_blocks_even_with_matching_sha(self) -> None:
        asset_path = self.pack / "Audio" / "Loop_Fminor_120BPM_1bar.wav"
        asset_path.write_bytes(b"RIFFbroken")
        import hashlib
        digest = hashlib.sha256(asset_path.read_bytes()).hexdigest()
        manifest = self.read_manifest()
        manifest["assets"][0]["expected_size_bytes"] = asset_path.stat().st_size
        manifest["assets"][0]["expected_sha256"] = digest
        new_set_digest = scanner.asset_set_sha256([{
            "path": manifest["assets"][0]["path"],
            "size_bytes": asset_path.stat().st_size,
            "sha256": digest,
        }])
        manifest["reproducibility"]["baseline_asset_set_sha256"] = new_set_digest
        manifest["reproducibility"]["replay_asset_set_sha256"] = new_set_digest
        self.write_manifest(manifest)
        report = self.scan()
        self.assertEqual(report["verdict"], "BLOCKED")
        self.assertIn("asset.native_analysis_failed",
                      {item["code"] for item in report["findings"]})
        self.assertFalse(report["policy_input"]["assets"][0][21])

    def test_symbolic_links_are_rejected(self) -> None:
        outside = self.base / "outside.txt"
        outside.write_text("not a package asset", encoding="utf-8")
        link = self.pack / "linked.txt"
        try:
            link.symlink_to(outside)
        except (OSError, NotImplementedError):
            self.skipTest("symbolic links are unavailable on this host")
        with self.assertRaisesRegex(scanner.ReleaseScanError, "symbolic file"):
            self.scan()


if __name__ == "__main__":
    unittest.main(verbosity=2)

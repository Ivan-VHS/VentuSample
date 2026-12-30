#!/usr/bin/env python3
"""Create a disposable, deterministic WAV pack used by VRA-26 CI integration tests."""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import shutil
import wave
import uuid
from datetime import datetime, timezone
from pathlib import Path

from ventusample_release_scanner import asset_set_sha256


def _write_pcm24_wav(path: Path, sample_rate: int = 48000,
                     duration_seconds: float = 2.0) -> None:
    frames = int(round(sample_rate * duration_seconds))
    data = bytearray()
    for frame in range(frames):
        value = 0.20 * math.sin(2.0 * math.pi * 110.0 * frame / sample_rate)
        sample = int(round(value * 8_388_607.0))
        if sample < 0:
            sample += 1 << 24
        data.extend((sample & 0xFF, (sample >> 8) & 0xFF, (sample >> 16) & 0xFF))
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as output:
        output.setnchannels(1)
        output.setsampwidth(3)
        output.setframerate(sample_rate)
        output.writeframes(data)


def create_fixture(destination: str | Path) -> Path:
    root = Path(destination)
    if root.exists():
        if root.is_symlink() or not root.is_dir():
            raise ValueError("fixture destination must be a normal directory")
        shutil.rmtree(root)
    root.mkdir(parents=True)
    audio_path = root / "Audio" / "Loop_Fminor_120BPM_1bar.wav"
    _write_pcm24_wav(audio_path)
    size = audio_path.stat().st_size
    digest = hashlib.sha256(audio_path.read_bytes()).hexdigest()
    asset_record = {"path": "Audio/Loop_Fminor_120BPM_1bar.wav",
                    "size_bytes": size, "sha256": digest}
    asset_set_digest = asset_set_sha256([asset_record])
    _write_pcm24_wav(root / "PREVIEW.wav", duration_seconds=0.25)
    (root / "LICENSE.txt").write_text(
        "VentuSample VRA-26 fixture license\n"
        "Source clearance reference: sample-clearance-001\n",
        encoding="utf-8",
    )
    (root / "README.md").write_text(
        "# VRA-26 fixture\n\n"
        "Disposable deterministic pack used to verify the release scanner.\n",
        encoding="utf-8",
    )
    now = datetime.now(timezone.utc).isoformat()
    manifest = {
        "schema": "ventusample.industry-release-manifest.v1",
        "version": 1,
        "pack_id": "vra26-ci-fixture",
        "pack_version": "1.0.0",
        "render_instance_id": uuid.uuid4().hex,
        "profile": {
            "id": "sample-pack-2026",
            "sample_rate_hz": 48000,
            "bit_depth": 24,
            "encoding": "pcm",
            "container": "wav",
            "max_true_peak_estimate_dbtp": -1.0,
            "max_dc_offset": 0.005,
            "minimum_bpm": 20,
            "maximum_bpm": 400,
        },
        "seed": 2500,
        "assets": [{
            "path": asset_record["path"],
            "kind": "loop",
            "bpm": 120,
            "key": "F minor",
            "bars": 1,
            "beats_per_bar": 4,
            "expected_size_bytes": size,
            "expected_sha256": digest,
            "provenance_ref": "source:fixture-session-001",
            "rights": {
                "status": "cleared",
                "license_ref": "LICENSE.txt#sample-clearance-001",
            },
            "audition": {
                "status": "passed",
                "reviewer": "vra26-fixture-reviewer",
                "reviewed_at": now,
            },
            "edit_review": {
                "status": "passed",
                "reviewer": "vra26-fixture-reviewer",
                "reviewed_at": now,
                "method": "loop-grid-and-boundary-review",
                "version": "1.0.0",
            },
        }],
        "documents": {
            "license": "LICENSE.txt",
            "readme": "README.md",
            "preview": "PREVIEW.wav",
        },
        "reproducibility": {
            "seed": 2500,
            "baseline_asset_set_sha256": asset_set_digest,
            "replay_asset_set_sha256": asset_set_digest,
        },
        "compatibility": [{
            "host": "REAPER",
            "version": "CI-fixture",
            "status": "passed",
            "test_id": "vra26-fixture-import",
            "tester": "vra26-ci",
            "verified_at": now,
            "report_ref": "ci:vra26-fixture-import",
        }],
    }
    (root / "ventusample-release.json").write_text(
        json.dumps(manifest, ensure_ascii=False, sort_keys=True, indent=2) + "\n",
        encoding="utf-8",
    )
    return root


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    path = create_fixture(args.output)
    print(path)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

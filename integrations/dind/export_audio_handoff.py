#!/usr/bin/env python3
"""Create a bounded DIND sidecar for a final VentuSample PCM WAV master."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import sys
import wave
from pathlib import Path
from typing import Any

SUPPORTED_RATES = {44_100, 48_000, 96_000}
SUPPORTED_CHANNELS = {1, 2}
SUPPORTED_WIDTHS = {2, 3, 4}
MAX_AUDIO_BYTES = 8 * 1024 * 1024 * 1024


class HandoffError(ValueError):
    """The selected WAV cannot be represented by the DIND hand-off contract."""


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def relative_asset_path(path: Path, root: Path) -> str:
    resolved = path.resolve(strict=True)
    resolved_root = root.resolve(strict=True)
    if not resolved.is_file():
        raise HandoffError("audio asset must be a regular file")
    try:
        return resolved.relative_to(resolved_root).as_posix()
    except ValueError as exc:
        raise HandoffError("audio asset must be inside the selected asset root") from exc


def inspect_pcm_wav(path: Path) -> dict[str, Any]:
    try:
        file_size = path.stat().st_size
        if file_size <= 44 or file_size > MAX_AUDIO_BYTES:
            raise HandoffError("WAV size must be greater than 44 bytes and at most 8 GiB")
        with wave.open(str(path), "rb") as source:
            channels = source.getnchannels()
            sample_rate = source.getframerate()
            sample_width = source.getsampwidth()
            frame_count = source.getnframes()
            compression = source.getcomptype()
            compression_name = source.getcompname()
    except (OSError, EOFError, wave.Error) as exc:
        raise HandoffError(f"unable to read PCM WAV: {exc}") from exc

    if compression != "NONE":
        raise HandoffError("only uncompressed PCM WAV is supported")
    if channels not in SUPPORTED_CHANNELS:
        raise HandoffError("WAV must contain one or two channels")
    if sample_rate not in SUPPORTED_RATES:
        raise HandoffError("sample rate must be 44100, 48000 or 96000 Hz")
    if sample_width not in SUPPORTED_WIDTHS:
        raise HandoffError("sample width must be 16, 24 or 32 bits")
    if frame_count <= 0:
        raise HandoffError("WAV must contain at least one sample frame")

    encoding = {2: "pcm_s16le", 3: "pcm_s24le", 4: "pcm_s32le"}[sample_width]
    return {
        "format": "wav",
        "encoding": encoding,
        "bits_per_sample": sample_width * 8,
        "sample_rate_hz": sample_rate,
        "channels": channels,
        "sample_frames": frame_count,
        "duration_seconds": round(frame_count / sample_rate, 6),
        "compression": compression_name,
    }


def create_handoff(audio_path: Path, asset_root: Path) -> dict[str, Any]:
    relative_path = relative_asset_path(audio_path, asset_root)
    resolved = audio_path.resolve(strict=True)
    audio = inspect_pcm_wav(resolved)
    return {
        "schema": "dind.audio-handoff.v1",
        "contract_version": 1,
        "producer": "Ivan-VHS/VentuSample",
        "consumer": "Ivan-VHS/DIND",
        "handoff": "final-approved-mix-file-only",
        "asset": {
            "path": relative_path,
            "bytes": resolved.stat().st_size,
            "sha256": sha256_file(resolved),
        },
        "audio": audio,
        "ownership": {
            "audio_creation": "VentuSample",
            "dsp_and_mixing": "VentuSample",
            "video_mux": "DIND",
        },
        "status": "prepared-for-explicit-user-import",
    }


def validate_output_path(destination: Path, audio_path: Path, asset_root: Path) -> Path:
    resolved_output = destination.resolve(strict=False)
    resolved_audio = audio_path.resolve(strict=True)
    resolved_root = asset_root.resolve(strict=True)
    if resolved_output == resolved_audio:
        raise HandoffError("sidecar output must not overwrite the audio asset")
    try:
        resolved_output.relative_to(resolved_root)
    except ValueError as exc:
        raise HandoffError("sidecar output must stay inside the selected asset root") from exc
    return resolved_output


def write_handoff(payload: dict[str, Any], destination: Path) -> None:
    destination.parent.mkdir(parents=True, exist_ok=True)
    temporary = destination.with_name(destination.name + ".tmp")
    try:
        temporary.write_text(
            json.dumps(payload, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )
        os.replace(temporary, destination)
    finally:
        try:
            temporary.unlink()
        except FileNotFoundError:
            pass


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("audio", type=Path, help="final approved PCM WAV master")
    parser.add_argument("--asset-root", type=Path, default=None,
                        help="root used to store a relative asset path (default: audio parent)")
    parser.add_argument("--output", type=Path, default=None,
                        help="sidecar path (default: <audio>.dind-audio-handoff.json)")
    args = parser.parse_args(argv)
    try:
        root = args.asset_root or args.audio.resolve().parent
        manifest = create_handoff(args.audio, root)
        destination = args.output or Path(str(args.audio) + ".dind-audio-handoff.json")
        destination = validate_output_path(destination, args.audio, root)
        write_handoff(manifest, destination)
    except (OSError, ValueError) as exc:
        print(f"dind-audio-handoff: {exc}", file=sys.stderr)
        return 2
    print(json.dumps({"sidecar": str(destination), "sha256": manifest["asset"]["sha256"]}))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
# Copyright (c) 2026 Ivan-VHS
# SPDX-License-Identifier: Apache-2.0
"""VentuSample Industry Conformance Gate 2026.

Validates the bytes on disk against a versioned pack manifest and a delivery
profile. It is intentionally not a taste, originality, legal-opinion, or
broadcast-certification engine.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import struct
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

MAX_FILE_BYTES = 2 * 1024 * 1024 * 1024
MAX_PACK_BYTES = 8 * 1024 * 1024 * 1024
MAX_METADATA_BYTES = 8 * 1024 * 1024
BLOCK_FRAMES = 16_384


class ConformanceError(ValueError):
    """Raised when a media container cannot be safely inspected."""


def _issue(report: dict[str, Any], code: str, severity: str, message: str,
           recommendation: str, file: str | None = None) -> None:
    item: dict[str, Any] = {
        "code": code,
        "severity": severity,
        "message": message,
        "recommendation": recommendation,
    }
    if file is not None:
        item["file"] = file
    report["issues"].append(item)


def _sha256_file(path: Path) -> str:
    """Hash a complete file with bounded memory use."""
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        while block := stream.read(1024 * 1024):
            digest.update(block)
    return digest.hexdigest()


def _read_exact(stream: Any, size: int, what: str) -> bytes:
    value = stream.read(size)
    if len(value) != size:
        raise ConformanceError(f"truncated {what}")
    return value


def _parse_fmt(chunk: bytes) -> dict[str, Any]:
    if len(chunk) < 16:
        raise ConformanceError("WAV fmt chunk is shorter than 16 bytes")
    format_tag, channels, sample_rate, byte_rate, block_align, bits = struct.unpack_from(
        "<HHIIHH", chunk, 0
    )
    if format_tag == 0xFFFE:
        if len(chunk) < 40 or struct.unpack_from("<H", chunk, 16)[0] < 22:
            raise ConformanceError("WAVE_FORMAT_EXTENSIBLE fmt chunk is incomplete")
        subformat = chunk[24:40]
        pcm_guid = bytes.fromhex("0100000000001000800000aa00389b71")
        float_guid = bytes.fromhex("0300000000001000800000aa00389b71")
        if subformat == pcm_guid:
            format_tag = 1
        elif subformat == float_guid:
            format_tag = 3
        else:
            raise ConformanceError("unsupported WAVE_FORMAT_EXTENSIBLE subformat")
    if channels < 1 or channels > 8:
        raise ConformanceError("channel count must be between 1 and 8")
    if sample_rate < 8_000 or sample_rate > 768_000:
        raise ConformanceError("sample rate is outside the supported inspection range")
    if format_tag == 1 and bits in {8, 16, 24, 32}:
        encoding = "pcm"
        width = bits // 8
    elif format_tag == 3 and bits == 32:
        encoding = "float"
        width = 4
    else:
        raise ConformanceError(
            f"unsupported WAV encoding (format_tag={format_tag}, bits={bits})"
        )
    if block_align != channels * width:
        raise ConformanceError("WAV block alignment does not match channels and sample width")
    if byte_rate != sample_rate * block_align:
        raise ConformanceError("WAV byte rate does not match sample rate and block alignment")
    return {
        "format_tag": format_tag,
        "encoding": encoding,
        "channels": channels,
        "sample_rate_hz": sample_rate,
        "bits_per_sample": bits,
        "sample_width_bytes": width,
        "block_align": block_align,
    }


def _decode_block(raw: bytes, fmt: dict[str, Any]) -> list[float]:
    width = fmt["sample_width_bytes"]
    encoding = fmt["encoding"]
    if len(raw) % width:
        raise ConformanceError("WAV data chunk ends inside a sample")
    if encoding == "float":
        return [item[0] for item in struct.iter_unpack("<f", raw)]
    if width == 1:
        return [(item - 128) / 128.0 for item in raw]
    if width == 2:
        return [item[0] / 32768.0 for item in struct.iter_unpack("<h", raw)]
    if width == 3:
        values: list[float] = []
        for offset in range(0, len(raw), 3):
            sample = int.from_bytes(raw[offset:offset + 3], "little", signed=False)
            if sample & 0x800000:
                sample -= 1 << 24
            values.append(sample / 8_388_608.0)
        return values
    if width == 4:
        return [item[0] / 2_147_483_648.0 for item in struct.iter_unpack("<i", raw)]
    raise ConformanceError(f"unsupported PCM sample width: {width}")


def inspect_wav(path: Path, *, max_frames: int = 100_000_000) -> dict[str, Any]:
    """Bounded streaming RIFF/WAVE inspection; never modifies the source."""
    stat = path.stat()
    if not path.is_file() or stat.st_size < 44 or stat.st_size > MAX_FILE_BYTES:
        raise ConformanceError(
            f"file size must be between 44 bytes and {MAX_FILE_BYTES} bytes"
        )
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        header = _read_exact(stream, 12, "RIFF header")
        if header[:4] != b"RIFF" or header[8:] != b"WAVE":
            raise ConformanceError("only little-endian RIFF/WAVE files are supported")
        riff_end = struct.unpack_from("<I", header, 4)[0] + 8
        if riff_end < 44 or riff_end > stat.st_size:
            raise ConformanceError("RIFF size is inconsistent with the file size")

        fmt: dict[str, Any] | None = None
        data_offset: int | None = None
        data_size: int | None = None
        position = 12
        while position + 8 <= riff_end:
            stream.seek(position)
            chunk_header = _read_exact(stream, 8, "chunk header")
            chunk_id = chunk_header[:4]
            chunk_size = struct.unpack_from("<I", chunk_header, 4)[0]
            payload_offset = position + 8
            payload_end = payload_offset + chunk_size
            if payload_end > riff_end:
                raise ConformanceError(
                    f"{chunk_id.decode('ascii', 'replace')} chunk exceeds RIFF bounds"
                )
            if chunk_id == b"fmt ":
                if chunk_size > 4096:
                    raise ConformanceError("WAV fmt chunk exceeds the 4096-byte safety limit")
                fmt = _parse_fmt(_read_exact(stream, chunk_size, "fmt chunk"))
            elif chunk_id == b"data":
                if data_offset is not None:
                    raise ConformanceError("multiple WAV data chunks are not supported")
                data_offset = payload_offset
                data_size = chunk_size
            position = payload_end + (chunk_size & 1)

        if fmt is None or data_offset is None or data_size is None:
            raise ConformanceError("WAV must contain both fmt and data chunks")
        if data_size == 0 or data_size % fmt["block_align"]:
            raise ConformanceError("WAV data size is empty or not frame-aligned")
        frames = data_size // fmt["block_align"]
        if frames > max_frames:
            raise ConformanceError(f"WAV frame count exceeds the {max_frames}-frame safety limit")

        channels = fmt["channels"]
        sums = [0.0] * channels
        squares = [0.0] * channels
        peaks = [0.0] * channels
        full_scale_runs = [0] * channels
        current_full_scale_runs = [0] * channels
        full_scale_samples = [0] * channels
        first_frame: list[float] | None = None
        last_frame: list[float] | None = None
        cross_sum = left_squares = right_squares = left_sum = right_sum = 0.0
        frames_read = 0

        stream.seek(data_offset)
        remaining = frames
        while remaining:
            count = min(BLOCK_FRAMES, remaining)
            raw = _read_exact(stream, count * fmt["block_align"], "WAV audio data")
            values = _decode_block(raw, fmt)
            for frame_index in range(count):
                base = frame_index * channels
                frame = values[base:base + channels]
                if first_frame is None:
                    first_frame = frame.copy()
                last_frame = frame.copy()
                for channel, sample in enumerate(frame):
                    if not math.isfinite(sample):
                        raise ConformanceError("WAV contains NaN or infinite samples")
                    magnitude = abs(sample)
                    sums[channel] += sample
                    squares[channel] += sample * sample
                    peaks[channel] = max(peaks[channel], magnitude)
                    at_full_scale = magnitude >= 0.999999
                    if at_full_scale:
                        full_scale_samples[channel] += 1
                        current_full_scale_runs[channel] += 1
                        full_scale_runs[channel] = max(
                            full_scale_runs[channel], current_full_scale_runs[channel]
                        )
                    else:
                        current_full_scale_runs[channel] = 0
                if channels >= 2:
                    left, right = frame[0], frame[1]
                    left_sum += left
                    right_sum += right
                    left_squares += left * left
                    right_squares += right * right
                    cross_sum += left * right
            frames_read += count
            remaining -= count

    frame_count = float(frames_read)
    channel_reports = []
    for channel in range(channels):
        mean = sums[channel] / frame_count
        rms = math.sqrt(squares[channel] / frame_count)
        channel_reports.append({
            "channel": channel + 1,
            "peak_linear": peaks[channel],
            "peak_dbfs": 20.0 * math.log10(peaks[channel]) if peaks[channel] > 0 else -120.0,
            "rms_linear": rms,
            "rms_dbfs": 20.0 * math.log10(rms) if rms > 0 else -120.0,
            "dc_offset": mean,
            "full_scale_samples": full_scale_samples[channel],
            "max_full_scale_run": full_scale_runs[channel],
        })

    stereo: dict[str, Any] | None = None
    if channels >= 2:
        mean_left = left_sum / frame_count
        mean_right = right_sum / frame_count
        variance_left = max(0.0, left_squares / frame_count - mean_left * mean_left)
        variance_right = max(0.0, right_squares / frame_count - mean_right * mean_right)
        covariance = cross_sum / frame_count - mean_left * mean_right
        denominator = math.sqrt(variance_left * variance_right)
        correlation = max(-1.0, min(1.0, covariance / denominator)) if denominator > 1e-20 else None
        mono_power = 0.0
        stereo_power = 0.0
        # The mono fold-down ratio is accumulated in the same frame scan below.
        # Re-read the bounded data region without retaining the sample buffer.
        with path.open("rb") as stream:
            stream.seek(data_offset)
            remaining = frames_read
            while remaining:
                count = min(BLOCK_FRAMES, remaining)
                values = _decode_block(
                    _read_exact(stream, count * fmt["block_align"], "WAV data re-read"), fmt
                )
                for index in range(0, len(values), channels):
                    mono = (values[index] + values[index + 1]) * 0.5
                    mono_power += mono * mono
                    stereo_power += (
                        values[index] * values[index] + values[index + 1] * values[index + 1]
                    ) * 0.5
                remaining -= count
        mono_ratio = math.sqrt(mono_power / stereo_power) if stereo_power > 1e-20 else 0.0
        stereo = {
            "correlation": correlation,
            "mono_fold_down_rms_ratio": mono_ratio,
        }

    edge_jump = None
    if first_frame is not None and last_frame is not None:
        edge_jump = max(abs(first_frame[i] - last_frame[i]) for i in range(channels))

    return {
        "schema": "ventusample.industry-wav-inspection.v1",
        "file": path.name,
        "sha256": _sha256_file(path),
        "size_bytes": stat.st_size,
        "encoding": fmt["encoding"],
        "format_tag": fmt["format_tag"],
        "channels": channels,
        "sample_rate_hz": fmt["sample_rate_hz"],
        "sample_width_bits": fmt["bits_per_sample"],
        "frames": frames_read,
        "duration_seconds": frames_read / fmt["sample_rate_hz"],
        "channels_report": channel_reports,
        "sample_peak_linear": max(peaks),
        "sample_rms_linear": math.sqrt(
            sum(squares) / (frame_count * channels)
        ),
        "max_abs_dc_offset": max(abs(item["dc_offset"]) for item in channel_reports),
        "full_scale_sample_count": sum(full_scale_samples),
        "maximum_full_scale_run": max(full_scale_runs),
        "stereo": stereo,
        "loop_edge_jump_linear": edge_jump,
        "true_peak_measurement": "not_measured_by_this_gate",
        "limitations": [
            "True peak is not independently measured; the manifest value is treated only as generator-side metadata.",
            "No loudness target is imposed on sample assets.",
            "Signal and rights checks cannot judge artistic quality or provide a legal opinion.",
        ],
    }


def _load_json(path: Path, label: str) -> dict[str, Any]:
    try:
        if path.stat().st_size > MAX_METADATA_BYTES:
            raise ConformanceError(
                f"{label} exceeds the {MAX_METADATA_BYTES}-byte metadata limit"
            )
        value = json.loads(path.read_text(encoding="utf-8"))
    except ConformanceError:
        raise
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise ConformanceError(f"cannot read {label}: {exc}") from exc
    if not isinstance(value, dict):
        raise ConformanceError(f"{label} must be a JSON object")
    return value


def _safe_asset_path(root: Path, filename: Any) -> Path:
    if not isinstance(filename, str) or not filename or len(filename) > 255:
        raise ConformanceError("manifest asset filename must be non-empty text up to 255 characters")
    if filename in {".", ".."} or "/" in filename or "\\" in filename or ":" in filename:
        raise ConformanceError(f"unsafe pack-relative filename: {filename!r}")
    candidate = root / filename
    if candidate.is_symlink():
        raise ConformanceError(f"symbolic-link audio assets are not accepted: {filename}")
    try:
        resolved = candidate.resolve(strict=True)
        resolved.relative_to(root.resolve(strict=True))
    except (OSError, ValueError) as exc:
        raise ConformanceError(f"asset is missing or escapes the pack directory: {filename}") from exc
    if not resolved.is_file():
        raise ConformanceError(f"asset is not a regular file: {filename}")
    return resolved


def _check_rights(
    report: dict[str, Any],
    rights_path: Path | None,
    filenames: set[str],
    source_sample: str,
) -> bool:
    # Native procedural generation has a deterministic source provenance. No
    # Native procedural provenance is deterministic; no manual approval stage exists.
    if not source_sample and rights_path is None:
        report["rights_attestation"] = {
            "status": "native_generated",
            "basis": "ventusample_native_deterministic_renderer",
            "record_count": len(filenames),
            "cryptographically_signed": False,
        }
        return True
    if rights_path is None:
        _issue(
            report, "RIGHTS-SOURCE-PROVENANCE-MISSING", "block",
            f"Imported source sample {source_sample!r} has no machine-readable redistribution record.",
            "Add a ventusample.rights-attestation.v1 record for the imported source; the pack is blocked automatically until its license data is complete.",
        )
        return False
    try:
        rights = _load_json(rights_path, "rights attestation")
        if rights.get("schema") != "ventusample.rights-attestation.v1":
            raise ConformanceError("rights attestation schema must be ventusample.rights-attestation.v1")
        attestation = rights.get("attestation")
        assets = rights.get("assets")
        sources = rights.get("sources", [])
        if not isinstance(attestation, dict) or not str(attestation.get("attested_by", "")).strip():
            raise ConformanceError("rights attestation must identify its machine-readable record owner")
        if not isinstance(attestation.get("date"), str) or len(attestation["date"]) != 10:
            raise ConformanceError("rights attestation date must use YYYY-MM-DD")
        if not isinstance(assets, list):
            raise ConformanceError("rights attestation assets must be an array")
        rights_by_name: dict[str, dict[str, Any]] = {}
        for item in assets:
            if not isinstance(item, dict) or not isinstance(item.get("file"), str):
                raise ConformanceError("each output-asset rights record must contain a file name")
            name = item["file"]
            if name in rights_by_name:
                raise ConformanceError(f"duplicate rights record for {name}")
            rights_by_name[name] = item
        if set(rights_by_name) != filenames:
            missing = sorted(filenames - set(rights_by_name))
            extra = sorted(set(rights_by_name) - filenames)
            raise ConformanceError(
                f"output-asset rights records must match pack files exactly (missing={missing}, extra={extra})"
            )

        def validate_permission(item: dict[str, Any], label: str) -> None:
            status = item.get("status")
            if status not in {"original", "licensed", "public_domain"}:
                raise ConformanceError(f"{label}: rights status is missing or unsupported")
            if item.get("redistribution_allowed") is not True:
                raise ConformanceError(f"{label}: redistribution permission is not affirmed")
            if item.get("derivatives_allowed") is not True:
                raise ConformanceError(f"{label}: derivative permission is not affirmed")
            if status == "licensed" and not str(item.get("license_id", "")).strip():
                raise ConformanceError(f"{label}: licensed asset has no license_id")
            if status in {"original", "public_domain"} and not str(
                item.get("source_ref", "")
            ).strip():
                raise ConformanceError(f"{label}: original/public-domain asset needs source_ref")

        for filename, item in rights_by_name.items():
            validate_permission(item, filename)

        if source_sample:
            if not isinstance(sources, list):
                raise ConformanceError("rights attestation sources must be an array")
            matching_sources = [
                item for item in sources
                if isinstance(item, dict) and item.get("file") == source_sample
            ]
            if len(matching_sources) != 1:
                raise ConformanceError(
                    f"imported source {source_sample!r} must have exactly one source-rights record"
                )
            validate_permission(matching_sources[0], f"source {source_sample}")

        report["rights_attestation"] = {
            "status": "attested",
            "attested_by": attestation["attested_by"],
            "date": attestation["date"],
            "record_count": len(assets),
            "source_record_count": len(sources),
            "cryptographically_signed": False,
        }
        _issue(
            report, "RIGHTS-METADATA-ASSERTED", "info",
            "Rights metadata passed the deterministic schema and permission checks; source ownership itself is not independently adjudicated.",
            "Keep the referenced source, license text and provenance alongside the project.",
        )
        return True
    except (ConformanceError, OSError, UnicodeError, json.JSONDecodeError) as exc:
        _issue(
            report, "RIGHTS-ATTESTATION-INVALID", "block",
            str(exc), "Correct the machine-readable rights data; the release gate will re-evaluate it automatically.",
        )
        return False

def _validate_native_v2_manifest(pack: dict[str, Any]) -> None:
    """Validate the manifest currently emitted by src/generator.cpp."""
    generator = pack.get("generator")
    if not isinstance(generator, str) or not generator.strip():
        raise ConformanceError("v2 manifest generator must be non-empty text")
    parameters = pack.get("parameters")
    files = pack.get("files")
    if not isinstance(parameters, dict) or not isinstance(files, list):
        raise ConformanceError("v2 manifest parameters and files must be an object and array")
    required_parameters = {
        "target", "bpm", "bars", "variations", "sample_rate", "export_sample_format"
    }
    if not required_parameters.issubset(parameters):
        raise ConformanceError(
            f"v2 manifest is missing parameters: {sorted(required_parameters - set(parameters))}"
        )
    for field in ("target", "export_sample_format"):
        if not isinstance(parameters[field], str) or not parameters[field]:
            raise ConformanceError(f"v2 parameters.{field} must be non-empty text")
    for field, low, high in (("bpm", 20, 400), ("bars", 1, 64),
                             ("variations", 1, 32), ("sample_rate", 8000, 384000)):
        value = parameters[field]
        if isinstance(value, bool) or not isinstance(value, int) or not low <= value <= high:
            raise ConformanceError(f"v2 parameters.{field} must be an integer in {low}..{high}")
    expected_count = parameters["variations"] * (
        8 if parameters["target"] == "One-Shot Kit" else 1
    )
    if len(files) != expected_count or not 1 <= len(files) <= 256:
        raise ConformanceError(
            f"v2 manifest must contain exactly {expected_count} files for the requested target"
        )
    for index, item in enumerate(files):
        if not isinstance(item, dict):
            raise ConformanceError(f"v2 files[{index}] must be an object")
        required = {
            "file", "peak", "rms", "crest_db", "sample_rate", "sample_format",
            "bit_depth", "true_peak_dbtp", "variation", "dither"
        }
        if not required.issubset(item):
            raise ConformanceError(
                f"v2 files[{index}] is missing fields: {sorted(required - set(item))}"
            )


def _read_profile(path: Path) -> dict[str, Any]:
    profile = _load_json(path, "conformance profile")
    if profile.get("schema") != "ventusample.industry-profile.v1":
        raise ConformanceError("profile schema must be ventusample.industry-profile.v1")
    required = {
        "profile_id", "allowed_audio_formats", "allowed_sample_rates_hz",
        "required_channels", "max_assets", "max_file_bytes", "max_pack_bytes",
        "full_scale_run_block_threshold", "dc_offset_warning_linear",
        "dc_offset_block_linear", "mono_correlation_warning_floor",
        "mono_fold_down_warning_floor", "max_loop_edge_jump_linear",
        "manifest_metric_tolerance",
    }
    missing = required - set(profile)
    if missing:
        raise ConformanceError(f"profile is missing fields: {sorted(missing)}")
    return profile


def audit_pack(
    pack_dir: Path,
    manifest_path: Path,
    profile_path: Path,
    rights_path: Path | None = None,
) -> dict[str, Any]:
    report: dict[str, Any] = {
        "schema": "ventusample.industry-conformance-report.v1",
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "pack_directory": pack_dir.name,
        "status": "BLOCKED",
        "technical_status": "BLOCKED",
        "commercial_release_eligible": False,
        "profile": None,
        "manifest": None,
        "file_reports": [],
        "issues": [],
        "summary": {"files": 0, "passed": 0, "blocked": 0, "warnings": 0},
    }
    try:
        root = pack_dir.resolve(strict=True)
        if not root.is_dir():
            raise ConformanceError("pack directory is not a directory")
        profile = _read_profile(profile_path)
        report["profile"] = profile["profile_id"]
        if manifest_path.is_absolute():
            manifest_file = manifest_path.resolve(strict=True)
        else:
            manifest_file = (root / manifest_path).resolve(strict=True)
        manifest_file.relative_to(root)
        pack = _load_json(manifest_file, "pack manifest")
        pack_schema = pack.get("schema")
        if pack_schema not in {"ventusample.pack.v2", "ventusample.pack.v3"}:
            raise ConformanceError("industry profile requires ventusample.pack.v2 or .v3")
        if pack_schema == "ventusample.pack.v2":
            _validate_native_v2_manifest(pack)
            report["manifest"] = {
                "schema": pack_schema,
                "generator": pack.get("generator"),
                "declared_files": len(pack.get("files", [])),
                "audit": "native_generator_v2_contract_passed",
            }
        else:
            try:
                from ventusample_pack_audit import ventusample_metrics
            except ImportError:
                ventusample_metrics = None
            if ventusample_metrics is not None:
                try:
                    manifest_metrics = ventusample_metrics(pack)
                    report["manifest"] = {
                        "schema": pack_schema,
                        "generator": pack.get("generator"),
                        "declared_files": len(pack.get("files", [])),
                        "audit": "existing_ventusample_pack_audit_passed",
                        "metric_dimensions": len(manifest_metrics),
                    }
                except (TypeError, ValueError, KeyError) as exc:
                    raise ConformanceError(f"existing pack audit rejected manifest: {exc}") from exc
            else:
                report["manifest"] = {
                    "schema": pack_schema,
                    "declared_files": len(pack.get("files", [])),
                    "audit": "metadata_audit_module_unavailable",
                }
                _issue(
                    report, "MANIFEST-AUDITOR-UNAVAILABLE", "warning",
                    "The existing VentuSample pack auditor could not be imported.",
                    "Run this tool from the repository checkout with tools/ on the Python path.",
                )
        if pack.get("loudness_standard") == "ITU-R BS.1770-5":
            _issue(
                report, "LOUDNESS-STANDARD-SUPERSEDED", "info",
                "The manifest records ITU-R BS.1770-5; BS.1770-6 is the current in-force edition as of 2026-12-30.",
                "Do not use this legacy field as evidence of BS.1770-6 or broadcast conformance. Sample-pack delivery does not require a LUFS target.",
            )

        parameters = pack.get("parameters")
        files = pack.get("files")
        if not isinstance(parameters, dict) or not isinstance(files, list):
            raise ConformanceError("manifest parameters and files must be an object and array")

        audio_format_map = {
            "wav_pcm16_stereo": ("pcm", 16, "pcm16"),
            "wav_pcm24_stereo": ("pcm", 24, "pcm24"),
            "wav_float32_stereo": ("float", 32, "float32"),
        }
        audio_format = pack.get("audio_format")
        if audio_format not in audio_format_map:
            raise ConformanceError(f"unsupported pack audio_format: {audio_format!r}")
        expected_encoding, expected_bits, expected_label = audio_format_map[audio_format]
        if parameters.get("export_sample_format") != expected_label:
            raise ConformanceError(
                "parameters.export_sample_format does not agree with pack audio_format"
            )
        if audio_format not in profile["allowed_audio_formats"]:
            _issue(
                report, "FORMAT-NOT-APPROVED", "block",
                f"{audio_format} is valid pack metadata but is not approved by profile {profile['profile_id']}.",
                "Export as a profile-approved WAV format (PCM24 is the default delivery target).",
            )

        if len(files) < 1 or len(files) > profile["max_assets"]:
            raise ConformanceError("manifest asset count is outside the profile limit")
        rate = parameters.get("sample_rate")
        if isinstance(rate, bool) or not isinstance(rate, int):
            raise ConformanceError("parameters.sample_rate must be an integer")
        if rate not in profile["allowed_sample_rates_hz"]:
            _issue(
                report, "SAMPLE-RATE-NOT-APPROVED", "block",
                f"{rate} Hz is outside the sample-pack profile.",
                "Render at 44.1, 48 or 96 kHz for the current profile.",
            )
        if rate != 48_000:
            _issue(
                report, "SAMPLE-RATE-NOT-PREFERRED", "info",
                f"{rate} Hz is supported; 48 kHz is the preferred default, not a universal requirement.",
                "Keep the source rate when it is already appropriate; do not upsample merely to increase the number.",
            )
        target = parameters.get("target")
        bpm = parameters.get("bpm")
        bars = parameters.get("bars")
        if target != "One-Shot Kit":
            if not isinstance(bpm, int) or isinstance(bpm, bool) or not 20 <= bpm <= 400:
                raise ConformanceError("loop target requires a valid BPM in the manifest")
            if not isinstance(bars, int) or isinstance(bars, bool) or not 1 <= bars <= 64:
                raise ConformanceError("loop target requires a valid bar count in the manifest")

        filenames: set[str] = set()
        total_bytes = 0
        file_failures = 0
        for item in files:
            if not isinstance(item, dict):
                raise ConformanceError("every manifest file entry must be an object")
            filename = item.get("file")
            if not isinstance(filename, str) or filename.casefold() in {
                name.casefold() for name in filenames
            }:
                raise ConformanceError(f"missing or duplicate file name: {filename!r}")
            filenames.add(filename)
            try:
                asset_path = _safe_asset_path(root, filename)
                if asset_path.stat().st_size > profile["max_file_bytes"]:
                    raise ConformanceError("asset exceeds profile per-file size limit")
                total_bytes += asset_path.stat().st_size
                if total_bytes > profile["max_pack_bytes"]:
                    raise ConformanceError("pack exceeds profile total size limit")
                media = inspect_wav(asset_path)
                if media["channels"] != profile["required_channels"]:
                    raise ConformanceError(
                        f"expected {profile['required_channels']} channel(s), found {media['channels']}"
                    )
                if media["sample_rate_hz"] != rate:
                    raise ConformanceError(
                        f"manifest declares {rate} Hz but WAV header contains {media['sample_rate_hz']} Hz"
                    )
                if media["encoding"] != expected_encoding or media["sample_width_bits"] != expected_bits:
                    raise ConformanceError(
                        f"manifest declares {expected_label} but WAV header is "
                        f"{media['encoding']}{media['sample_width_bits']}"
                    )
                if media["sample_rate_hz"] not in profile["allowed_sample_rates_hz"]:
                    raise ConformanceError("WAV sample rate is not approved by the delivery profile")
                if pack_schema == "ventusample.pack.v2":
                    if item.get("sample_rate") != rate:
                        raise ConformanceError("v2 file metadata sample_rate differs from pack parameters")
                    if item.get("sample_format") != expected_label:
                        raise ConformanceError("v2 file metadata sample_format differs from audio_format")
                    if item.get("bit_depth") != expected_bits:
                        raise ConformanceError("v2 file metadata bit_depth differs from audio_format")
                    if item.get("dither") not in {"off", "tpdf"}:
                        raise ConformanceError("v2 file metadata dither must be off or tpdf")
                    if isinstance(item.get("variation"), bool) or not isinstance(item.get("variation"), int):
                        raise ConformanceError("v2 file variation must be an integer")
                    if not 1 <= item["variation"] <= parameters["variations"]:
                        raise ConformanceError("v2 file variation is outside the declared variation count")
                quality_gate = item.get("quality_gate")
                if isinstance(quality_gate, dict) and quality_gate.get("passed") is False:
                    raise ConformanceError("generator Sample Quality Gate marked this asset as failed")

                tolerance = float(profile["manifest_metric_tolerance"])
                for field, measured in (
                    ("peak", media["sample_peak_linear"]),
                    ("rms", media["sample_rms_linear"]),
                ):
                    declared = item.get(field)
                    if isinstance(declared, bool) or not isinstance(declared, (int, float)):
                        raise ConformanceError(f"manifest field {field!r} must be numeric")
                    if not math.isfinite(float(declared)) or abs(float(declared) - measured) > tolerance:
                        raise ConformanceError(
                            f"manifest {field}={declared!r} does not match measured value {measured:.6f}"
                        )
                declared_tp = item.get("true_peak_dbtp")
                if isinstance(declared_tp, bool) or not isinstance(declared_tp, (int, float)):
                    raise ConformanceError("manifest true_peak_dbtp must be numeric")
                if not math.isfinite(float(declared_tp)) or not -300.0 <= float(declared_tp) <= 24.0:
                    raise ConformanceError("manifest true_peak_dbtp is outside its valid numeric range")

                file_report = {
                    "file": filename,
                    "status": "PASS",
                    "sha256": media["sha256"],
                    "size_bytes": media["size_bytes"],
                    "format": f"{media['encoding']}{media['sample_width_bits']}",
                    "channels": media["channels"],
                    "sample_rate_hz": media["sample_rate_hz"],
                    "frames": media["frames"],
                    "duration_seconds": round(media["duration_seconds"], 6),
                    "sample_peak_dbfs": round(
                        20.0 * math.log10(media["sample_peak_linear"]), 4
                    ) if media["sample_peak_linear"] > 0 else -120.0,
                    "sample_rms_dbfs": round(
                        20.0 * math.log10(media["sample_rms_linear"]), 4
                    ) if media["sample_rms_linear"] > 0 else -120.0,
                    "max_abs_dc_offset": media["max_abs_dc_offset"],
                    "full_scale_sample_count": media["full_scale_sample_count"],
                    "maximum_full_scale_run": media["maximum_full_scale_run"],
                    "stereo": media["stereo"],
                    "loop_edge_jump_linear": media["loop_edge_jump_linear"],
                    "generator_true_peak_metadata_dbtp": float(declared_tp),
                    "true_peak_status": "generator_estimate_only",
                }
                if media["full_scale_sample_count"]:
                    severity = (
                        "block" if media["maximum_full_scale_run"] >=
                        profile["full_scale_run_block_threshold"] else "warning"
                    )
                    _issue(
                        report, "AUDIO-FULL-SCALE-SAMPLES", severity,
                        f"{media['full_scale_sample_count']} sample(s) reach digital full scale.",
                        "Inspect the source and limiter; remove clipped plateaus rather than lowering the final file gain.",
                        filename,
                    )
                    if severity == "block":
                        file_report["status"] = "BLOCKED"
                dc = media["max_abs_dc_offset"]
                if dc > profile["dc_offset_block_linear"]:
                    _issue(
                        report, "AUDIO-DC-OFFSET-BLOCK", "block",
                        f"Maximum channel DC offset {dc:.6f} exceeds the hard profile limit.",
                        "Correct DC offset on a separate working copy and re-run the gate.",
                        filename,
                    )
                    file_report["status"] = "BLOCKED"
                elif dc > profile["dc_offset_warning_linear"]:
                    _issue(
                        report, "AUDIO-DC-OFFSET-WARNING", "warning",
                        f"Maximum channel DC offset {dc:.6f} exceeds the warning threshold.",
                        "Run deterministic waveform and low-frequency-tail diagnostics; do not blindly high-pass every sound.",
                        filename,
                    )
                stereo = media["stereo"]
                if stereo and stereo["correlation"] is not None:
                    if (
                        stereo["correlation"] < profile["mono_correlation_warning_floor"]
                        and stereo["mono_fold_down_rms_ratio"] < profile["mono_fold_down_warning_floor"]
                    ):
                        _issue(
                            report, "AUDIO-MONO-COMPATIBILITY", "warning",
                            "The stereo signal loses substantial energy on mono fold-down.",
                            "Measure polarity, side level and phase against a mono reference; retain intentional wide effects when the fold-down remains within profile.",
                            filename,
                        )
                if (
                    target != "One-Shot Kit"
                    and media["loop_edge_jump_linear"] is not None
                    and media["loop_edge_jump_linear"] > profile["max_loop_edge_jump_linear"]
                ):
                    _issue(
                        report, "LOOP-BOUNDARY-DISCONTINUITY", "warning",
                        f"Last-to-first sample jump is {media['loop_edge_jump_linear']:.4f} full scale.",
                        "Audition the loop boundary and use a musically appropriate tail/fade or zero-crossing edit.",
                        filename,
                    )
                if target != "One-Shot Kit":
                    expected_frames = rate * 60.0 / bpm * 4.0 * bars
                    if abs(media["frames"] - expected_frames) > 1.0:
                        _issue(
                            report, "LOOP-DURATION-MISMATCH", "block",
                            f"Rendered frame count {media['frames']} differs from the declared {bars}-bar duration ({expected_frames:.2f}).",
                            "Correct BPM, bar count or render length before delivery.",
                            filename,
                        )
                        file_report["status"] = "BLOCKED"
                report["file_reports"].append(file_report)
                if file_report["status"] == "BLOCKED":
                    file_failures += 1
            except (OSError, ConformanceError, ValueError, struct.error) as exc:
                file_failures += 1
                report["file_reports"].append({
                    "file": filename,
                    "status": "BLOCKED",
                    "error": str(exc),
                })
                _issue(
                    report, "AUDIO-FILE-INVALID", "block",
                    str(exc), "Regenerate or repair the asset and validate the exported bytes again.",
                    filename,
                )

        actual_wavs = {
            child.name for child in root.iterdir()
            if child.is_file() and child.suffix.casefold() == ".wav"
        }
        if {name.casefold() for name in actual_wavs} != {name.casefold() for name in filenames}:
            missing = sorted(name for name in filenames if name.casefold() not in {
                actual.casefold() for actual in actual_wavs
            })
            extra = sorted(name for name in actual_wavs if name.casefold() not in {
                declared.casefold() for declared in filenames
            })
            _issue(
                report, "PACK-FILE-SET-MISMATCH", "block",
                f"Manifest/WAV file set differs (missing={missing}, unlisted={extra}).",
                "Regenerate the manifest or remove unlisted WAV files; a release pack must be deterministic and complete.",
            )
            file_failures += 1

        rights_ok = _check_rights(
            report, rights_path, filenames, str(pack.get("source_sample", "")).strip()
        )
        report["summary"]["files"] = len(files)
        report["summary"]["passed"] = sum(
            1 for item in report["file_reports"] if item["status"] == "PASS"
        )
        report["summary"]["blocked"] = file_failures
        report["summary"]["warnings"] = sum(
            1 for issue in report["issues"] if issue["severity"] == "warning"
        )
        has_block = file_failures > 0 or any(
            issue["severity"] in {"block", "warning"} for issue in report["issues"]
        )
        report["technical_status"] = "BLOCKED" if has_block else "PASS"
        report["commercial_release_eligible"] = (
            not has_block and rights_ok and report["summary"]["files"] > 0
        )
        report["status"] = "PASS" if report["commercial_release_eligible"] else "BLOCKED"
        report["measurement_boundary"] = {
            "true_peak": "Manifest value is an internal generator estimate; this gate does not certify ITU-R BS.1770-6 true peak.",
            "loudness": "No LUFS target is imposed on sample assets or one-shots.",
            "artistic_quality": "Not machine-certifiable by this technical gate.",
            "rights": "Commercial readiness relies on machine-readable provenance metadata; this is not a legal opinion or independent ownership adjudication.",
        }
    except (OSError, ConformanceError, ValueError, TypeError, KeyError) as exc:
        _issue(
            report, "PACK-AUDIT-FAILED", "block",
            str(exc), "Correct the manifest/profile/path issue and run the conformance gate again.",
        )
        report["status"] = "BLOCKED"
        report["technical_status"] = "BLOCKED"
    report["reaper_policy_projection"] = [
        report["status"],
        report["technical_status"],
        report["commercial_release_eligible"],
        report["summary"]["blocked"],
        report["summary"]["warnings"],
        report.get("rights_attestation", {}).get("status", "missing"),
    ]
    return report


def main(argv: list[str] | None = None) -> int:
    repo_root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(
        description="VentuSample 2026 sample-pack delivery and interoperability gate"
    )
    parser.add_argument("pack_dir", type=Path, help="directory containing the exported pack")
    parser.add_argument(
        "--manifest", type=Path, default=Path("ventusample_manifest.json"),
        help="pack v3 manifest relative to pack_dir (default: ventusample_manifest.json)",
    )
    parser.add_argument(
        "--profile", type=Path,
        default=repo_root / "profiles" / "industry-2026.sample-pack.v1.json",
        help="versioned delivery profile JSON",
    )
    parser.add_argument(
        "--rights-attestation", type=Path,
        help="user-supplied rights attestation; required for commercial_release_eligible=true",
    )
    parser.add_argument("--report", type=Path, help="write JSON report to this path")
    args = parser.parse_args(argv)

    report = audit_pack(
        args.pack_dir, args.manifest, args.profile, args.rights_attestation
    )
    rendered = json.dumps(report, ensure_ascii=False, indent=2, allow_nan=False) + "\n"
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        temporary = args.report.with_suffix(args.report.suffix + ".tmp")
        temporary.write_text(rendered, encoding="utf-8")
        temporary.replace(args.report)
    print(rendered, end="")
    return 0 if report["status"] == "PASS" else 2


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Validate generated PCM16/v2 and high-resolution/v3 pack fixtures."""
from __future__ import annotations

import json
import math
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIXTURE_ROOT = Path(tempfile.gettempdir()) / "ventusample-tests"
FIXTURES = {
    "pcm16": ("pack", "ventusample.pack.v2.schema.json"),
    "pcm24": ("pack24", "ventusample.pack.v3.schema.json"),
    "float32": ("pack-float32", "ventusample.pack.v3.schema.json"),
}


def main() -> int:
    format_name = sys.argv[1] if len(sys.argv) > 1 else "pcm16"
    if format_name not in FIXTURES:
        raise ValueError(f"unsupported generated fixture format: {format_name}")
    directory_name, schema_name = FIXTURES[format_name]
    fixture = FIXTURE_ROOT / directory_name
    schema = json.loads((ROOT / "schemas" / schema_name).read_text(encoding="utf-8"))
    pack = json.loads((fixture / "ventusample_manifest.json").read_text(encoding="utf-8"))
    file_schema = schema["properties"]["files"]["items"]
    file_properties = file_schema["properties"]
    required_file_keys = set(file_schema["required"])
    assert pack["schema"] == schema["properties"]["schema"]["const"]
    audio_format_rule = schema["properties"]["audio_format"]
    if "const" in audio_format_rule:
        assert pack["audio_format"] == audio_format_rule["const"]
    else:
        assert pack["audio_format"] in audio_format_rule["enum"]
    assert pack["measurement_basis"] in schema["properties"]["measurement_basis"]["enum"]
    assert pack["loudness_standard"] == schema["properties"]["loudness_standard"]["const"]
    assert ("mastering_options" in pack) == ("mastering_algorithm" in pack)
    if "mastering_options" in pack:
        option_schema = schema["properties"]["mastering_options"]
        options = pack["mastering_options"]
        assert pack["mastering_algorithm"] == schema["properties"]["mastering_algorithm"]["const"]
        assert set(option_schema["required"]) == set(options)
        for key, value in options.items():
            rule = option_schema["properties"][key]
            if "minimum" in rule: assert value >= rule["minimum"], (key, value)
            if "maximum" in rule: assert value <= rule["maximum"], (key, value)
            if "enum" in rule: assert value in rule["enum"], (key, value)
    params = pack["parameters"]
    expected_formats = {
        "PCM16": ("wav_pcm16_stereo", 1, 16),
        "PCM24": ("wav_pcm24_stereo", 1, 24),
        "Float32": ("wav_float32_stereo", 3, 32),
    }
    expected_format, expected_code, expected_bits = expected_formats[params["export_sample_format"]]
    assert pack["audio_format"] == expected_format
    parameter_schema = schema["properties"]["parameters"]
    required_parameters = set(parameter_schema["required"])
    assert required_parameters.issubset(params), (required_parameters - set(params))
    assert set(params).issubset(parameter_schema["properties"]), "manifest contains an unknown parameter"
    for key, value in params.items():
        rule = parameter_schema["properties"][key]
        if "minimum" in rule:
            assert value >= rule["minimum"], (key, value)
        if "maximum" in rule:
            assert value <= rule["maximum"], (key, value)
        if "enum" in rule:
            assert value in rule["enum"], (key, value)
        if rule.get("type") == "boolean":
            assert isinstance(value, bool), (key, value)
    assert pack["source_sample"] == "single.wav"
    assert 1 <= len(pack["files"]) <= schema["properties"]["files"]["maxItems"]
    file_schema = schema["properties"]["files"]["items"]
    file_properties = file_schema["properties"]
    required_file_fields = set(file_schema["required"])
    allowed_file_fields = set(file_properties)
    for entry in pack["files"]:
        assert required_file_fields.issubset(entry), (required_file_fields - set(entry))
        assert set(entry).issubset(allowed_file_fields), (set(entry) - allowed_file_fields)
        wav_path = fixture / entry["file"]
        assert wav_path.is_file()
        with wav_path.open("rb") as wav_file:
            header = wav_file.read(36)
        assert len(header) == 36, "WAV format header must be complete"
        read16 = lambda offset: header[offset] | (header[offset + 1] << 8)
        expected_format = {
            "wav_pcm16_stereo": (1, 16),
            "wav_pcm24_stereo": (1, 24),
            "wav_float32_stereo": (3, 32),
        }[pack["audio_format"]]
        assert (read16(20), read16(34)) == expected_format, (
            "manifest audio_format must agree with the physical WAV encoding"
        )
        assert math.isfinite(entry["peak"]) and 0 <= entry["peak"] <= 1
        assert math.isfinite(entry["rms"]) and 0 <= entry["rms"] <= 1
        assert math.isfinite(entry["crest_db"]) and entry["crest_db"] >= 0
        integrated_lufs = entry.get("integrated_lufs")
        if integrated_lufs is not None:
            rule = file_properties["integrated_lufs"]
            assert isinstance(integrated_lufs, (int, float)) and not isinstance(integrated_lufs, bool)
            assert math.isfinite(integrated_lufs)
            assert rule["minimum"] <= integrated_lufs <= rule["maximum"]
        if "mastering" in entry:
            mastering_schema = file_properties["mastering"]
            mastering_report = entry["mastering"]
            assert set(mastering_schema["required"]) == set(mastering_report)
            for key, value in mastering_report.items():
                rule = mastering_schema["properties"][key]
                assert isinstance(value, (int, float)) and not isinstance(value, bool)
                assert math.isfinite(value)
                if "minimum" in rule: assert value >= rule["minimum"], (key, value)
                if "maximum" in rule: assert value <= rule["maximum"], (key, value)
        for channel_key in ("left_rms", "right_rms"):
            if channel_key in entry:
                value = entry[channel_key]
                assert isinstance(value, (int, float)) and not isinstance(value, bool)
                channel_limit = file_properties[channel_key].get("maximum", 1)
                assert math.isfinite(value) and 0 <= value <= channel_limit
        if "stereo_correlation" in entry:
            value = entry["stereo_correlation"]
            assert isinstance(value, (int, float)) and not isinstance(value, bool)
            assert math.isfinite(value) and -1 <= value <= 1
        if "dither" in entry:
            assert entry["dither"] in ("off", "tpdf")
        if "dither_seed" in entry:
            assert isinstance(entry["dither_seed"], int) and 0 <= entry["dither_seed"] <= 4294967295
        if "normalized" in entry:
            assert isinstance(entry["normalized"], bool)
        if "normalization_skipped_silence" in entry:
            assert isinstance(entry["normalization_skipped_silence"], bool)
        assert entry["musical_key"] is None or isinstance(entry["musical_key"], str)
        assert entry["scale"] is None or isinstance(entry["scale"], str)
        assert entry["mode_family"] in (None, "major", "minor", "modal", "pitched_note")
    print("Generated " + format_name + " pack fixture matches " + pack["schema"] + " schema and WAV header.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

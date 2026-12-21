#!/usr/bin/env python3
"""Validate a pack emitted by the C++ integration test against the v1 schema shape."""
from __future__ import annotations

import json
import math
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIXTURE = Path(tempfile.gettempdir()) / "ventusample-tests" / "pack"


def main() -> int:
    schema = json.loads((ROOT / "schemas/ventusample.pack.v2.schema.json").read_text(encoding="utf-8"))
    pack = json.loads((FIXTURE / "ventusample_manifest.json").read_text(encoding="utf-8"))
    assert pack["schema"] == schema["properties"]["schema"]["const"]
    assert pack["audio_format"] == schema["properties"]["audio_format"]["const"]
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
    parameter_schema = schema["properties"]["parameters"]
    assert set(parameter_schema["required"]) == set(params), (set(parameter_schema["required"]) - set(params), set(params) - set(parameter_schema["required"]))
    for key, rule in parameter_schema["properties"].items():
        value = params[key]
        if "minimum" in rule:
            assert value >= rule["minimum"], (key, value)
        if "maximum" in rule:
            assert value <= rule["maximum"], (key, value)
        if "enum" in rule:
            assert value in rule["enum"], (key, value)
        if rule.get("type") == "boolean":
            assert isinstance(value, bool), (key, value)
    assert pack["source_sample"] == "single.wav"
    file_schema = schema["properties"]["files"]["items"]
    file_properties = file_schema["properties"]
    required_file_fields = set(file_schema["required"])
    allowed_file_fields = set(file_properties)
    assert 1 <= len(pack["files"]) <= schema["properties"]["files"]["maxItems"]
    file_schema = schema["properties"]["files"]["items"]
    file_properties = file_schema["properties"]
    required_file_keys = set(file_schema["required"])
    allowed_file_keys = set(file_properties)
    for entry in pack["files"]:
        assert required_file_fields <= set(entry), required_file_fields - set(entry)
        assert set(entry) <= allowed_file_fields, set(entry) - allowed_file_fields
        assert (FIXTURE / entry["file"]).is_file()
        assert math.isfinite(entry["peak"]) and 0 <= entry["peak"] <= 1
        assert math.isfinite(entry["rms"]) and 0 <= entry["rms"] <= 1
        assert math.isfinite(entry["crest_db"]) and 0 <= entry["crest_db"] <= 100
        inter_sample_peak = entry.get("inter_sample_peak_estimate")
        if inter_sample_peak is not None:
            assert isinstance(inter_sample_peak, (int, float)) and not isinstance(inter_sample_peak, bool)
            assert math.isfinite(inter_sample_peak) and inter_sample_peak >= file_properties["inter_sample_peak_estimate"]["minimum"]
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
        for key in ("left_rms", "right_rms"):
            if key in entry:
                assert math.isfinite(entry[key]) and 0 <= entry[key] <= 1, (key, entry[key])
        if "stereo_correlation" in entry:
            assert math.isfinite(entry["stereo_correlation"])
            assert -1 <= entry["stereo_correlation"] <= 1
        if "dither" in entry:
            assert entry["dither"] in ("off", "tpdf")
        if "dither_seed" in entry:
            assert isinstance(entry["dither_seed"], int) and 0 <= entry["dither_seed"] <= 4294967295
        if "normalized" in entry:
            assert isinstance(entry["normalized"], bool)
        if "normalization_skipped_silence" in entry:
            assert isinstance(entry["normalization_skipped_silence"], bool)
        if "musical_key" in entry:
            assert entry["musical_key"] is None or isinstance(entry["musical_key"], str)
        if "scale" in entry:
            assert entry["scale"] is None or isinstance(entry["scale"], str)
        if "mode_family" in entry:
            assert entry["mode_family"] in (None, "major", "minor", "modal", "pitched_note")
        if "stochastic_routes" in entry:
            routes = entry["stochastic_routes"]
            assert isinstance(routes, list) and len(routes) <= 8
            assert all(isinstance(route, str) and 0 < len(route) <= 512 for route in routes)
    print("Generated pack fixture matches ventusample.pack.v2 schema shape.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

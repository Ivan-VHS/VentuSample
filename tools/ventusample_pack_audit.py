"""Validate and compare VentuSample pack manifests without opening media files.

The audit uses the manifest's bounded numeric metadata. It never reads,
modifies, uploads or attempts to play the referenced assets.
"""
from __future__ import annotations

import hashlib
import json
import math
from collections.abc import Mapping
from pathlib import PurePosixPath
from typing import Any


VENTUSAMPLE_PACK_SCHEMA = "ventusample.pack.v1"
VENTUSAMPLE_PACK_V3_SCHEMA = "ventusample.pack.v3"
VENTUSAMPLE_PACK_COMPARISON_SCHEMA = "ventusample.pack-comparison.v1"
MAX_PACK_FILES = 256

_TOP_LEVEL_FIELDS = {"schema", "generator", "audio_format", "parameters", "source_sample", "files"}
_PARAMETER_FIELDS = {
    "style", "target", "bpm", "key", "scale", "bars", "variations",
    "swing_percent", "density_percent", "grit_percent", "saturation_percent",
    "stereo_percent", "high_pass_hz", "low_pass_hz", "snare_offset_ms",
    "bus_compression_ratio", "triplet_rolls", "micro_humanize", "vinyl_dust",
    "seed", "sample_rate", "sampler", "timbre", "source_mix_percent",
    "source_pitch_semitones",
}
_FILE_FIELDS = {"file", "peak", "rms", "crest_db", "variation"}
_STYLES = {
    "Boom Bap", "East Coast", "Harlem Dip-Trap", "G-Unit", "Modern Trap",
    "Atlanta Trap", "UK Drill", "UK Grime", "Memphis", "Jazz Rap",
    "G-Funk", "Boom Trap", "Cripple Trill", "Billionaire Golden Era",
}
_TARGETS = {"Full Loop", "Melody", "Drums", "Bass", "One-Shot Kit"}
_KEYS = {"C", "Csharp", "D", "Dsharp", "E", "F", "Fsharp", "G", "Gsharp", "A", "Asharp", "B"}
_SCALES = {"Natural Minor", "Harmonic Minor", "Dorian", "Phrygian", "Major", "Minor Pentatonic"}
_SAMPLERS = {"Clean", "MPC 2500", "MPC 3000XL", "MPC 5000"}
_TIMBRES = {"Keys", "Bell", "Pluck", "Organ", "Brass", "Strings", "Procedural"}
_SAMPLE_RATES = {22050, 44100, 48000, 96000}


def _integer(value: Any, name: str, minimum: int, maximum: int) -> int:
    if isinstance(value, bool) or not isinstance(value, int):
        raise TypeError(f"{name} must be a whole number")
    if not minimum <= value <= maximum:
        raise ValueError(f"{name} must be between {minimum} and {maximum}")
    return value


def _real(value: Any, name: str, minimum: float, maximum: float) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise TypeError(f"{name} must be a real number")
    result = float(value)
    if not math.isfinite(result) or not minimum <= result <= maximum:
        raise ValueError(f"{name} must be finite and between {minimum} and {maximum}")
    return result


def _choice(value: Any, name: str, options: set[str]) -> str:
    if not isinstance(value, str) or value not in options:
        raise ValueError(f"{name} must be one of the supported VentuSample values")
    return value


def _safe_filename(value: Any, name: str) -> str:
    if not isinstance(value, str) or not value or len(value) > 255:
        raise ValueError(f"{name} must be non-empty filename text of at most 255 characters")
    if value in {".", ".."} or "/" in value or "\\" in value or PurePosixPath(value).name != value:
        raise ValueError(f"{name} must be a simple relative filename, not a path")
    if any(ord(character) < 32 for character in value):
        raise ValueError(f"{name} cannot contain control characters")
    return value


def _canonicalize_v3_pack(pack: Mapping[str, Any]) -> dict[str, Any]:
    """Validate the v3 export contract, then project stable fields into audit v1 metrics."""
    required_top = _TOP_LEVEL_FIELDS
    optional_top = {
        "measurement_basis", "loudness_standard", "mastering_algorithm",
        "mastering_options", "stochastic_enabled", "stochastic_intensity_percent",
        "stochastic_trigger_mode", "living_enhancement", "procedural_instrument",
        "instrument_engine", "production_quality_profile",
    }
    keys = set(pack)
    missing = required_top - keys
    extra = keys - required_top - optional_top
    if missing or extra:
        raise ValueError(
            "VentuSample v3 fields are invalid; "
            f"missing={sorted(missing)}, extra={sorted(extra)}"
        )
    if pack.get("schema") != VENTUSAMPLE_PACK_V3_SCHEMA:
        raise ValueError(f"VentuSample pack schema must be {VENTUSAMPLE_PACK_V3_SCHEMA}")

    audio_formats = {
        "wav_pcm16_stereo": ("pcm16", 16),
        "wav_pcm24_stereo": ("pcm24", 24),
        "wav_float32_stereo": ("float32", 32),
    }
    audio_format = pack.get("audio_format")
    if audio_format not in audio_formats:
        raise ValueError("VentuSample v3 audio_format must describe PCM16, PCM24 or Float32 stereo WAV")
    expected_format, expected_depth = audio_formats[audio_format]

    parameters = pack.get("parameters")
    if not isinstance(parameters, Mapping):
        raise TypeError("VentuSample v3 parameters must be an object")
    required_parameters = _PARAMETER_FIELDS | {
        "source_chop_steps", "musical_key", "mode_family",
        "export_sample_format", "tpdf_dither", "mastering_enabled",
        "mastering_oversampling", "studio_maximum_quality_enabled",
    }
    if set(parameters) != required_parameters:
        raise ValueError("VentuSample v3 parameters must contain the complete versioned parameter snapshot")
    if parameters.get("export_sample_format") != expected_format:
        raise ValueError("VentuSample v3 audio_format and export_sample_format must agree")
    if not isinstance(parameters.get("tpdf_dither"), bool):
        raise TypeError("VentuSample v3 parameters.tpdf_dither must be boolean")
    if not isinstance(parameters.get("mastering_enabled"), bool):
        raise TypeError("VentuSample v3 parameters.mastering_enabled must be boolean")
    if not isinstance(parameters.get("studio_maximum_quality_enabled"), bool):
        raise TypeError("VentuSample v3 parameters.studio_maximum_quality_enabled must be boolean")
    _integer(parameters.get("mastering_oversampling"), "parameters.mastering_oversampling", 2, 8)
    if parameters["mastering_oversampling"] not in {2, 4, 8}:
        raise ValueError("parameters.mastering_oversampling must be 2, 4 or 8")
    _integer(parameters.get("source_chop_steps"), "parameters.source_chop_steps", 4, 32)
    if parameters["source_chop_steps"] not in {4, 8, 16, 32}:
        raise ValueError("parameters.source_chop_steps must be 4, 8, 16 or 32")
    if not isinstance(parameters.get("musical_key"), str) or not isinstance(parameters.get("mode_family"), str):
        raise TypeError("VentuSample v3 tonal metadata must be strings")
    sample_rate = _integer(parameters.get("sample_rate"), "parameters.sample_rate", 22050, 96000)
    if sample_rate not in _SAMPLE_RATES:
        raise ValueError("parameters.sample_rate must be one of 22050, 44100, 48000 or 96000")

    production_profile = pack.get("production_quality_profile")
    if production_profile is not None:
        if not isinstance(production_profile, Mapping):
            raise TypeError("VentuSample v3 production_quality_profile must be an object")
        if production_profile.get("id") != "ventu.maximum-studio-quality.v1":
            raise ValueError("VentuSample v3 production quality profile id is unsupported")
        if production_profile.get("enabled") is not True:
            raise ValueError("VentuSample v3 production quality profile must be enabled")
        if production_profile.get("quality_audit") != "automatic-remediation-and-remeasurement":
            raise ValueError("VentuSample v3 production profile must use automatic remediation")
        if production_profile.get("release_gate") != "pass-or-blocked":
            raise ValueError("VentuSample v3 release gate must be binary")
        if production_profile.get("human_review") is not False:
            raise ValueError("VentuSample v3 cannot enable human review")
        if not isinstance(production_profile.get("deterministic"), bool):
            raise TypeError("VentuSample v3 deterministic flag must be boolean")

    files = pack.get("files")
    if not isinstance(files, list) or not 1 <= len(files) <= MAX_PACK_FILES:
        raise ValueError(f"VentuSample v3 files must contain 1..{MAX_PACK_FILES} records")
    for index, item in enumerate(files):
        if not isinstance(item, Mapping):
            raise TypeError(f"VentuSample v3 files[{index}] must be an object")
        for field in ("file", "peak", "rms", "crest_db", "variation", "sample_rate",
                      "sample_format", "bit_depth", "true_peak_dbtp",
                      "signal_quality", "automatic_remediation"):
            if field not in item:
                raise ValueError(f"VentuSample v3 files[{index}] is missing {field}")
        _safe_filename(item["file"], f"VentuSample v3 files[{index}].file")
        if not item["file"].lower().endswith(".wav"):
            raise ValueError(f"VentuSample v3 files[{index}].file must use the .wav extension")
        file_rate = _integer(item["sample_rate"], f"files[{index}].sample_rate", 22050, 96000)
        if file_rate != sample_rate:
            raise ValueError(f"VentuSample v3 files[{index}].sample_rate must match the render sample rate")
        if item["sample_format"] != expected_format:
            raise ValueError(f"VentuSample v3 files[{index}].sample_format must match the pack format")
        if _integer(item["bit_depth"], f"files[{index}].bit_depth", 16, 32) != expected_depth:
            raise ValueError(f"VentuSample v3 files[{index}].bit_depth must match the pack format")
        _real(item["true_peak_dbtp"], f"files[{index}].true_peak_dbtp", -300.0, 100.0)
        if expected_format == "float32" and item.get("dither", "off") != "off":
            raise ValueError("Float32 WAV exports must not apply integer PCM dither")
        if item.get("dither", "off") not in {"off", "tpdf"}:
            raise ValueError(f"VentuSample v3 files[{index}].dither is invalid")

        quality = item["signal_quality"]
        if not isinstance(quality, Mapping):
            raise TypeError(f"VentuSample v3 files[{index}].signal_quality must be an object")
        for field in ("valid", "passed", "converged", "technical_score", "grade", "issues"):
            if field not in quality:
                raise ValueError(f"VentuSample v3 files[{index}].signal_quality is missing {field}")
        if quality.get("valid") is not True or quality.get("passed") is not True or quality.get("converged") is not True:
            raise ValueError(f"VentuSample v3 files[{index}] was not automatically quality-converged")
        _integer(quality.get("technical_score"), f"files[{index}].signal_quality.technical_score", 75, 100)
        if not isinstance(quality.get("grade"), str) or not quality["grade"]:
            raise TypeError(f"VentuSample v3 files[{index}].signal_quality.grade must be text")
        issues = quality.get("issues")
        if not isinstance(issues, list):
            raise TypeError(f"VentuSample v3 files[{index}].signal_quality.issues must be an array")
        for issue_index, issue in enumerate(issues):
            if not isinstance(issue, Mapping):
                raise TypeError(f"VentuSample v3 files[{index}].signal_quality.issues[{issue_index}] must be an object")
            if issue.get("severity") in {"Warning", "Error"}:
                raise ValueError(f"VentuSample v3 files[{index}] contains an unresolved quality warning/error")
        remediation = item["automatic_remediation"]
        if not isinstance(remediation, Mapping) or remediation.get("status") != "converged":
            raise ValueError(f"VentuSample v3 files[{index}] automatic remediation did not converge")
        _integer(remediation.get("passes"), f"files[{index}].automatic_remediation.passes", 0, 4)
        actions = remediation.get("actions")
        if not isinstance(actions, list) or any(not isinstance(action, str) or not action for action in actions):
            raise ValueError(f"VentuSample v3 files[{index}] automatic remediation actions are invalid")

        # Reuse the stable v1 feature vector after separately validating all v3-only
    # fields. This keeps historical comparisons dimensionally compatible.
    core_parameters = {name: parameters[name] for name in _PARAMETER_FIELDS}
    core_files = [
        {name: item[name] for name in _FILE_FIELDS}
        for item in files
    ]
    return {
        "schema": VENTUSAMPLE_PACK_SCHEMA,
        "generator": pack["generator"],
        "audio_format": "wav_pcm16_stereo",
        "parameters": core_parameters,
        "source_sample": pack["source_sample"],
        "files": core_files,
    }


def _validate_pack(pack: Any) -> tuple[dict[str, float], dict[str, Any]]:
    label = "VentuSample pack"
    if isinstance(pack, Mapping) and pack.get("schema") == VENTUSAMPLE_PACK_V3_SCHEMA:
        pack = _canonicalize_v3_pack(pack)
    if not isinstance(pack, Mapping):
        raise TypeError(f"{label} must be a JSON object")
    keys = set(pack)
    missing = _TOP_LEVEL_FIELDS - keys
    extra = keys - _TOP_LEVEL_FIELDS
    if missing or extra:
        raise ValueError(f"{label} fields are invalid; missing={sorted(missing)}, extra={sorted(extra)}")
    if pack.get("schema") != VENTUSAMPLE_PACK_SCHEMA:
        raise ValueError(f"{label}.schema must be {VENTUSAMPLE_PACK_SCHEMA}")
    generator = pack.get("generator")
    if not isinstance(generator, str) or not generator.strip() or len(generator) > 128:
        raise ValueError(f"{label}.generator must be non-empty text of at most 128 characters")
    if pack.get("audio_format") != "wav_pcm16_stereo":
        raise ValueError(f"{label}.audio_format must be wav_pcm16_stereo")
    source_sample = pack.get("source_sample")
    if not isinstance(source_sample, str) or len(source_sample) > 255:
        raise ValueError(f"{label}.source_sample must be text of at most 255 characters")
    if source_sample and ("/" in source_sample or "\\" in source_sample or source_sample in {".", ".."}):
        raise ValueError(f"{label}.source_sample must contain a filename, not a local path")

    parameters = pack.get("parameters")
    if not isinstance(parameters, Mapping):
        raise TypeError(f"{label}.parameters must be an object")
    parameter_keys = set(parameters)
    missing_parameters = _PARAMETER_FIELDS - parameter_keys
    extra_parameters = parameter_keys - _PARAMETER_FIELDS
    if missing_parameters or extra_parameters:
        raise ValueError(
            f"{label}.parameters fields are invalid; missing={sorted(missing_parameters)}, "
            f"extra={sorted(extra_parameters)}"
        )

    style = _choice(parameters["style"], "parameters.style", _STYLES)
    target = _choice(parameters["target"], "parameters.target", _TARGETS)
    key = _choice(parameters["key"], "parameters.key", _KEYS)
    scale = _choice(parameters["scale"], "parameters.scale", _SCALES)
    sampler = _choice(parameters["sampler"], "parameters.sampler", _SAMPLERS)
    timbre = _choice(parameters["timbre"], "parameters.timbre", _TIMBRES)

    bpm = _integer(parameters["bpm"], "parameters.bpm", 60, 190)
    bars = _integer(parameters["bars"], "parameters.bars", 1, 16)
    variations = _integer(parameters["variations"], "parameters.variations", 1, 32)
    swing = _integer(parameters["swing_percent"], "parameters.swing_percent", 50, 68)
    density = _integer(parameters["density_percent"], "parameters.density_percent", 0, 100)
    grit = _integer(parameters["grit_percent"], "parameters.grit_percent", 0, 100)
    saturation = _integer(parameters["saturation_percent"], "parameters.saturation_percent", 0, 100)
    stereo = _integer(parameters["stereo_percent"], "parameters.stereo_percent", 0, 100)
    high_pass = _integer(parameters["high_pass_hz"], "parameters.high_pass_hz", 20, 300)
    low_pass = _integer(parameters["low_pass_hz"], "parameters.low_pass_hz", 2000, 20000)
    snare_offset = _integer(parameters["snare_offset_ms"], "parameters.snare_offset_ms", -30, 30)
    compression = _real(parameters["bus_compression_ratio"], "parameters.bus_compression_ratio", 1.0, 12.0)
    seed = _integer(parameters["seed"], "parameters.seed", 0, 2147483647)
    sample_rate = _integer(parameters["sample_rate"], "parameters.sample_rate", 22050, 96000)
    if sample_rate not in _SAMPLE_RATES:
        raise ValueError("parameters.sample_rate must be one of 22050, 44100, 48000 or 96000")
    if high_pass >= low_pass or low_pass >= 0.49 * sample_rate:
        raise ValueError("filter bounds must satisfy high_pass_hz < low_pass_hz < 0.49 * sample_rate")
    source_mix = _integer(parameters["source_mix_percent"], "parameters.source_mix_percent", 0, 100)
    source_pitch = _integer(parameters["source_pitch_semitones"], "parameters.source_pitch_semitones", -12, 12)
    for name in ("triplet_rolls", "micro_humanize", "vinyl_dust"):
        if not isinstance(parameters[name], bool):
            raise TypeError(f"parameters.{name} must be boolean")

    files = pack.get("files")
    if not isinstance(files, list) or not 1 <= len(files) <= MAX_PACK_FILES:
        raise ValueError(f"{label}.files must contain 1..{MAX_PACK_FILES} audio records")
    filenames: set[str] = set()
    peaks: list[float] = []
    rms_values: list[float] = []
    crest_values: list[float] = []
    seen_variations: set[int] = set()
    variation_counts = {number: 0 for number in range(1, variations + 1)}
    files_per_variation = 8 if target == "One-Shot Kit" else 1
    expected_count = variations * files_per_variation
    if len(files) != expected_count:
        raise ValueError(
            f"{label}.files must contain exactly {expected_count} records for "
            f"{variations} variation(s) of {target}"
        )
    for index, item in enumerate(files):
        if not isinstance(item, Mapping):
            raise TypeError(f"{label}.files[{index}] must be an object")
        if set(item) != _FILE_FIELDS:
            raise ValueError(f"{label}.files[{index}] must contain exactly {sorted(_FILE_FIELDS)}")
        filename = _safe_filename(item["file"], f"{label}.files[{index}].file")
        if not filename.lower().endswith(".wav"):
            raise ValueError(f"{label}.files[{index}].file must use the .wav extension")
        marker = filename.casefold()
        if marker in filenames:
            raise ValueError(f"{label}.files contains duplicate filename: {filename}")
        filenames.add(marker)
        peaks.append(_real(item["peak"], f"{label}.files[{index}].peak", 0.0, 1.0))
        rms_values.append(_real(item["rms"], f"{label}.files[{index}].rms", 0.0, 1.0))
        crest_values.append(_real(item["crest_db"], f"{label}.files[{index}].crest_db", 0.0, 100.0))
        variation = _integer(item["variation"], f"{label}.files[{index}].variation", 1, variations)
        seen_variations.add(variation)
        variation_counts[variation] += 1
    if seen_variations != set(range(1, variations + 1)):
        raise ValueError(f"{label}.files must contain every declared variation")
    if any(count != files_per_variation for count in variation_counts.values()):
        raise ValueError(
            f"{label}.files must contain exactly {files_per_variation} file(s) per variation"
        )

    mean = lambda values: math.fsum(values) / len(values)
    metrics = {
        "bpm_normalized": bpm / 190.0,
        "bars_normalized": bars / 16.0,
        "variations_normalized": variations / 32.0,
        "swing_normalized": (swing - 50.0) / 18.0,
        "density_normalized": density / 100.0,
        "grit_normalized": grit / 100.0,
        "saturation_normalized": saturation / 100.0,
        "stereo_normalized": stereo / 100.0,
        "high_pass_normalized": (high_pass - 20.0) / 280.0,
        "low_pass_normalized": (low_pass - 2000.0) / 18000.0,
        "snare_offset_normalized": (snare_offset + 30.0) / 60.0,
        "compression_normalized": (compression - 1.0) / 11.0,
        "triplet_rolls_enabled": float(parameters["triplet_rolls"]),
        "micro_humanize_enabled": float(parameters["micro_humanize"]),
        "vinyl_dust_enabled": float(parameters["vinyl_dust"]),
        "sample_rate_normalized": sample_rate / 96000.0,
        "source_mix_normalized": source_mix / 100.0,
        "source_pitch_normalized": (source_pitch + 12.0) / 24.0,
        "mean_peak": mean(peaks),
        "max_peak": max(peaks),
        "mean_rms": mean(rms_values),
        "mean_crest_normalized": mean(crest_values) / 100.0,
    }
    metadata = {
        "generator": generator,
        "style": style,
        "target": target,
        "bpm": bpm,
        "key": key,
        "scale": scale,
        "bars": bars,
        "variations": variations,
        "seed": seed,
        "sample_rate": sample_rate,
        "sampler": sampler,
        "timbre": timbre,
        "source_sample": source_sample,
        "file_count": len(files),
        "source_sample_present": bool(source_sample),
    }
    return metrics, metadata


def ventusample_metrics(pack: Any) -> dict[str, float]:
    """Validate a complete VentuSample pack manifest and return normalized metrics."""
    metrics, _ = _validate_pack(pack)
    return dict(sorted(metrics.items()))


def compare_ventusample_packs(reference: Any, candidate: Any) -> dict[str, Any]:
    """Compare two validated pack manifests; no WAV asset is opened or altered."""
    left, left_meta = _validate_pack(reference)
    right, right_meta = _validate_pack(candidate)
    if left.keys() != right.keys():
        raise ValueError("VentuSample metric dimensions differ; refusing implicit alignment")

    dimensions = list(sorted(left))
    reference_values = [left[name] for name in dimensions]
    candidate_values = [right[name] for name in dimensions]
    python_distance = math.sqrt(
        math.fsum((right[name] - left[name]) ** 2 for name in dimensions)
    )
    distance = python_distance
    distance_backend = "python"

    components = {
        name: {
            "reference": left[name],
            "candidate": right[name],
            "difference": right[name] - left[name],
        }
        for name in dimensions
    }
    result: dict[str, Any] = {
        "schema": VENTUSAMPLE_PACK_COMPARISON_SCHEMA,
        "mode": "read_only",
        "reference": left_meta,
        "candidate": right_meta,
        "same_style": left_meta["style"] == right_meta["style"],
        "same_target": left_meta["target"] == right_meta["target"],
        "same_key_and_scale": (
            left_meta["key"] == right_meta["key"] and left_meta["scale"] == right_meta["scale"]
        ),
        "same_sampler": left_meta["sampler"] == right_meta["sampler"],
        "same_timbre": left_meta["timbre"] == right_meta["timbre"],
        "same_seed": left_meta["seed"] == right_meta["seed"],
        "dimensions": dimensions,
        "dimension_count": len(dimensions),
        "euclidean_distance": distance,
        "python_euclidean_distance": python_distance,
        "distance_backend": distance_backend,
        "components": components,
    }
    canonical = json.dumps(
        result, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False
    ).encode("utf-8")
    result["report_sha256"] = hashlib.sha256(canonical).hexdigest()
    return result

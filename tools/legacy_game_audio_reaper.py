"""Reaper-backed host adapter for legacy game-audio planning.

JSON parsing and capability validation remain in Python. The decision rules,
nearest-rate selection and conversion flags are evaluated by the Reaper source
program in automation/reaper/legacy_game_audio_plan.rpr.
"""
from __future__ import annotations

from pathlib import Path
from typing import Any

from reaper.errors import ReaperError
from reaper.runtime import Interpreter

from tools.legacy_game_audio import (
    LEGACY_APIS,
    LEGACY_BITS,
    LEGACY_CHANNELS,
    LEGACY_RATES,
    SCHEMA,
    _integer,
)


_SOURCE_PATH = (
    Path(__file__).resolve().parents[1]
    / "automation"
    / "reaper"
    / "legacy_game_audio_plan.rpr"
)


def _validated_inputs(
    request: dict[str, Any],
    host: dict[str, Any] | None,
) -> tuple[str, int, int, int, bool, list[int], int, bool]:
    if not isinstance(request, dict):
        raise ValueError("audio request must be an object")
    api = request.get("api")
    if not isinstance(api, str) or api.casefold() not in LEGACY_APIS:
        raise ValueError(f"api must be one of: {', '.join(sorted(LEGACY_APIS))}")
    api = api.casefold()
    sample_rate = _integer(request.get("sample_rate", 44100), "sample_rate", LEGACY_RATES)
    bits = _integer(request.get("bits_per_sample", 16), "bits_per_sample", LEGACY_BITS)
    channels = _integer(request.get("channels", 2), "channels", LEGACY_CHANNELS)
    wants_eax = request.get("eax_enabled", api == "eax")
    if not isinstance(wants_eax, bool):
        raise ValueError("eax_enabled must be a boolean")

    host = host or {}
    if not isinstance(host, dict):
        raise ValueError("host capabilities must be an object")
    raw_rates = host.get("sample_rates", [44100, 48000])
    if not isinstance(raw_rates, list) or not raw_rates:
        raise ValueError("host.sample_rates must be a non-empty list")
    rates = sorted({_integer(value, "host.sample_rates[]", LEGACY_RATES) for value in raw_rates})
    max_channels = host.get("max_channels", 2)
    if isinstance(max_channels, bool) or not isinstance(max_channels, int) or max_channels not in LEGACY_CHANNELS:
        raise ValueError("host.max_channels must be 1, 2, 4, 6 or 8")
    eax_available = host.get("eax_available", False)
    if not isinstance(eax_available, bool):
        raise ValueError("host.eax_available must be a boolean")
    return (
        api,
        sample_rate,
        bits,
        channels,
        wants_eax,
        rates,
        max_channels,
        eax_available,
    )


def plan_legacy_game_audio_reaper(
    request: dict[str, Any],
    host: dict[str, Any] | None = None,
) -> dict[str, Any]:
    """Evaluate the native Reaper policy and return the stable Python mapping."""
    (
        api,
        sample_rate,
        bits,
        channels,
        wants_eax,
        rates,
        max_channels,
        eax_available,
    ) = _validated_inputs(request, host)

    try:
        source = _SOURCE_PATH.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as error:
        raise RuntimeError(
            f"legacy_game_audio_reaper_source_unavailable: {type(error).__name__}"
        ) from error

    interpreter = Interpreter(output=lambda _line: None)
    bindings = {
        "host_api": api,
        "host_source_rate": sample_rate,
        "host_source_bits": bits,
        "host_source_channels": channels,
        "host_eax_enabled": wants_eax,
        "host_sample_rates": rates,
        "host_max_channels": max_channels,
        "host_eax_available": eax_available,
    }
    for name, value in bindings.items():
        interpreter.globals.define(name, value)

    # The fixed suffix binds validated host inputs to the pure Reaper function.
    # Values are globals, not interpolated into source text.
    invocation = """
make host_adapter_plan := legacy_game_audio_plan(
    host_api, host_source_rate, host_source_bits, host_source_channels,
    host_eax_enabled, host_sample_rates, host_max_channels, host_eax_available)
"""
    try:
        interpreter.run(
            source + "\n" + invocation,
            filename=str(_SOURCE_PATH),
            engine="treewalk",
        )
        result = interpreter.globals.get("host_adapter_plan")
    except ReaperError as error:
        raise RuntimeError(f"legacy_game_audio_reaper_execution_failed: {error}") from error

    if not isinstance(result, list) or len(result) != 9 or result[0] != SCHEMA:
        raise RuntimeError("legacy_game_audio_reaper_invalid_result")
    if (
        not isinstance(result[1], list)
        or len(result[1]) != 5
        or not isinstance(result[2], list)
        or len(result[2]) != 5
        or not isinstance(result[3], list)
        or len(result[3]) != 4
        or not isinstance(result[4], list)
        or not isinstance(result[5], str)
        or any(type(value) is not bool for value in result[3])
        or any(type(value) is not bool for value in result[6:9])
    ):
        raise RuntimeError("legacy_game_audio_reaper_invalid_result_shape")

    return {
        "schema": result[0],
        "source": {
            "api": result[1][0],
            "sample_rate": result[1][1],
            "bits_per_sample": result[1][2],
            "channels": result[1][3],
            "eax_enabled": result[1][4],
        },
        "target": {
            "buffer_format": result[2][0],
            "sample_rate": result[2][1],
            "channels": result[2][2],
            "maximum_host_channels": result[2][3],
            "eax_available": result[2][4],
        },
        "conversion": {
            "resampling_required": result[3][0],
            "sample_format_conversion_required": result[3][1],
            "downmix_required": result[3][2],
            "eax_emulation_available": result[3][3],
        },
        "warnings": result[4],
        "status": result[5],
        "device_opened": result[6],
        "audio_played": result[7],
        "windows_api_emulated": result[8],
    }

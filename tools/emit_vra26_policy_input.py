#!/usr/bin/env python3
"""Generate a safe Reaper policy invocation from a VRA-26 release report."""
from __future__ import annotations

import argparse
import hashlib
import json
import math
from pathlib import Path
from typing import Any

REPORT_SCHEMA = "ventusample.industry-release-report.vra26"


class PolicyInputError(ValueError):
    """The release report cannot be trusted as Reaper policy input."""


def _canonical(report: dict[str, Any]) -> bytes:
    payload = {key: value for key, value in report.items() if key != "report_sha256"}
    return json.dumps(payload, sort_keys=True, separators=(",", ":"),
                      ensure_ascii=True, allow_nan=False).encode("utf-8")


def _render(value: Any) -> str:
    if isinstance(value, bool):
        return "true" if value else "false"
    if isinstance(value, int):
        return str(value)
    if isinstance(value, float):
        if not math.isfinite(value):
            raise PolicyInputError("non-finite numeric policy evidence is forbidden")
        return repr(value)
    if isinstance(value, str):
        return json.dumps(value, ensure_ascii=True)
    if isinstance(value, list):
        return "[" + ", ".join(_render(item) for item in value) + "]"
    raise PolicyInputError(f"unsupported policy value type: {type(value).__name__}")


def render_policy_source(report: dict[str, Any]) -> str:
    if report.get("schema") != REPORT_SCHEMA:
        raise PolicyInputError("unsupported VRA-26 report schema")
    supplied_digest = report.get("report_sha256")
    if not isinstance(supplied_digest, str) or hashlib.sha256(_canonical(report)).hexdigest() != supplied_digest:
        raise PolicyInputError("release report SHA-256 verification failed")
    policy = report.get("policy_input")
    if not isinstance(policy, dict):
        raise PolicyInputError("release report does not contain policy_input")
    profile = policy.get("profile")
    assets = policy.get("assets")
    pack = policy.get("pack")
    if not isinstance(profile, list) or not isinstance(assets, list) or not isinstance(pack, list):
        raise PolicyInputError("release report policy_input is malformed")
    if not assets:
        raise PolicyInputError("release report has no per-asset evidence")

    expected_ready = report.get("release_allowed") is True
    lines = [
        '# Generated from a SHA-256 verified VRA-26 release report.',
        '# Do not hand-edit; regenerate after changing the report.',
        'import "reaper-ports/v1/sample_pipeline.rpr" as vra26',
        "",
        f"make vra26_profile := {_render(profile)}",
        f"make vra26_assets := {_render(assets)}",
        f"make vra26_pack := {_render(pack)}",
        'make vra26_decision := vra26["industry_pack_release_admission"](vra26_profile, vra26_assets, vra26_pack)',
    ]
    if expected_ready:
        lines.append(
            'assert(vra26_decision == "admit-industry-pack-2026", '
            '"VRA-26 scanner report was READY but Reaper policy denied the pack")'
        )
        lines.append('emit "VENTUSAMPLE_VRA26_RELEASE_POLICY:READY"')
    else:
        lines.append(
            'assert(vra26_decision != "admit-industry-pack-2026", '
            '"VRA-26 scanner report was BLOCKED but Reaper policy admitted the pack")'
        )
        lines.append('emit "VENTUSAMPLE_VRA26_RELEASE_POLICY:BLOCKED"')
    return "\n".join(lines) + "\n"


def write_policy_source(report_path: str | Path, output_path: str | Path) -> Path:
    report_file = Path(report_path)
    try:
        report = json.loads(report_file.read_text(encoding="utf-8"))
    except (OSError, UnicodeDecodeError, json.JSONDecodeError) as error:
        raise PolicyInputError(f"cannot read release report: {error}") from error
    if not isinstance(report, dict):
        raise PolicyInputError("release report must be a JSON object")
    source = render_policy_source(report)
    output = Path(output_path)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(source, encoding="utf-8", newline="\n")
    return output


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    try:
        output = write_policy_source(args.report, args.output)
    except (PolicyInputError, OSError) as error:
        parser.error(str(error))
    print(output)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

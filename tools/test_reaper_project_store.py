from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REAPER_ROOT = ROOT / "_deps" / "Reaper"
sys.path.insert(0, str(REAPER_ROOT))

from reaper import Interpreter  # noqa: E402


def main() -> None:
    fixture = ROOT / "reaper-ops" / "test_project_store.rpr"
    output: list[str] = []
    source = fixture.read_text(encoding="utf-8")
    Interpreter(output=output.append, max_steps=20_000).run(source, str(fixture))
    expected = ["VENTU_DAW_PROJECT_STORE:PASS"]
    if output != expected:
        raise SystemExit(
            f"Reaper project-store conformance failed: expected {expected!r}, got {output!r}"
        )
    print(output[0])


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Offline 500 UAH allocation calculator. No network, persistence or price lookup."""

from __future__ import annotations

import argparse
import json
import sys

CAP = 500
STEP = 10
CATEGORIES = {
    "groceries_core": ("Groceries", 280),
    "transit_pool": ("Transit", 120),
    "caffeine_ping": ("Coffee and snack", 50),
    "household_health": ("Household and first aid", 0),
    "knowledge_or_leisure": ("Learning and leisure", 0),
    "spare_buffer": ("Reserve", 50),
}
PRESETS = {
    "balanced": [280, 120, 50, 0, 0, 50],
    "survival-batch": [370, 50, 0, 30, 0, 50],
    "transit-buffer": [260, 160, 0, 30, 0, 50],
    "context-reset": [250, 80, 70, 50, 0, 50],
    "household-buffer": [260, 80, 0, 110, 0, 50],
    "learning-upgrade": [260, 80, 0, 30, 80, 50],
}


def calculate(preset: str = "balanced", overrides: list[str] | None = None,
              cap: int = CAP) -> dict:
    if cap < 0:
        raise ValueError("Budget cap cannot be negative")
    if preset not in PRESETS:
        raise ValueError(f"Unknown preset: {preset}")

    values = dict(zip(CATEGORIES, PRESETS[preset], strict=True))
    for entry in overrides or []:
        if "=" not in entry:
            raise ValueError(f"Expected category=value, got: {entry}")
        key, raw_value = entry.split("=", 1)
        if key not in CATEGORIES:
            raise ValueError(f"Unknown category: {key}")
        try:
            value = int(raw_value)
        except ValueError as exc:
            raise ValueError(f"Allocation for {key} must be an integer") from exc
        if value < 0:
            raise ValueError(f"Allocation for {key} cannot be negative")
        if value % STEP:
            raise ValueError(f"Allocation for {key} must use {STEP} UAH increments")
        values[key] = value

    total = sum(values.values())
    remaining = cap - total
    return {
        "cap": cap,
        "preset": preset,
        "allocations": {
            key: {"label": CATEGORIES[key][0], "amount": amount}
            for key, amount in values.items()
        },
        "total": total,
        "remaining": max(0, remaining),
        "overage": max(0, -remaining),
        "within_budget": remaining >= 0,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--preset", choices=sorted(PRESETS), default="balanced")
    parser.add_argument("--set", dest="overrides", action="append", default=[],
                        metavar="CATEGORY=UAH", help="override a category in 10 UAH increments")
    parser.add_argument("--cap", type=int, default=CAP, help="budget cap in UAH")
    parser.add_argument("--json", action="store_true", help="print a JSON report")
    args = parser.parse_args(argv)

    try:
        result = calculate(args.preset, args.overrides, args.cap)
    except ValueError as exc:
        print(f"Allocation error: {exc}", file=sys.stderr)
        return 2

    if args.json:
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return 0 if result["within_budget"] else 1

    print(f"Budget: {result['cap']} UAH · preset: {result['preset']}")
    for item in result["allocations"].values():
        print(f"  {item['label']:<24} {item['amount']:>4} UAH")
    print("-" * 36)
    print(f"  {'Total':<24} {result['total']:>4} UAH")
    if result["within_budget"]:
        print(f"  {'Remaining':<24} {result['remaining']:>4} UAH")
        print("Status: within budget")
    else:
        print(f"  {'Over budget':<24} {result['overage']:>4} UAH")
        print("Status: exceeds budget")
    return 0 if result["within_budget"] else 1


if __name__ == "__main__":
    raise SystemExit(main())

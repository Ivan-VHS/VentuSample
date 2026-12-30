#!/usr/bin/env python3
"""Guard the two primary VentuSample workflows against product-scope drift."""

from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read_text(path: str) -> str:
    return (ROOT / path).read_text(encoding="utf-8")


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def main() -> None:
    contract = json.loads(read_text("product-core/product-direction.v1.json"))
    require(
        contract.get("schema") == "ventusample.product-direction.v1",
        "product direction schema identifier must be stable",
    )

    workflows = contract.get("primary_workflows", [])
    require(
        [item.get("id") for item in workflows]
        == ["beat_generation", "sample_pack_generation"],
        "Beat Generator and Sample Pack Builder must remain the only primary workflows",
    )
    require(
        workflows[0].get("generator_target") == "Full Loop",
        "the beat workflow must use Full Loop as its default target",
    )
    require(
        workflows[1].get("generator_target") == "One-Shot Kit",
        "the sample-pack workflow must use One-Shot Kit as its current native target",
    )

    ui = read_text("src/mainwindow.cpp")
    header = read_text("src/mainwindow.hpp")
    require(
        'setWindowTitle("VentuSample — генератор битов и sample packs")' in ui,
        "the application title must describe beat and pack generation",
    )
    require(
        'QStringLiteral("BEAT GENERATOR")' in ui
        and 'QStringLiteral("SAMPLE PACK BUILDER")' in ui,
        "the two primary workflows must own the prominent header actions",
    )
    require(
        'tabs->addTab(studioScroll, "Паки и биты")' in ui,
        "the application must open on the beat-and-pack workspace",
    )
    require(
        'tabs->insertTab(1, outputTab, "Паки и результаты")' in ui,
        "generated results must be immediately next to the primary workspace",
    )
    require(
        'dawTabIndex_ = tabs->addTab(new ventu::daw::DawStudioWidget(tabs), "Аранжировка")'
        in ui,
        "the DAW must remain a secondary arrangement workspace",
    )
    require(
        'new AudioWorkstationDialog(tabs), "DSP и эффекты"' in ui,
        "the advanced DSP workspace must remain secondary",
    )
    require(
        "QString MainWindow::generationActionLabel() const" in ui
        and "QString generationActionLabel() const;" in header,
        "the main render action must identify the selected generation outcome",
    )
    require(
        'case 0: return QStringLiteral("СОЗДАТЬ БИТ")' in ui
        and 'case 4: return QStringLiteral("СОБРАТЬ SAMPLE PACK")' in ui,
        "the primary render action must distinguish a beat from a sample pack",
    )
    require(
        "ventu::generatePack(" in ui,
        "the two primary workflows must use the existing deterministic pack generator",
    )
    require(
        "brand->addWidget(subtitle);" in ui
        and "SAMPLE PACKS  /  BEAT GENERATION" in ui,
        "the visible brand subtitle must describe the actual product purpose",
    )

    readme = read_text("README.md")
    readme_ru = read_text("README.ru.md")
    readme_uk = read_text("README.uk.md")
    readme_zh = read_text("README.zh-CN.md")
    product_system = read_text("PRODUCT_SYSTEM.md")
    feature_matrix = read_text("docs/FEATURES.md")
    direction_doc = read_text("docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md")

    for label, content in (
        ("English README", readme),
        ("Russian README", readme_ru),
        ("Ukrainian README", readme_uk),
        ("Chinese README", readme_zh),
        ("Product System", product_system),
        ("Feature Matrix", feature_matrix),
        ("Product Direction", direction_doc),
    ):
        require("Beat Generator" in content, f"{label} must name the Beat Generator")
        require(
            "Sample Pack Builder" in content,
            f"{label} must name the Sample Pack Builder",
        )

    require(
        "Multitrack DAW" not in readme.split("## Supporting tools", 1)[0],
        "the README must not lead with DAW positioning",
    )
    print("VentuSample product direction: PASS")


if __name__ == "__main__":
    main()

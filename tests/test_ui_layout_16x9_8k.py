from __future__ import annotations

import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read_json(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


class UiLayout16x9And8KTests(unittest.TestCase):
    def test_display_profile_is_canonical_8k_16x9(self):
        profile = read_json(ROOT / "design-system" / "display-profile-16x9-8k.v1.json")
        canvas = profile["canonical_canvas"]
        self.assertEqual((canvas["width_px"], canvas["height_px"]), (7680, 4320))
        self.assertEqual(canvas["aspect_ratio"], "16:9")
        self.assertEqual(profile["desktop_window"]["reference_size_logical_px"],
                         {"width": 1600, "height": 900})
        self.assertEqual(profile["desktop_window"]["uhd_max_size_logical_px"],
                         {"width": 2560, "height": 1440})
        self.assertEqual(profile["scaling"]["canonical_capture_resolution"], "7680x4320")

    def test_layout_contract_keeps_8k_and_responsive_regressions(self):
        layout = read_json(ROOT / "design-system" / "ui-resolution-layout-v2.json")
        canvas = layout["canvas"]["canonical_visual_regression"]
        self.assertEqual((canvas["width_px"], canvas["height_px"]), (7680, 4320))
        self.assertEqual(canvas["aspect_ratio"], "16:9")
        supporting = {(item["width_px"], item["height_px"])
                      for item in layout["canvas"]["supporting_visual_regressions"]}
        self.assertLessEqual({(3840, 2160), (1920, 1080), (1366, 768),
                              (768, 1024), (390, 844)}, supporting)

    def test_geometry_helpers_are_opt_in_and_scroll_safe(self):
        css = (ROOT / "design-system" / "ui-resolution-layout-v2.css").read_text(encoding="utf-8")
        for selector in (".ui-16x9-workspace", ".ui-workspace-scroll",
                         ".ui-modal-surface", ".ui-workspace-grid"):
            with self.subTest(selector=selector):
                self.assertIn(selector, css)
        self.assertIn("aspect-ratio: 16 / 9", css)
        self.assertIn("overflow: auto", css)
        self.assertIn("--ui-control-height: 44px", css)

    def test_native_ventusample_window_respects_available_geometry(self):
        source = (ROOT / "src" / "mainwindow.cpp").read_text(encoding="utf-8")
        self.assertIn("QSize(1600, 900).scaled(maximum, Qt::KeepAspectRatio)", source)
        self.assertIn("Qt::KeepAspectRatio", source)
        self.assertIn("setMinimumHeight(44)", source)

    def test_8k_visual_fixture_uses_shared_geometry_contract(self):
        fixture = ROOT / "tests" / "visual" / "layout-proof.html"
        runner = ROOT / ".github" / "scripts" / "browser-visual-regression.mjs"
        self.assertTrue(fixture.is_file())
        self.assertTrue(runner.is_file())
        self.assertIn("ui-resolution-layout-v2.css", fixture.read_text(encoding="utf-8"))
        source = runner.read_text(encoding="utf-8")
        for expected in ('"8k-uhd"', "deviceScaleFactor: 3", "width: 2560",
                         "height: 1440", "imageHeader.readUInt32BE(16)",
                         "imageHeader.readUInt32BE(20)",
                         "Saved 8K screenshot is not exactly 7680x4320 pixels.",
                         "window.devicePixelRatio"):
            with self.subTest(expected=expected):
                self.assertIn(expected, source)


if __name__ == "__main__":
    unittest.main()

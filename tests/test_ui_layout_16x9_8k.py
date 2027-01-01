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
        self.assertEqual(
            profile["desktop_window"]["reference_size_logical_px"],
            {"width": 1600, "height": 900},
        )
        self.assertEqual(
            profile["desktop_window"]["uhd_max_size_logical_px"],
            {"width": 2560, "height": 1440},
        )
        self.assertEqual(profile["scaling"]["canonical_capture_resolution"], "7680x4320")

    def test_layout_contract_keeps_8k_and_responsive_regressions(self):
        layout = read_json(ROOT / "design-system" / "ui-resolution-layout-v2.json")
        canvas = layout["canvas"]["canonical_visual_regression"]
        self.assertEqual((canvas["width_px"], canvas["height_px"]), (7680, 4320))
        self.assertEqual(canvas["aspect_ratio"], "16:9")
        supporting = {
            (item["width_px"], item["height_px"])
            for item in layout["canvas"]["supporting_visual_regressions"]
        }
        self.assertLessEqual(
            {(3840, 2160), (1920, 1080), (1366, 768), (768, 1024), (390, 844)},
            supporting,
        )
        self.assertTrue(any("7680x4320" in gate for gate in layout["quality_gates"]))

    def test_geometry_helpers_are_opt_in_and_scroll_safe(self):
        css = (ROOT / "design-system" / "ui-resolution-layout-v2.css").read_text(encoding="utf-8")
        for selector in (".ui-16x9-workspace", ".ui-workspace-scroll", ".ui-modal-surface", ".ui-workspace-grid"):
            with self.subTest(selector=selector):
                self.assertIn(selector, css)
        self.assertIn("aspect-ratio: 16 / 9", css)
        self.assertIn("overflow: auto", css)
        self.assertIn("--ui-control-height: 44px", css)

    def test_native_desktop_is_the_real_product_entrypoint(self):
        source = ROOT / "src" / "mainwindow.cpp"
        header = ROOT / "src" / "mainwindow.hpp"
        cmake = ROOT / "CMakeLists.txt"
        self.assertTrue(source.is_file(), "The native Qt main window must exist")
        self.assertTrue(header.is_file(), "The native Qt main-window interface must exist")
        implementation = source.read_text(encoding="utf-8")
        interface = header.read_text(encoding="utf-8")
        build = cmake.read_text(encoding="utf-8")
        self.assertIn("QApplication::primaryScreen()", implementation)
        self.assertIn("screen->availableGeometry()", implementation)
        self.assertIn("QSize(1600, 900).scaled(maximum, Qt::KeepAspectRatio)", implementation)
        self.assertIn("resizeEvent(QResizeEvent* event) override", interface)
        self.assertIn("showEvent(QShowEvent* event) override", interface)
        self.assertIn("src/mainwindow.cpp", build)
        self.assertIn("Qt6::Widgets", build)

    def test_native_display_scale_preserves_canonical_16x9_geometry(self):
        profile = read_json(ROOT / "design-system" / "display-profile-16x9-8k.v1.json")
        source = (ROOT / "src" / "mainwindow.cpp").read_text(encoding="utf-8")
        self.assertEqual(profile["canonical_canvas"]["aspect_ratio"], "16:9")
        self.assertIn("QScreen", source)
        self.assertIn("Qt::KeepAspectRatio", source)
        self.assertIn("available.width() * 0.94", source)
        self.assertIn("available.height() * 0.90", source)
        self.assertIn("setMinimumSize(960, 540)", source)

    def test_native_window_geometry_is_not_claimed_as_browser_capture(self):
        # VentuSample ships a Qt Widgets workstation; it has no browser product surface.
        self.assertFalse((ROOT / "control-center" / "index.html").is_file())
        self.assertFalse((ROOT / "site" / "index.html").is_file())
        self.assertTrue((ROOT / "src" / "mainwindow.cpp").is_file())


if __name__ == "__main__":
    unittest.main()

from __future__ import annotations

import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class VentuNativeUiContractTests(unittest.TestCase):
    def read(self, relative: str) -> str:
        path = ROOT / relative
        self.assertTrue(path.is_file(), f"required Ventu source is missing: {relative}")
        return path.read_text(encoding="utf-8")

    def test_native_workstation_uses_16_by_9_reference_geometry(self):
        source = self.read("src/mainwindow.cpp")
        self.assertIn("QSize(1600, 900)", source)
        self.assertIn("Qt::KeepAspectRatio", source)
        self.assertIn("availableGeometry()", source)

    def test_native_controls_keep_accessibility_and_target_size(self):
        source = self.read("src/ui_ux.cpp")
        self.assertIn("minimumHeight() < 44", source)
        self.assertIn("setAccessibleName", source)
        self.assertIn("Qt::StrongFocus", source)
        self.assertIn("contrastRatio", source)

    def test_daw_project_workflow_is_real_and_connected(self):
        source = self.read("src/daw_studio_widget.cpp")
        self.assertIn("SAVE PROJECT", source)
        self.assertIn("OPEN PROJECT", source)
        self.assertIn("saveProjectToFile", source)
        self.assertIn("loadProjectFromFile", source)
        self.assertIn("Prepare a temporary engine first", source)

    def test_project_store_is_bounded_versioned_and_atomic(self):
        source = self.read("src/daw_project_store.cpp")
        self.assertIn("kVersion = 1u", source)
        self.assertIn("kMaxFileBytes", source)
        self.assertIn("checksum(payload)", source)
        self.assertIn("MoveFileExW", source)
        self.assertIn("std::filesystem::rename", source)
        self.assertIn("does not yet persist plug-in state", source)

    def test_project_store_and_daw_engine_have_executable_ctest_coverage(self):
        source = self.read("CMakeLists.txt")
        self.assertIn("src/daw_project_store.cpp", source)
        self.assertIn("tests/test_daw_project_store.cpp", source)
        self.assertIn("tests/test_daw_engine.cpp", source)
        self.assertIn("tests/test_daw_render.cpp", source)
        self.assertIn("ventusample-daw-project-store", source)
        self.assertIn("ventusample-daw-engine", source)
        self.assertIn("ventusample-daw-offline-render", source)
        self.assertIn("ventusample-qt-workstation-smoke", source)

    def test_qt_declarations_are_not_duplicated(self):
        header = self.read("src/mainwindow.hpp")
        self.assertEqual(len(re.findall(r"PluginManager\s+pluginManager_", header)), 1)
        source = self.read("src/mainwindow.cpp")
        self.assertEqual(source.count("QString preferredInstalledFont("), 1)

    def test_generator_wav_contract_has_single_declarations(self):
        header = self.read("src/generator.hpp")
        self.assertEqual(header.count("enum class WavSampleFormat"), 1)
        self.assertEqual(header.count("WavSampleFormat exportSampleFormat"), 1)
        metadata = header.split("struct WavExportMetadata", 1)[1].split("struct CadenceStats", 1)[0]
        for field in (
            "appliedGainDb", "truePeakCeilingDbtp", "qualityAudited",
            "qualityPassed", "qualityScore", "qualityIssueCount", "qualityGrade",
        ):
            with self.subTest(field=field):
                self.assertIn(field, metadata)
        source = self.read("src/generator.cpp")
        self.assertEqual(source.count("std::string toString(WavSampleFormat value)"), 1)
        self.assertIn("p.studioMaximumQualityEnabled", source)

    def test_cmake_targets_and_daw_sources_have_single_owners(self):
        source = self.read("CMakeLists.txt")
        declarations = re.findall(r"(?:add_library|add_executable)\s*\(\s*([A-Za-z0-9_]+)", source)
        self.assertEqual(len(declarations), len(set(declarations)), "CMake targets must be declared only once")
        self.assertEqual(source.count("src/daw_engine.cpp"), 1)
        self.assertIn("src/daw_render.cpp", source)
        self.assertIn("src/daw_project_store.cpp", source)
        self.assertIn("target_link_libraries(ventusample_core PUBLIC ventusample_daw", source)

    def test_qt_desktop_ci_covers_linux_and_windows(self):
        workflow = self.read(".github/workflows/ventusample-native-desktop.yml")
        self.assertIn("ubuntu-24.04", workflow)
        self.assertIn("windows-2022", workflow)
        self.assertIn('version: "6.12.0"', workflow)
        self.assertIn("modules: qtmultimedia", workflow)
        self.assertIn("cmake --build build", workflow)
        self.assertIn("ctest --test-dir build", workflow)

    def test_qt_smoke_entrypoint_is_available(self):
        source = self.read("src/main.cpp")
        self.assertIn('--self-test', source)
        self.assertIn("MainWindow window", source)


if __name__ == "__main__":
    unittest.main()

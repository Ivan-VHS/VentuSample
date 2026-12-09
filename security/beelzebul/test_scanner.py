"""Regression, privacy and deterministic fuzz tests for Beelzebul."""
from __future__ import annotations

import json
import random
import unittest
from pathlib import Path

from scanner import correlate, inspect_file, score_findings, validate_policy


class ScannerRegressionTests(unittest.TestCase):
    def test_secret_is_detected_but_never_echoed(self):
        fake = "ghp_" + ("A" * 40)
        source = f'ACCESS_TOKEN = "{fake}"\n'.encode("utf-8")
        findings = inspect_file("src/config.py", source, 2_097_152)

        encoded = json.dumps(findings)
        self.assertTrue(any(item["rule_id"] == "A01" for item in findings))
        self.assertNotIn(fake, encoded)

    def test_invisible_controls_and_conflict_markers(self):
        source = "value = 1\nname = 'x'\u202e\n<<<<<<< branch\n"
        findings = inspect_file("src/module.py", source.encode("utf-8"), 2_097_152)
        rule_ids = {item["rule_id"] for item in findings}

        self.assertIn("A05", rule_ids)
        self.assertIn("A08", rule_ids)

    def test_unsafe_process_sink_is_classified(self):
        source = b"subprocess.run(command, shell=True)\n"
        findings = inspect_file("src/runner.py", source, 2_097_152)
        self.assertIn("M02", {item["rule_id"] for item in findings})

    def test_qt_dialog_exec_is_not_dynamic_expression_execution(self):
        source = b"dialog.exec();\n"
        findings = inspect_file("src/mainwindow.cpp", source, 2_097_152)
        self.assertNotIn("M01", {item["rule_id"] for item in findings})

    def test_python_builtin_exec_is_detected(self):
        source = b"exec(untrusted_source)\n"
        findings = inspect_file("src/runner.py", source, 2_097_152)
        self.assertIn("M01", {item["rule_id"] for item in findings})

    def test_native_dsp_arithmetic_is_not_a_nested_regex(self):
        source = b"double y = (a + b) * (c + d);\n"
        findings = inspect_file("src/native_dsp/block_engine.c", source, 2_097_152)
        self.assertNotIn("M14", {item["rule_id"] for item in findings})

    def test_nested_regex_literal_is_still_detected(self):
        source = b"pattern = re.compile(r'(a+)+')\n"
        findings = inspect_file("src/patterns.py", source, 2_097_152)
        self.assertIn("M14", {item["rule_id"] for item in findings})

    def test_oversize_guard_is_bounded(self):
        findings = inspect_file("src/blob.py", b"x" * 128, 64)
        self.assertEqual(findings[0]["rule_id"], "A10")

    def test_seeded_fuzz_inputs_do_not_crash_parser(self):
        rng = random.Random(20261121)
        alphabet = b"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789{}[]()'\\\";:=_+-*/\\\\ \t\n"
        for index in range(300):
            payload = bytes(rng.choice(alphabet) for _ in range(rng.randrange(0, 2048)))
            inspect_file(f"fuzz/{index}.py", payload, 4096)

    def test_risk_score_is_stable(self):
        findings = [
            {"severity": "high"},
            {"severity": "medium"},
            {"severity": "low"},
        ]
        first = score_findings(findings, {})
        self.assertEqual(first, score_findings(findings, {}))
        self.assertEqual(first["risk_score"], 18)

    def test_correlations_ignore_scanner_and_policy_metadata(self):
        findings = []
        sources = {
            "security/beelzebul/scanner.py": (
                "password token sha1 "
                "logger.info(value)"
            ),
            ".beelzebul/policy.v1.json": '{"password": "token", "sha1": "auth"}',
        }
        correlate(findings, sources, set(sources))
        self.assertFalse([item for item in findings if item["rule_id"].startswith("Q")])

    def test_repository_correlation_uses_only_changed_files(self):
        findings = [
            {"path": "legacy/a.py", "severity": "high"},
            {"path": "legacy/b.py", "severity": "high"},
            {"path": "legacy/c.py", "severity": "high"},
            {"path": "legacy/d.py", "severity": "high"},
        ]
        correlate(findings, {}, set())
        self.assertFalse([item for item in findings if item.get("rule_id") == "Q14"])

    def test_policy_contract_has_66_unique_rules(self):
        findings = []
        policy = validate_policy(Path(__file__).resolve().parents[2], findings)
        self.assertEqual(policy.get("codex"), "BEELZEBUL-66")
        self.assertFalse([item for item in findings if item["rule_id"] == "G01"])


if __name__ == "__main__":
    unittest.main()

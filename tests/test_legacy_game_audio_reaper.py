from __future__ import annotations

import unittest

from tools.legacy_game_audio import plan_legacy_game_audio
from tools.legacy_game_audio_reaper import plan_legacy_game_audio_reaper


class ReaperLegacyGameAudioParityTests(unittest.TestCase):
    def assert_reaper_matches_reference(self, request, host=None):
        expected = plan_legacy_game_audio(request, host)
        actual = plan_legacy_game_audio_reaper(request, host)
        self.assertEqual(actual, expected)

    def test_directsound_format_plan_matches_python_reference(self):
        self.assert_reaper_matches_reference(
            {
                "api": "directsound",
                "sample_rate": 44100,
                "bits_per_sample": 16,
                "channels": 2,
            },
            {"sample_rates": [44100, 48000], "max_channels": 2},
        )

    def test_winmm_resampling_and_downmix_match_python_reference(self):
        self.assert_reaper_matches_reference(
            {
                "api": "winmm",
                "sample_rate": 22050,
                "bits_per_sample": 8,
                "channels": 6,
            },
            {"sample_rates": [44100, 48000], "max_channels": 2},
        )

    def test_eax_capability_match_python_reference(self):
        for host in (
            {"sample_rates": [44100], "max_channels": 2},
            {"sample_rates": [44100], "max_channels": 2, "eax_available": True},
        ):
            self.assert_reaper_matches_reference(
                {"api": "eax", "eax_enabled": True}, host
            )

    def test_tie_breaking_and_openal_warning_match_python_reference(self):
        self.assert_reaper_matches_reference(
            {
                "api": "openal",
                "sample_rate": 32000,
                "bits_per_sample": 24,
                "channels": 2,
            },
            {"sample_rates": [44100, 22050], "max_channels": 2, "eax_available": True},
        )

    def test_invalid_inputs_are_rejected_before_reaper_execution(self):
        with self.assertRaises(ValueError):
            plan_legacy_game_audio_reaper({"api": "unknown"})


if __name__ == "__main__":
    unittest.main()

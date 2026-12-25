from __future__ import annotations

import json
import tempfile
import unittest
import wave
from pathlib import Path

from export_audio_handoff import HandoffError, create_handoff, write_handoff


def make_wav(path: Path, *, rate: int = 48_000, channels: int = 2, width: int = 3,
             frames: int = 480) -> None:
    with wave.open(str(path), "wb") as sink:
        sink.setnchannels(channels)
        sink.setsampwidth(width)
        sink.setframerate(rate)
        sink.writeframes(b"\0" * frames * channels * width)


class AudioHandoffTests(unittest.TestCase):
    def test_writes_relative_path_pcm_metadata_and_digest(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            audio = root / "mix.wav"
            make_wav(audio)
            handoff = create_handoff(audio, root)
            self.assertEqual(handoff["schema"], "dind.audio-handoff.v1")
            self.assertEqual(handoff["asset"]["path"], "mix.wav")
            self.assertEqual(handoff["audio"]["encoding"], "pcm_s24le")
            self.assertEqual(handoff["audio"]["sample_rate_hz"], 48_000)
            self.assertEqual(handoff["audio"]["channels"], 2)
            self.assertEqual(handoff["audio"]["duration_seconds"], 0.01)
            self.assertEqual(len(handoff["asset"]["sha256"]), 64)
            destination = root / "mix.wav.dind-audio-handoff.json"
            write_handoff(handoff, destination)
            self.assertEqual(json.loads(destination.read_text())["asset"]["sha256"], handoff["asset"]["sha256"])

    def test_accepts_supported_mono_44100_16_bit(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            audio = root / "mono.wav"
            make_wav(audio, rate=44_100, channels=1, width=2, frames=441)
            handoff = create_handoff(audio, root)
            self.assertEqual(handoff["audio"]["encoding"], "pcm_s16le")
            self.assertEqual(handoff["audio"]["duration_seconds"], 0.01)

    def test_rejects_outside_asset_root(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "assets"
            root.mkdir()
            audio = Path(temporary) / "outside.wav"
            make_wav(audio)
            with self.assertRaisesRegex(HandoffError, "inside the selected asset root"):
                create_handoff(audio, root)

    def test_rejects_unsupported_sample_rate(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            audio = root / "wrong-rate.wav"
            make_wav(audio, rate=22_050)
            with self.assertRaisesRegex(HandoffError, "sample rate"):
                create_handoff(audio, root)

    def test_sidecar_output_cannot_overwrite_the_master_or_escape_project(self) -> None:
        from export_audio_handoff import validate_output_path

        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            audio = root / "master.wav"
            make_wav(audio)
            with self.assertRaisesRegex(HandoffError, "must not overwrite"):
                validate_output_path(audio, audio, root)
            outside = root.parent / "outside.json"
            with self.assertRaisesRegex(HandoffError, "must stay inside"):
                validate_output_path(outside, audio, root)

    def test_rejects_more_than_two_channels(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            audio = root / "surround.wav"
            make_wav(audio, channels=6)
            with self.assertRaisesRegex(HandoffError, "one or two channels"):
                create_handoff(audio, root)


if __name__ == "__main__":
    unittest.main()

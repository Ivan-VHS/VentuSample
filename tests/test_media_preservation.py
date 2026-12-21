import json
import tempfile
import unittest
from pathlib import Path
from tools.ventu_preserve import PreservationError, create_manifest, verify_manifest, write_manifest

class MediaPreservationTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.source = self.root / "source"
        self.archive = self.root / "archive"
        self.source.mkdir()
        (self.source / "take.wav").write_bytes(b"RIFF" + (20).to_bytes(4,"little") + b"WAVE" + b"source PCM")
        (self.source / "notes.txt").write_text("master notes",encoding="utf-8")

    def tearDown(self):
        self.temp.cleanup()

    def test_create_copy_and_verify(self):
        before=(self.source / "take.wav").read_bytes()
        manifest=create_manifest(self.source,self.archive,["take.wav","notes.txt"])
        self.assertFalse(manifest["source_modified"])
        self.assertEqual(next(record for record in manifest["records"] if record["path"] == "take.wav")["media_type"],"audio/wav")
        self.assertTrue(verify_manifest(self.archive,manifest)["valid"])
        self.assertEqual((self.source / "take.wav").read_bytes(),before)
        out=self.root / "manifest.json"
        write_manifest(manifest,out)
        self.assertEqual(json.loads(out.read_text())["schema"],manifest["schema"])

    def test_tampered_object_fails(self):
        manifest=create_manifest(self.source,self.archive,["take.wav"])
        path=self.archive / manifest["records"][0]["object_path"]
        path.write_bytes(b"tampered")
        report=verify_manifest(self.archive,manifest)
        self.assertFalse(report["valid"])
        self.assertEqual(report["results"][0]["status"],"FAIL")

    def test_traversal_and_duplicate_inputs_rejected(self):
        with self.assertRaises(PreservationError):
            create_manifest(self.source,self.archive,["../escape"])
        with self.assertRaises(PreservationError):
            create_manifest(self.source,self.archive,["notes.txt","notes.txt"])

    def test_symlink_sources_are_rejected(self):
        link=self.source / "linked.txt"
        try:
            link.symlink_to(self.source / "notes.txt")
        except (OSError, NotImplementedError):
            self.skipTest("symlink creation unavailable")
        with self.assertRaises(PreservationError):
            create_manifest(self.source,self.archive,["linked.txt"])

if __name__ == "__main__":
    unittest.main()

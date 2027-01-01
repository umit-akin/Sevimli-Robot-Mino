#!/usr/bin/env python3
"""GitHub draft files are checked before publication; no external calls in tests."""
import hashlib
from pathlib import Path
import sys
import tempfile
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "araclar"))
from yayin_varliklari import verify_draft

class DraftTests(unittest.TestCase):
    def test_exact_bytes_and_draft(self):
        tag = "v0.9.7"
        with tempfile.TemporaryDirectory() as d:
            p = Path(d)
            names = [f"Mino-Apk-Android-{tag}.apk"] + [f"Mino-C3-{tag}-ota-{n:08x}.mino" for n in range(6)]
            paths = [p / name for name in names]
            for n, f in enumerate(paths):
                f.write_bytes(bytes([n])*1234)
            assets = [{"name": f.name, "size": f.stat().st_size, "state": "uploaded", "digest": "sha256:"+hashlib.sha256(f.read_bytes()).hexdigest()} for f in paths]
            draft = {"tag_name": tag, "draft": True, "published_at": None, "assets": assets}
            self.assertEqual(verify_draft([[draft]], tag, paths), draft)
            for wrong in (
                dict(draft, draft=False), dict(draft, published_at="date"), dict(draft, assets=assets[:-1]),
                dict(draft, assets=assets[:-1]+[assets[0]]),
                dict(draft, assets=[dict(assets[0], state="new")]+assets[1:]),
                dict(draft, assets=[dict(assets[0], size=1235)]+assets[1:]),
                dict(draft, assets=[dict(assets[0], digest="sha256:"+"0"*64)]+assets[1:]),
            ):
                with self.assertRaises(ValueError): verify_draft([[wrong]], tag, paths)
            paths[0].write_bytes(bytes([7])*1234)
            with self.assertRaises(ValueError): verify_draft([[draft]], tag, paths)

if __name__ == "__main__":
    unittest.main(verbosity=2)

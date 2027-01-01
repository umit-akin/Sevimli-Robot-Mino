import re, sys, unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "araclar"))
import yayin_anasayfa as y

ROOT = Path(__file__).resolve().parents[1]
DATE = "2026-12-31T23:30:00Z"


class DuyuruTest(unittest.TestCase):
    def setUp(self):
        block = f"{y.APK_START}\n<!-- MINO:APK-VERSION:v0.9.4 -->\nEski test indirmesi\n{y.APK_END}"
        self.readme = f"# Mino\n{block}\n## Sistem mimarisi\nKorunacak kaynak\n{y.NEWS_START}\n### 31.12.2026 — v0.9.5 kaynak\nÖnceki kayıt\n{y.NEWS_END}\n"
        self.android = f"# Android\n{block}\nKurulum kılavuzu\n"
        self.changelog = "## v0.9.6 — OTA\n- OLED onayı. [OTA](belgeler/OTA.md)\n\n## v0.9.5 — Eski\n- Eski kayıt\n"

    def test_version_and_notes(self):
        for bad in ("v0.9", "v0.09.3", "v0.9.6-beta", "../v1.0.0"):
            with self.assertRaises(ValueError):
                y.version(bad)
        self.assertGreater(y.version("v0.10.0"), y.version("v0.9.9"))
        body = y.section(self.changelog, "v0.9.6")
        self.assertIn("OLED", body)
        self.assertNotIn("## v0.9.5", body)
        self.assertIn("/blob/v0.9.6/belgeler/OTA.md", y.release_notes("v0.9.6", body))
        for content in ("## v0.9.5\n- old\n", "## v0.9.6\n\n", "## v0.9.6\n- one\n## v0.9.6\n- two"):
            with self.assertRaises(ValueError):
                y.section(content, "v0.9.6")

    def test_announce_idempotent_and_preserve(self):
        body = y.section(self.changelog, "v0.9.6")
        first = y.announce(y.apk_block(self.readme, "v0.9.6"), "v0.9.6", DATE, body)
        self.assertIn("01.01.2027 — Mino v0.9.6", first)
        self.assertEqual(first.count("<!-- MINO:RELEASE:v0.9.6 -->"), 1)
        self.assertEqual(first, y.announce(y.apk_block(first, "v0.9.6"), "v0.9.6", DATE, body))
        self.assertIn("## Sistem mimarisi", first)
        self.assertIn("31.12.2026 — v0.9.5", first)
        self.assertIn("/download/v0.9.6/Mino-Apk-Android-v0.9.6.apk", first)

    def test_no_downgrade_both_pages(self):
        for page, android in ((self.readme, False), (self.android, True)):
            updated = y.apk_block(page, "v0.10.0", android)
            self.assertEqual(updated, y.apk_block(updated, "v0.9.6", android))
            self.assertIn("/download/v0.10.0/Mino-Apk-Android-v0.10.0.apk", updated)
        newer = y.announce(y.apk_block(self.readme, "v0.10.0"), "v0.10.0", DATE, "- New")
        older = y.announce(y.apk_block(newer, "v0.9.6"), "v0.9.6", DATE, "- Old")
        self.assertIn("MINO:RELEASE:v0.10.0", older)
        self.assertIn("MINO:RELEASE:v0.9.6", older)
        self.assertIn("MINO:APK-VERSION:v0.10.0", older)

    def test_real_document_markers(self):
        for path in ("README.md", "android/README.md"):
            real = (ROOT / path).read_text(encoding="utf-8")
            self.assertEqual(real.count(y.APK_START), 1)
            self.assertEqual(real.count(y.APK_END), 1)
            y.apk_block(real, "v999.999.999", path.startswith("android/"))
        real = (ROOT / "README.md").read_text(encoding="utf-8")
        self.assertEqual(real.count(y.NEWS_START), 1)
        self.assertEqual(real.count(y.NEWS_END), 1)
        self.assertTrue(real.rstrip().endswith(y.NEWS_END))
        gradle = ROOT / "android/app/build.gradle"
        if gradle.exists():
            current = "v" + re.search(r"versionName '([0-9.]+)'", gradle.read_text())[1]
            self.assertIn(current, real.split(y.NEWS_START, 1)[1])
            self.assertTrue(y.section((ROOT / "DEGISIKLIKLER.md").read_text(encoding="utf-8"), current))

    def test_guard_and_preserved_guide(self):
        with self.assertRaises(ValueError):
            y.apk_block(self.readme.replace(y.APK_END, ""), "v0.9.6")
        with self.assertRaises(ValueError):
            y.announce(self.readme.replace(y.NEWS_END, ""), "v0.9.6", DATE, "- x")
        self.assertIn("../belgeler/OTA.md", y.apk_block(self.android, "v0.9.6", True))


if __name__ == "__main__":
    unittest.main(verbosity=2)

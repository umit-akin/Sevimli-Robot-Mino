import os, re, subprocess, sys, tempfile, unittest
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

    def test_signing_identity_history(self):
        a, b, c = "a" * 64, "b" * 64, "c" * 64
        legacy = {"tag_name": "v0.9.4", "assets": [{"name": "old.apk"}], "body": None}
        marker = y.signing_history([[legacy]], a, b, "v0.9.6")
        self.assertIn(f"MINO:APK-CERT-SHA256:{a}", marker)
        self.assertIn(f"MINO:OTA-PUBLIC-SHA256:{b}", marker)
        names = ["Mino-Apk-Android-v0.9.6.apk"] + [f"Mino-C3-v0.9.6-ota-{n:08x}.mino" for n in range(6)]
        signed = {"tag_name": "v0.9.6", "assets": [{"name": name, "size": 200000, "state": "uploaded", "digest": "sha256:" + a} for name in names], "body": marker, "draft": False, "published_at": DATE}
        self.assertEqual(y.signing_history([[legacy], [signed]], a, b, "v0.9.7"), marker)
        for previous, apk, ota in (
            ([[signed]], c, b), ([[signed]], a, c),
            ([[dict(signed, body=None)]], a, b),
            ([[dict(signed, body=marker + marker)]], a, b),
            ([{}], a, b), ([[legacy]], "bad", b),
        ):
            with self.assertRaises(ValueError):
                y.signing_history(previous, apk, ota, "v0.9.7")

    def test_current_qr_survives_every_release(self):
        asset = ROOT / "belgeler/resimler/mino_guncel_indirme_qr.png"
        self.assertEqual(asset.read_bytes()[:8], bytes.fromhex("89504e470d0a1a0a"))
        url = y.BASE + "#android-uygulamas%C4%B1n%C4%B1-indir"
        for filename, android in (("README.md", False), ("android/README.md", True)):
            page = (ROOT / filename).read_text(encoding="utf-8")
            self.assertIn("mino_guncel_indirme_qr.png", page)
            self.assertIn(url, page)
            for tag in ("v0.9.6", "v0.10.0"):
                updated = y.apk_block(page, tag, android)
                self.assertIn(url, updated)
                self.assertIn("mino_guncel_indirme_qr.png", updated)
                block = updated.split(y.APK_START)[1].split(y.APK_END)[0]
                self.assertIn(f"/download/{tag}/Mino-Apk-Android-{tag}.apk", block)
                self.assertNotIn("v0.9.4.apk", block)

    def test_guard_and_preserved_guide(self):
        with self.assertRaises(ValueError):
            y.apk_block(self.readme.replace(y.APK_END, ""), "v0.9.6")
        with self.assertRaises(ValueError):
            y.announce(self.readme.replace(y.NEWS_END, ""), "v0.9.6", DATE, "- x")
        self.assertIn("../belgeler/OTA.md", y.apk_block(self.android, "v0.9.6", True))


class ImzaKurulumTest(unittest.TestCase):
    def test_placeholder_and_replacement_guards(self):
        # Isolated fake GitHub CLI: record only setting names, not key values.
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            mock = tmp / "gh"
            mock.write_text("""#!/usr/bin/env bash
set -eu
case "$1 $2" in
"auth status") exit 0;;
"secret list") printf '%s\\n' "${MOCK_SECRETS:-}";;
"variable list") printf '%s\\n' "${MOCK_VARS:-}";;
"api --paginate") test "${MOCK_API_FAIL:-0}" = 0 || exit 1; printf '%s' "${MOCK_RELEASE:-}";;
"secret set"|"variable set") test -n "$(cat)"; printf '%s %s\\n' "$1" "$3" >> "$MOCK_LOG";;
*) exit 4;;
esac
""")
            mock.chmod(0o700)
            script = str(ROOT / "araclar/imza_kurulum.sh")
            env = dict(os.environ, PATH=str(tmp) + ":" + os.environ["PATH"],
                       MOCK_LOG=str(tmp / "log"), MOCK_SECRETS="MINO_KEYSTORE_BASE64")
            cases = [
                ("default_protects", [], "", False, {}),
                ("refused", ["--replace-placeholder"], "NO\n", False, {}),
                ("pin", ["--replace-placeholder"], "YER-TUTUCU\nIMZA\n", False, {"MOCK_VARS": "MINO_OTA_PUBLIC_SHA256"}),
                ("other_secret", ["--replace-placeholder"], "YER-TUTUCU\nIMZA\n", False, {"MOCK_SECRETS": "MINO_KEYSTORE_BASE64\nMINO_KEY_PASSWORD"}),
                ("release", ["--replace-placeholder"], "YER-TUTUCU\nIMZA\n", False, {"MOCK_RELEASE": "v0.9.6"}),
                ("release_normal", [], "IMZA\n", False, {"MOCK_RELEASE": "v0.9.6", "MOCK_SECRETS": ""}),
                ("api_error", ["--replace-placeholder"], "YER-TUTUCU\nIMZA\n", False, {"MOCK_API_FAIL": "1"}),
                ("missing_placeholder", ["--replace-placeholder"], "YER-TUTUCU\nIMZA\n", False, {"MOCK_SECRETS": ""}),
                ("confirmed", ["--replace-placeholder"], "YER-TUTUCU\nIMZA\n", True, {}),
            ]
            for name, args, stdin, ok, overrides in cases:
                with self.subTest(name=name):
                    dest = tmp / name
                    proc = subprocess.run(["bash", script, *args, str(dest)], text=True,
                                          input=stdin, env={**env, **overrides}, capture_output=True)
                    self.assertEqual(proc.returncode == 0, ok)
                    self.assertEqual(dest.exists(), ok)
            self.assertEqual(set((tmp / "log").read_text().splitlines()), {
                "secret MINO_KEYSTORE_BASE64", "secret MINO_STORE_PASSWORD",
                "secret MINO_KEY_PASSWORD", "secret MINO_KEY_ALIAS", "secret MINO_OTA_PRIVATE_KEY",
                "variable MINO_APK_CERT_SHA256", "variable MINO_OTA_PUBLIC_KEY",
                "variable MINO_OTA_PUBLIC_SHA256",
            })


if __name__ == "__main__":
    unittest.main(verbosity=2)

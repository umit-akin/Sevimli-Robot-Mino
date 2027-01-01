#!/usr/bin/env python3
"""Independent signed release order checks, using only local synthetic GitHub metadata.

The first signed installation (v0.9.6) must precede the first user-installable
security update (v0.9.7); test/debug releases must not satisfy that requirement.
No actual GitHub API call, secret, key file or release mutation is involved.
"""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
TOOL = ROOT / 'araclar' / 'yayin_anasayfa.py'
APK_CERT = 'a' * 64
OTA_SHA = 'b' * 64
REPO = 'https://github.com/umit-akin/Sevimli-Robot-Mino/releases/download/'


def asset(tag, name):
    return {'name': name, 'size': 200000, 'state': 'uploaded',
            'digest': 'sha256:' + 'd' * 64,
            'browser_download_url': f'{REPO}{tag}/{name}'}


def signed(tag='v0.9.6'):
    assets = [asset(tag, f'Mino-Apk-Android-{tag}.apk')]
    assets.extend(asset(tag, f'Mino-C3-{tag}-ota-{n:08x}.mino') for n in range(1, 7))
    return {'tag_name': tag, 'draft': False, 'prerelease': True,
            'published_at': '2027-01-01T09:00:00Z', 'assets': assets,
            'body': f'<!-- MINO:APK-CERT-SHA256:{APK_CERT} -->\n<!-- MINO:OTA-PUBLIC-SHA256:{OTA_SHA} -->'}


class ReleaseOrderTest(unittest.TestCase):
    def prepare(self, tag, releases, accept):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            (p / 'DEGISIKLIKLER.md').write_text(f'## {tag} — Test\n- Yerel doğrulama.\n', encoding='utf-8')
            history, output = p / 'history.json', p / 'notes.md'
            history.write_text(json.dumps(releases), encoding='utf-8')
            result = subprocess.run([sys.executable, str(TOOL), '--root', str(p), '--tag', tag,
                                     '--prepare', str(output), '--history-json', str(history),
                                     '--apk-cert', APK_CERT, '--ota-public-sha', OTA_SHA],
                                    capture_output=True, text=True, check=False)
            with self.subTest(tag=tag, accept=accept):
                self.assertEqual(result.returncode == 0, accept, result.stderr)
                self.assertEqual(output.exists(), accept)
                if accept:
                    self.assertIn('MINO:APK-CERT-SHA256:' + APK_CERT, output.read_text())
                    self.assertIn('MINO:OTA-PUBLIC-SHA256:' + OTA_SHA, output.read_text())

    def test_bootstrap_then_update(self):
        legacy = {'tag_name': 'v0.9.4', 'draft': False, 'prerelease': True,
                  'published_at': '2026-12-31T09:00:00Z', 'body': 'Önceki test',
                  'assets': [asset('v0.9.4', 'Mino-Apk-Android-v0.9.4.apk')]}
        self.prepare('v0.9.6', [[legacy]], True)
        self.prepare('v0.9.7', [[legacy]], False)
        self.prepare('v0.9.7', [[legacy], [signed()]], True)

    def test_invalid_previous_installation(self):
        good = signed()
        cases = [dict(good, draft=True), dict(good, published_at=None),
                 dict(good, assets=good['assets'][:-1]),
                 dict(good, assets=good['assets'][1:]),
                 dict(good, assets=good['assets'] + [asset('v0.9.6', 'extra.zip')]),
                 dict(good, assets=good['assets'][:-1] + [good['assets'][1]]),
                 dict(good, body=good['body'].replace(APK_CERT, 'e' * 64)),
                 dict(good, body=good['body'].replace(OTA_SHA, 'f' * 64)),
                 dict(good, body=None),
                 dict(good, assets=[asset('v0.9.6', 'Mino-Apk-Android-v0.9.6.apk')])]
        for i, previous in enumerate(cases):
            with self.subTest(case=i):
                self.prepare('v0.9.7', [[previous]], False)

    def test_incomplete_or_inconsistent_uploads(self):
        good = signed()
        changes = [{'state': 'starter'}, {'size': 0}, {'digest': None},
                   {'digest': 'md5:' + 'd' * 32}, {'name': 'Mino-C3-v0.9.6-ota-wrong.mino'}]
        for changeset in changes:
            previous = copy.deepcopy(good)
            previous['assets'][1].update(changeset)
            with self.subTest(changes=changeset):
                self.prepare('v0.9.7', [[previous]], False)
        duplicate_pin = dict(good, body=good['body'] + '\n' + good['body'])
        self.prepare('v0.9.7', [[duplicate_pin]], False)

    def test_entire_signed_history_checked(self):
        later = signed('v0.9.7')
        self.prepare('v0.9.8', [[signed()], [later]], True)
        self.prepare('v0.9.8', [[later]], False)
        self.prepare('v0.9.8', [[signed()], [dict(later, draft=True)]], False)
        self.prepare('v0.9.8', [[signed()], [dict(later, assets=later['assets'][:-1])]], False)
        self.prepare('v0.9.8', [[signed()], [dict(later, body=later['body'].replace(APK_CERT, 'e' * 64))]], False)

    def test_unsigned_notes_preview(self):
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            (p / 'DEGISIKLIKLER.md').write_text('## v0.9.7 — Test\n- Yerel doğrulama.\n', encoding='utf-8')
            output, body = p / 'notes.md', p / 'body.md'
            result = subprocess.run([sys.executable, str(TOOL), '--root', str(p), '--tag', 'v0.9.7',
                                     '--prepare', str(output), '--body-out', str(body)],
                                    capture_output=True, text=True, check=False)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(body.read_text(), '- Yerel doğrulama.\n')
            self.assertNotIn('MINO:APK-CERT-SHA256:', output.read_text())

    def test_no_republish_or_release_downgrade(self):
        self.prepare('v0.9.6', [[signed()]], False)
        self.prepare('v0.9.7', [[signed(), signed('v0.9.7')]], False)
        self.prepare('v0.9.7', [[signed(), signed('v0.9.8')]], False)


if __name__ == '__main__':
    unittest.main(verbosity=2)

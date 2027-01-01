#!/usr/bin/env python3
"""Sürüm notlarını hazırla; doğrulanmış yayın SONRASI ana sayfayı güncelle."""
import argparse
import json
from datetime import datetime
from pathlib import Path
import re
from zoneinfo import ZoneInfo

BASE = "https://github.com/umit-akin/Sevimli-Robot-Mino"
APK_START = "<!-- MINO:APK:START -->"
APK_END = "<!-- MINO:APK:END -->"
NEWS_START = "<!-- MINO:DUYURU:START -->"
NEWS_END = "<!-- MINO:DUYURU:END -->"
TAG = r"v(0|[1-9][0-9]{0,2})\.(0|[1-9][0-9]{0,2})\.(0|[1-9][0-9]{0,2})"


def version(tag):
    m = re.fullmatch(TAG, tag)
    if not m:
        raise ValueError("Geçersiz sürüm: " + tag)
    return tuple(int(x) for x in m.groups())


def section(text, tag):
    version(tag)
    matches = list(re.finditer(r"(?m)^## " + re.escape(tag) + r"(?=\s|$)[^\n]*\n(.*?)(?=^## |\Z)", text, re.S))
    if len(matches) != 1 or not matches[0].group(1).strip():
        raise ValueError("DEGISIKLIKLER.md: tek ve dolu sürüm bölümü gerekli: " + tag)
    return matches[0].group(1).strip()


def replace_block(text, start, end, value):
    if text.count(start) != 1 or text.count(end) != 1:
        raise ValueError("Eksik veya tekrarlı duyuru işaretleri: " + start)
    left, rest = text.split(start, 1)
    _, right = rest.split(end, 1)
    return left + start + "\n" + value.strip() + "\n" + end + right


def apk_block(text, tag, android=False):
    old = text.split(APK_START, 1)[-1].split(APK_END, 1)[0]
    match = re.search(r"<!-- MINO:APK-VERSION:(" + TAG + r") -->", old)
    if not match:
        raise ValueError("APK sürüm işareti eksik")
    if version(match[1]) > version(tag):
        return text  # Gecikmiş duyuru yeni indirmenin üzerine yazamaz.
    guide = "../belgeler/OTA.md" if android else "belgeler/OTA.md"
    return replace_block(text, APK_START, APK_END, f"""<!-- MINO:APK-VERSION:{tag} -->
**[Mino Android {tag} — APK indir]({BASE}/releases/download/{tag}/Mino-Apk-Android-{tag}.apk)**

Android 8 ve üzeri · Kalıcı imzalı ön sürüm · [Sürüm notları ve robot .mino dosyaları]({BASE}/releases/tag/{tag}) · [Tüm sürümler]({BASE}/releases)

> **Kurulum:** İlk kalıcı imzalı sürüm ve OTA uyumlu robot geçişi bir defalıktır. Sonraki aynı imzalı, uyumlu sürümler uygulama üzerinden kullanıcı onayıyla güncellenir. Eski test imzası farklıysa verilerini yedeklemeden uygulamayı kaldırma. [OTA rehberi]({guide}). Fiziksel robot kabulü henüz tamamlanmadı.""")


FIRST_SIGNED = "v0.9.6"


def asset_names(tag, assets):
    """Return seven unique expected names. No unrelated archives, placeholders or partial uploads."""
    version(tag)
    if not isinstance(assets, list) or len(assets) != 7:
        raise ValueError(f"Yedi tam yayın varlığı gerekli: {tag}")
    names = [a["name"] for a in assets]
    apk = f"Mino-Apk-Android-{tag}.apk"
    pattern = r"Mino-C3-" + re.escape(tag) + r"-ota-[a-f0-9]{8}\.mino"
    if len(set(names)) != 7 or apk not in names or not all(re.fullmatch(pattern, n) for n in names if n != apk):
        raise ValueError(f"Geçersiz veya eksik donanım dosyaları: {tag}")
    for a in assets:
        if (a.get("state") != "uploaded" or not isinstance(a.get("size"), int) or a["size"] <= 0
                or not re.fullmatch(r"sha256:[0-9a-f]{64}", a.get("digest") or "")):
            raise ValueError(f"Bitmemiş veya doğrulanamamış varlık: {a['name']}")
    return names


def signing_history(pages, apk_cert, ota_public_sha, candidate_tag):
    """Enforce initial signed installation, strictly increasing tags, complete prior OTA and permanent signing identity."""
    candidate = version(candidate_tag)
    if candidate < version(FIRST_SIGNED):
        raise ValueError("İmzalı başlangıç sürümünden eski yayın reddedildi")
    pins = {"APK-CERT-SHA256": apk_cert, "OTA-PUBLIC-SHA256": ota_public_sha}
    for value in pins.values():
        if not isinstance(value, str) or not re.fullmatch(r"[0-9a-f]{64}", value):
            raise ValueError("Geçersiz yayın imza parmak izi")
    if not isinstance(pages, list) or not all(isinstance(page, list) for page in pages):
        raise ValueError("GitHub sürüm geçmişi okunamadı")
    signed = set()
    for page in pages:
        for release in page:
            if not isinstance(release, dict) or not isinstance(release.get("assets"), list):
                raise ValueError("Eksik yayın geçmişi")
            tag = release.get("tag_name", "")
            notes = release.get("body") or ""
            if tag == candidate_tag:
                raise ValueError(f"Sürüm zaten var; değiştirilmez: {tag}")
            if tag != FIRST_SIGNED and not any(a["name"].endswith(".mino") for a in release["assets"]) and not any("<!-- MINO:"+n+":" in notes for n in pins):
                continue
            if tag in signed or version(tag) >= candidate:
                raise ValueError(f"Geri sürüm veya tekrar yayın yasak: {tag}")
            if release.get("draft") is not False or not release.get("published_at"):
                raise ValueError(f"Tamamlanmamış imzalı yayın: {tag}")
            asset_names(tag, release["assets"])
            for name, value in pins.items():
                markers = re.findall(r"<!-- MINO:" + name + r":([^ ]+) -->", notes)
                if markers != [value]:
                    raise ValueError(f"Önceki OTA imzası uyuşmuyor veya doğrulanamıyor: {tag} / {name}")
            signed.add(tag)
    if candidate > version(FIRST_SIGNED) and FIRST_SIGNED not in signed:
        raise ValueError("Önce v0.9.6 kalıcı imzalı başlangıç sürümünü yayımla")
    return "\n".join(f"<!-- MINO:{name}:{value} -->" for name, value in pins.items())


def release_notes(tag, body):
    # Release sayfasında bağıl repo belge yolları çalışmaz; sürüm etiketine sabitle.
    body = re.sub(r"\]\((?!https?://|#)([A-Za-z0-9_./-]+)\)", lambda m: f"]({BASE}/blob/{tag}/{m[1]})", body)
    return f"""# Mino {tag} — İmzalı güncelleme

{body}

Android APK ve donanım profiline özel altı imzalı .mino robot güncellemesi yayımlanır. Kurulum kullanıcı onayıyla yapılır; ilk OTA geçişi ve kalıcı imza eşleşmesi için [OTA rehberini]({BASE}/blob/{tag}/belgeler/OTA.md) okuyun.

Fiziksel donanım kabulü tamamlanıncaya kadar ön sürümdür. [Tüm değişiklikler]({BASE}/blob/{tag}/DEGISIKLIKLER.md).
"""


def announce(readme, tag, published_at, body):
    version(tag)
    marker = f"<!-- MINO:RELEASE:{tag} -->"
    if readme.count(NEWS_START) != 1 or readme.count(NEWS_END) != 1:
        raise ValueError("README duyuru bölümü işaretleri eksik")
    if marker in readme:
        return readme
    date = datetime.fromisoformat(published_at.replace("Z", "+00:00")).astimezone(ZoneInfo("Europe/Istanbul")).strftime("%d.%m.%Y")
    current = readme.split(NEWS_START, 1)[1].split(NEWS_END, 1)[0]
    update = f"""{marker}
### {date} — Mino {tag}: imzalı güncelleme yayımlandı

**[APK ve robot güncellemeleri]({BASE}/releases/tag/{tag})** · Ön sürüm (gerçek cihaz kabulü bekleniyor).

{body}
"""
    return replace_block(readme, NEWS_START, NEWS_END, update + "\n" + current.strip())


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--tag", required=True)
    parser.add_argument("--prepare", type=Path, help="Sürüm notlarını üret; README değiştirme")
    parser.add_argument("--body-out", type=Path, help="Duyuru için değişiklik metnini sakla")
    parser.add_argument("--announce", type=Path, help="Onaylı yayın için hazırlanmış değişiklik metni")
    parser.add_argument("--published-at")
    parser.add_argument("--history-json", type=Path, help="Yalnız gerçek yayın için GitHub geçmişi")
    parser.add_argument("--apk-cert")
    parser.add_argument("--ota-public-sha")
    args = parser.parse_args()
    version(args.tag)
    if bool(args.prepare) == bool(args.announce):
        parser.error("--prepare veya --announce seçeneklerinden biri gerekli")
    if args.prepare:
        body = section((args.root / "DEGISIKLIKLER.md").read_text(encoding="utf-8"), args.tag)
        notes = release_notes(args.tag, body)
        if any((args.history_json, args.apk_cert, args.ota_public_sha)):
            if not all((args.history_json, args.apk_cert, args.ota_public_sha)):
                parser.error("Yayın geçmişi ve iki parmak izi birlikte gerekli")
            pins = signing_history(json.loads(args.history_json.read_text(encoding="utf-8")),
                                   args.apk_cert, args.ota_public_sha, args.tag)
            notes += "\n" + pins + "\n"
        args.prepare.write_text(notes, encoding="utf-8")
        if args.body_out:
            args.body_out.write_text(body + "\n", encoding="utf-8")
        return
    if not args.published_at:
        parser.error("--published-at gerekli")
    body = args.announce.read_text(encoding="utf-8").strip()
    if not body:
        parser.error("Boş yayın duyurusu")
    files = [args.root / "README.md", args.root / "android/README.md"]
    inputs = [p.read_text(encoding="utf-8") for p in files]
    outputs = [announce(apk_block(inputs[0], args.tag), args.tag, args.published_at, body),
               apk_block(inputs[1], args.tag, android=True)]
    for path, output in zip(files, outputs):
        path.write_text(output, encoding="utf-8")


if __name__ == "__main__":
    main()

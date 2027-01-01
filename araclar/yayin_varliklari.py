#!/usr/bin/env python3
"""Before making a GitHub draft visible, match every uploaded asset to the tested files."""
import argparse
import hashlib
import json
from pathlib import Path
from yayin_anasayfa import asset_names, version

def verify_draft(pages, tag, local_files):
    version(tag)
    candidates = [r for page in pages for r in page if r.get("tag_name") == tag]
    if len(candidates) != 1 or candidates[0].get("draft") is not True or candidates[0].get("published_at"):
        raise ValueError("Tek, yayımlanmamış taslak gerekli")
    release = candidates[0]
    files = {p.name: p for p in local_files}
    if len(files) != 7 or len(local_files) != 7:
        raise ValueError("Yedi ayrı test edilmiş dosya gerekli")
    assets = release.get("assets")
    if set(asset_names(tag, assets)) != set(files):
        raise ValueError("GitHub varlık adları yerel dosyalarla eşleşmiyor")
    for a in assets:
        p = files[a["name"]]
        with p.open("rb") as f:
            sha = hashlib.file_digest(f, "sha256").hexdigest()
        if a["size"] != p.stat().st_size or a["digest"] != "sha256:" + sha:
            raise ValueError(f"GitHub varlığı test edilen dosya ile aynı değil: {p.name}")
    return release

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--history-json", type=Path, required=True)
    ap.add_argument("--tag", required=True)
    ap.add_argument("files", nargs="+", type=Path)
    a = ap.parse_args()
    verify_draft(json.loads(a.history_json.read_text(encoding="utf-8")), a.tag, a.files)
    print("Taslak varlıkları: 7/7 ad, yükleme, boyut ve SHA-256 eşleşti; yayınlanabilir.")

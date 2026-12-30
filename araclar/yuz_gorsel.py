#!/usr/bin/env python3
"""Mino'nun yuzunu robottaki kodla cizer ve belgelerdeki resimleri uretir (kamera goruntusu degildir).

Kullanim:  python araclar/yuz_gorsel.py ADAFRUIT_GFX_SRC [--cikti belgeler/resimler]
ADAFRUIT_GFX_SRC: glcdfont.c dosyasinin bulundugu klasor (Adafruit GFX kutuphanesinin src klasoru). g++ ve pillow gerekir.
"""
import argparse, os, pathlib, subprocess, tempfile
from PIL import Image, ImageDraw, ImageFont
ROOT = pathlib.Path(__file__).resolve().parents[1]
ap = argparse.ArgumentParser(); ap.add_argument("gfx", type=pathlib.Path); ap.add_argument("--cikti", type=pathlib.Path, default=ROOT / "belgeler/resimler"); a = ap.parse_args()
if not (a.gfx / "glcdfont.c").exists(): raise SystemExit("glcdfont.c bulunamadi: " + str(a.gfx))
BG, ON, OFF, INK = (13, 24, 30), (150, 236, 255), (4, 8, 12), (214, 230, 234)

def tile(raw, k):                                    # kare -> OLED gorunumlu resim
    im = Image.frombytes("1", (128, 64), raw).convert("L").resize((128 * k, 64 * k), Image.NEAREST)
    out = Image.new("RGB", (128 * k + 12, 64 * k + 12), OFF); out.paste(Image.new("RGB", im.size, ON), (6, 6), im); return out
def frames(exe, name): b = subprocess.run([str(exe), name], capture_output=True, check=True).stdout; assert b and len(b) % 1024 == 0; return [b[i:i + 1024] for i in range(0, len(b), 1024)]
def font(size):
    for f in ("segoeui.ttf", "DejaVuSans.ttf", "arial.ttf"):
        try: return ImageFont.truetype(f, size)
        except OSError: pass
    return ImageFont.load_default()
def sheet(items, cols, k, path):
    tiles = [(tile(r, k), t) for r, t in items]; w, h = tiles[0][0].size; cw, ch, f = w + 16, h + 34, font(17)
    rows = -(-len(tiles) // cols); im = Image.new("RGB", (cols * cw + 16, rows * ch + 16), BG); d = ImageDraw.Draw(im)
    for i, (p, t) in enumerate(tiles):
        x, y = 16 + i % cols * cw, 14 + i // cols * ch; im.paste(p, (x, y)); d.text((x + w / 2, y + h + 2), t, fill=INK, font=f, anchor="ma")
    im.save(path, optimize=True); print(path.name, im.size)
def gif(raw, k, path, ms=60):
    ims = [tile(r, k).quantize(8) for r in raw]; ims[0].save(path, save_all=True, append_images=ims[1:], duration=ms, loop=0, optimize=True); print(path.name, len(ims), "kare")

with tempfile.TemporaryDirectory() as t:
    exe = pathlib.Path(t) / "ciz.exe"
    subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-O2", "-I", str(a.gfx), str(ROOT / "araclar/yuz_ciz.cpp"), "-o", str(exe)], check=True)
    a.cikti.mkdir(parents=True, exist_ok=True); src = (ROOT / "yazilim/MINO_C3/expr.h").read_text(encoding="utf-8")
    names = [l.split('"')[1] for l in src[src.index("LOOKS[MOODS]={"):].splitlines()[1:] if l.startswith('  {"')]
    raw = frames(exe, "ifadeler"); assert len(raw) == len(names)
    sheet(list(zip(raw, names)), 5, 2, a.cikti / "yuz_ifadeleri.png")
    sheet(list(zip(frames(exe, "kartlar"), ["Menü", "Ders", "Örnek alındı", "Emin olamayınca", "Ders sonu", "Uzun basma"])), 3, 2, a.cikti / "ekran_kartlari.png")
    gif(frames(exe, "acilis"), 3, a.cikti / "acilis.gif"); gif(frames(exe, "kapanis"), 3, a.cikti / "kapanis.gif")

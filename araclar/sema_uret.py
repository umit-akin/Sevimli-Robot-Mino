#!/usr/bin/env python3
"""Baglanti semasini cizer. GPIO ve tel renkleri elektronik/baglanti.csv dosyasindan okunur.

Kullanim:  python araclar/sema_uret.py [CIKTI.png]      (matplotlib gerekir)
"""
import csv, pathlib, sys
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Rectangle
ROOT = pathlib.Path(__file__).resolve().parents[1]
OUT = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "belgeler" / "resimler" / "baglanti.png"
rows = list(csv.DictReader((ROOT / "elektronik" / "baglanti.csv").open(encoding="utf-8-sig"), delimiter=";"))
RENK = {"Mavi": "#2563eb", "Mor": "#7c3aed", "Sari": "#ca8a04", "Yesil": "#15803d", "Beyaz": "#94a3b8", "Turuncu": "#ea580c", "Kahverengi": "#92400e", "Kirmizi": "#dc2626", "Siyah": "#111827", "Pembe": "#ec4899"}
net = {}
for r in rows:
    if r["Kaynak"].startswith("GPIO"): net.setdefault(r["Hat"], (r["Kaynak"], RENK[r["Renk"]]))
TAG = {"3V3": "#db2777", "GND": "#111827", "5V_AMP": "#dc2626", "5V_SERVO": "#b91c1c", "5V_C3": "#ef4444"}

fig, ax = plt.subplots(figsize=(15, 10.6), dpi=110); ax.set_xlim(0, 30); ax.set_ylim(0, 21.4); ax.axis("off")
plt.rcParams["font.family"] = ["Segoe UI", "DejaVu Sans"]
def box(x, y, w, h, title, fc="#f8fafc", sub=""):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0,rounding_size=.18", fc=fc, ec="#334155", lw=1.4, zorder=3))
    ax.text(x + w / 2, y + h - .42, title, ha="center", va="center", fontsize=11.5, weight="bold", zorder=5)
    if sub: ax.text(x + w / 2, y + h - .88, sub, ha="center", va="center", fontsize=8.5, color="#475569", zorder=5)
def line(pts, c, lw=2.2, z=2): ax.plot([p[0] for p in pts], [p[1] for p in pts], color=c, lw=lw, solid_capstyle="round", solid_joinstyle="round", zorder=z)
def tag(x, y, name, left=True):
    line([(x, y), (x + (-.35 if left else .35), y)], TAG[name], 2)
    ax.text(x + (-.45 if left else .45), y, name, ha="right" if left else "left", va="center", fontsize=8.5, color="white", weight="bold", zorder=6, bbox=dict(boxstyle="round,pad=.22", fc=TAG[name], ec="none"))
def part(x, y, w, name): ax.add_patch(Rectangle((x, y - .28), w, .56, fc="white", ec="#334155", lw=1.3, zorder=4)); ax.text(x + w / 2, y, name, ha="center", va="center", fontsize=9, zorder=5)
def cap(x, y, name):
    g = "#334155"
    for pts, lw in (([(x, y), (x, y - .5)], 1.4), ([(x - .32, y - .5), (x + .32, y - .5)], 2.4), ([(x - .32, y - .68), (x + .32, y - .68)], 2.4), ([(x, y - .68), (x, y - .95)], 1.4)): line(pts, g, lw, 4)
    ax.text(x, y - 1.12, "GND", ha="center", va="center", fontsize=7.5, color="#111827", weight="bold", zorder=6); ax.text(x + .45, y - .6, name, ha="left", va="center", fontsize=8.5, zorder=6)

for (y, h, t, c) in ((7.0, 14.0, "BAŞ (boyundan 12 tel geçer)", "#eff6ff"), (.35, 6.35, "GÖVDE", "#f0fdf4")):
    ax.add_patch(FancyBboxPatch((19.4, y), 10.3, h, boxstyle="round,pad=0,rounding_size=.25", fc=c, ec="#94a3b8", ls="--", lw=1.2, zorder=0)); ax.text(29.45, y + h - .4, t, ha="right", va="center", fontsize=10.5, weight="bold", color="#475569")

# Moduller: (ad, alt yazi, x, y, h, [(bacak, hat)])
mods = [("OLED 1,3\" SH1106", "3,3 V · I2C 0x3C", 16.95, 3.25, [("VCC", "3V3"), ("GND", "GND"), ("SDA", "SDA"), ("SCL", "SCL")]),
        ("TTP223 dokunma", "A/B köprüleri açık", 13.85, 2.75, [("VCC", "3V3"), ("GND", "GND"), ("OUT", "TOUCH")]),
        ("INMP441 mikrofon", "L/R → GND", 9.95, 3.55, [("VDD", "3V3"), ("GND+L/R", "GND"), ("SD", "MIC_SD"), ("SCK", "BCLK"), ("WS", "WS")]),
        ("SG90 tilt (eğme)", "", 7.3, 2.3, [("kahverengi", "GND"), ("kırmızı", "5V_SERVO"), ("turuncu", "TILT")]),
        ("MAX98357A", "SD ve GAIN boş", 3.0, 3.35, [("BCLK", "BCLK"), ("LRC", "WS"), ("DIN", "AMP_DIN"), ("VIN", "5V_AMP"), ("GND", "GND")]),
        ("SG90 pan (dönme)", "", .55, 2.2, [("turuncu", "PAN"), ("kırmızı", "5V_SERVO"), ("kahverengi", "GND")])]
X = 22.2; pins = {}
for name, sub, y, h, pl in mods:
    box(X, y, 4.4 if "MAX" in name else 5.4, h, name, "#ffffff", sub); top = y + h - (1.35 if sub else .9)
    for i, (p, n) in enumerate(pl):
        py = top - i * (.47 if len(pl) > 3 else .5); ax.text(X + .15, py, p, va="center", fontsize=8.8, zorder=5)
        if n in TAG: tag(X, py, n)
        else: pins.setdefault(n, []).append(py)
box(27.45, 3.5, 2.05, 1.9, "Hoparlör", "#ffffff"); ax.text(28.47, 4.25, "4-8 Ω\n1-3 W", ha="center", va="center", fontsize=8.5, zorder=5)
for dy, c in ((5.05, "#6b7280"), (4.55, "#374151")): line([(26.6, dy), (27.45, dy)], c)
ax.text(27.0, 5.35, "SPK+/−", fontsize=7.5, ha="center"); ax.text(28.47, 3.2, "GND'ye bağlama", fontsize=8, ha="center", color="#b91c1c")

# ESP32-C3
order = ["SDA", "SCL", "TOUCH", "MIC_SD", "BCLK", "WS", "TILT", "AMP_DIN", "PAN"]
box(8.6, 7.6, 5.0, 11.2, "ESP32-C3 Super Mini", "#fefce8", "USB CDC On Boot: Enabled")
cy = {n: 17.0 - i * 1.02 for i, n in enumerate(order)}
for i, n in enumerate(order):
    g, c = net[n]; y = cy[n]; ax.text(13.45, y, f"{g.replace('GPIO', 'GPIO ')}  ·  {n}", ha="right", va="center", fontsize=9.8, zorder=5)
    lane = 14.6 + [6, 5, 4, 3, 0, 1, 2, 1.0, 0][i] * .62 if n not in ("AMP_DIN", "PAN") else (15.84 + .62 if n == "AMP_DIN" else 15.84 + 1.24)
    ys = pins[n]
    line([(13.6, y), (lane, y)], c)
    line([(lane, max([y, *ys])), (lane, min([y, *ys]))], c)
    for py in ys: line([(lane, py), (X, py)], c)
    if len(ys) > 1: ax.plot([lane], [ys[0]], "o", color=c, ms=7, zorder=4);
    if min(ys) < y < max(ys): ax.plot([lane], [y], "o", color=c, ms=7, zorder=4)
for y, n in ((15.6, "5V_C3"), (14.7, "GND"), (13.8, "3V3")): tag(8.6, y, n); ax.text(8.75, y, {"5V_C3": "5V", "GND": "GND", "3V3": "3V3 (çıkış)"}[n], va="center", fontsize=9.8, zorder=5)
ax.text(11.1, 7.95, "GPIO 2, 8, 9 boş (açılış pinleri)", ha="center", fontsize=8.8, color="#475569", zorder=5)
ax.text(.45, 13.6, "R2 100 kΩ: MIC_SD–GND\nR1 47 kΩ: AMP_DIN–GND", fontsize=8.6, va="top", zorder=5, color="#334155")
ax.text(.45, 12.2, "GPIO 21: isteğe bağlı titreşim\n(MOSFET ile, varsayılan kapalı)", fontsize=8.6, va="top", zorder=5, color="#334155")

# Guc karti
box(.4, .6, 13.7, 6.1, "Güç kartı (24,5 × 30 mm delikli plaket)", "#fff7ed")
ax.text(.55, 3.95, "5 V 3 A\nadaptör", ha="left", va="center", fontsize=9.5, weight="bold", zorder=6); red = "#dc2626"
line([(1.95, 3.95), (2.6, 3.95)], red, 3, 4); line([(2.6, 5.1), (2.6, 2.7)], red, 3, 4); ax.plot([2.6], [3.95], "o", color=red, ms=7, zorder=5); ax.text(.55, 3.1, "(−) → GND", ha="left", fontsize=8.5, zorder=6)
line([(2.6, 5.1), (11.6, 5.1)], red, 2.6, 4); part(3.2, 5.1, 2.3, "F1 PTC 1,1 A"); ax.text(12.0, 5.1, "5V_SERVO", va="center", fontsize=8.8, color="white", weight="bold", zorder=6, bbox=dict(boxstyle="round,pad=.25", fc=TAG["5V_SERVO"], ec="none"))
line([(2.6, 2.7), (12.0, 2.7)], red, 2.6, 4); part(3.2, 2.7, 2.3, "F2 PTC 1,1 A")
line([(7.3, 2.7), (7.3, 3.6), (11.6, 3.6)], red, 2.2, 4); ax.plot([7.3], [2.7], "o", color=red, ms=6, zorder=5); ax.text(12.0, 3.6, "5V_AMP", va="center", fontsize=8.8, color="white", weight="bold", zorder=6, bbox=dict(boxstyle="round,pad=.25", fc=TAG["5V_AMP"], ec="none"))
part(8.0, 2.7, 1.25, "D1 ▶|"); part(9.75, 2.7, 1.35, "JP1"); ax.text(12.0, 2.7, "5V_C3", va="center", fontsize=8.8, color="white", weight="bold", zorder=6, bbox=dict(boxstyle="round,pad=.25", fc=TAG["5V_C3"], ec="none"))
ax.text(10.4, 2.12, "USB takmadan önce JP1'i çıkar", ha="center", fontsize=8.8, color="#b91c1c", weight="bold", zorder=6)
for x, y, t in ((6.3, 5.1, "C1 1000 µF"),): cap(x, y, t)
cap(6.4, 2.7, "")
ax.text(8.9, 1.35, "C2 10 µF + C4 100 nF\n(amplifikatörün dibinde)", fontsize=8.2, ha="center", va="center", zorder=6)
ax.text(.45, 14.1, "Kart üstündeki ek parçalar", fontsize=9.5, weight="bold", color="#334155")
ax.text(.4, 20.3, "Mino v0.5.0 bağlantı şeması", fontsize=17, weight="bold"); ax.text(.4, 19.6, "Aynı adlı etiketler birbirine bağlıdır. Bütün GND'ler güç kartında birleşir.\nKaynak: elektronik/baglanti.csv", fontsize=9.8, color="#475569", va="top")
OUT.parent.mkdir(parents=True, exist_ok=True); fig.savefig(OUT, bbox_inches="tight", facecolor="white"); print(OUT)

#!/usr/bin/env python3
"""Belge denetimi: kilavuzlardaki baglantilar, sayilar, pinler, ayarlar ve komutlar kaynak dosyalarla ayni mi?

Kullanim:  python testler/belge_denetimi.py      (ek paket gerekmez)
"""
import csv, pathlib, re, struct, sys
from collections import Counter
ROOT = pathlib.Path(__file__).resolve().parents[1]
for s in (sys.stdout, sys.stderr): s.reconfigure(encoding="utf-8", errors="replace")
bad = 0
def check(ok, text):
    global bad; bad += not ok; print(("GECTI  " if ok else "KALDI  ") + text)
def read(p): return (ROOT / p).read_text(encoding="utf-8-sig")
docs = {p.relative_to(ROOT).as_posix(): p.read_text(encoding="utf-8") for p in sorted(ROOT.rglob("*.md"))}
MONTAJ, KABLO, YAZ, OKU = (docs[k] for k in ("belgeler/MONTAJ.md", "belgeler/KABLOLAMA.md", "belgeler/YAZILIM.md", "README.md"))
num = lambda s: float(s.replace(",", "."))

# 1. Baglantilar ve resimler
broken = [f"{d} -> {l}" for d, t in docs.items() for l in re.findall(r"\]\(([^)#\s]+)[^)]*\)", t) if not re.match(r"[a-z]+:", l) and not (ROOT / d).parent.joinpath(l).exists()]
check(not broken, f"{len(docs)} belgede kirik yerel baglanti yok {broken or ''}")
# Every catalog image must be linked, but other, valid image folders are allowed.
# Broken local links (including images outside the catalog) are checked above.
catalog = (ROOT / "belgeler/resimler").resolve()
pics = {p.name for p in catalog.iterdir() if p.suffix in (".png", ".gif")}
used = set()
for d, t in docs.items():
    for l in re.findall(r"\]\(([^)\s]+\.(?:png|gif))\)", t):
        if re.match(r"[a-z]+:", l): continue
        linked = ((ROOT / d).parent / l).resolve()
        if linked.parent == catalog: used.add(linked.name)
check(pics == used, f"resimlerin hepsi kullaniliyor ({len(pics)}) {sorted(pics ^ used) or ''}")
cmds = {c for t in docs.values() for c in re.findall(r"python ((?:testler|araclar)/\w+\.py)", t)}
check(all((ROOT / c).exists() for c in cmds), f"belgelerdeki {len(cmds)} betik yolu var")

RAPOR = docs["belgeler/RAPOR.md"]; found = len(re.findall(r"^\| [MYEB]\d+ \|", RAPOR, re.M)); told = re.search(r"(\d+) bulgunun tamamı", OKU)
check(bool(told) and int(told[1]) == found, f"README bulgu sayisi = rapor ({found})")

# 2. Vidalar: montaj metnindeki sayilarla malzeme listesi
bom = {r["Parca"]: int(r["Adet"]) for r in csv.DictReader((ROOT / "elektronik/malzemeler.csv").open(encoding="utf-8-sig", newline=""), delimiter=";")}
part = MONTAJ[MONTAJ.index("## 6."):MONTAJ.index("## 8.")]; cnt = Counter()
for n, size in re.findall(r"(\d+) adet (M2x\d+)", part): cnt[size] += int(n)
for size in ("M2x20", "M2x10", "M2x8", "M2x6"): check(cnt[size] == bom[size], f"{size}: montaj adimlari toplami {cnt[size]}, malzeme listesi {bom[size]}")

# 3. STL adlari: tablo = klasor
stl = {p.stem for p in (ROOT / "mekanik/STL").glob("*.stl")}; named = {s for s in stl if re.search(rf"`{s}`", MONTAJ)}
check(stl == named, f"{len(stl)} STL'nin hepsi MONTAJ.md'de geciyor {sorted(stl - named) or ''}")
table = set(re.findall(r"`(\w+)`", MONTAJ[MONTAJ.index("## 2."):MONTAJ.index("## 4.")]))
check(table <= stl, f"kupon ve baski tablolarindaki her parca icin STL var {sorted(table - stl) or ''}")

AKS = docs["aksesuarlar/README.md"]; aks = {p.stem for p in (ROOT / "aksesuarlar/STL").glob("*.stl")}; named = set(re.findall(r"`(\w+)`", AKS[AKS.index("## Parçalar"):AKS.index("## Baskı")]))
check(aks == named, f"{len(aks)} aksesuar STL'si = aksesuarlar/README.md tablosu {sorted(aks ^ named) or ''}")
check(not stl & aks, "aksesuar STL'leri ana parcalardan ayri klasorde")
yuva = len(re.findall(r"^\| Yuva \d", AKS, re.M)); check(yuva == 7 and bom["Miknatis"] >= 7 + 10, f"aksesuar belgesinde {yuva} yuva; malzeme listesinde {bom['Miknatis']} miknatis (robotta 7, her aksesuarda 1 veya 2)")

# 4. Servo olculeri: tablo = olculer.scad, kabul araligi icinde
scad = {k: v for k, v in re.findall(r"\b([A-Z][A-Z0-9_]*)\s*=\s*([-\d.]+)\s*;", read("mekanik/kaynak/olculer.scad"))}
rows = re.findall(r"^\| [^|]+ \| ([\d,x ]+) mm \| ([^|]+) \| ([^|]+) \|$", MONTAJ, re.M)
check(len(rows) == 5, f"servo olcu tablosunda 5 satir ({len(rows)})")
for val, rng, names in rows:
    for v, r, n in zip(val.split(" x "), rng.split(" x "), re.findall(r"`(\w+)`", names)):
        lo, hi = map(num, r.split("–")); check(num(v) == float(scad[n]) and lo < num(v) < hi, f"{n}: tablo {v}, olculer.scad {scad[n]}, kabul {r.strip()}")

# 5. Yazilim ayarlari, pinler, komutlar
cfg = read("yazilim/MINO_C3/config.h"); app = read("yazilim/MINO_C3/app.cpp"); val = {k: v for k, v in re.findall(r"\b([A-Z][A-Z0-9_]*)=(-?\w+)", cfg)} | {k: v for k, v in re.findall(r"#define (\w+) (\d+)", cfg)}
for names, d in re.findall(r"^\| (`[A-Z][^|]*`) \| (\w+) \|", YAZ, re.M):
    for n in re.findall(r"`(\w+)`", names): check(val.get(n) == d, f"varsayilan {n} = {d}")
name = {"SDA": "SDA", "SCL": "SCL", "PAN": "PAN", "TILT": "TILT", "TOUCH": "TOUCH", "MIC_SD": "MIC", "BCLK": "BCLK", "WS": "WS", "AMP_DIN": "AMP", "TITRESIM": "HAPTIC"}; seen = set()
for g, h in re.findall(r"^\| ([\d, ]+) \| ([A-Z_, ]+) \|", KABLO, re.M):
    for a, b in zip(g.split(", "), h.split(", ")): seen.add(b); check(val[name[b]] == a, f"KABLOLAMA: GPIO{a} = {b}")
check(seen == set(name), "KABLOLAMA pin tablosunda 10 islevin hepsi var")
words = {w for row in re.findall(r"^\| ((?:`[a-z][^|]*?)) \|", YAZ[YAZ.index("## Seri komutlar"):YAZ.index("## Dosyalar")], re.M) for c in re.findall(r"`([a-z]+)", row) for w in [c]}
miss = sorted(w for w in words if not re.search(rf'strcmp\(s,"{w}"\)', app)); check(not miss, f"{len(words)} seri komutun hepsi app.cpp'de var {miss or ''}")
pl, tl = int(val["PAN_LIMIT"]), int(val["TILT_LIMIT"]); check(pl < float(scad["PAN_DUR"]) and f"neck jog 0 {pl}" in MONTAJ and f"neck jog {tl} 0" in MONTAJ, f"kalibrasyon komutlari yazilim sinirinda (pan {pl}, tilt {tl}), durdurucunun icinde")
k = int(val["PAN_US10_PER_DEG"]); check(f"`PAN_US10_PER_DEG = {k * pl} / ölçülen derece`" in MONTAJ and f"`TILT_US10_PER_DEG = {k * tl} / ölçülen derece`" in MONTAJ, f"kalibrasyon formulleri: {k * pl} ve {k * tl}")

CORE = set("network.h wifi.h client.h server.h udp.h update.h webserver.h preferences.h wire.h spi.h fs.h sd.h usb.h ticker.h esp.h stream.h print.h matter.h zigbee.h esp_i2s.h eth.h eeprom.h dnsserver.h esp32-hal.h binary.h wstring.h printable.h hardwareserial.h".split())
clash = [p.name for p in (ROOT / "yazilim/MINO_C3").glob("*.h") if p.name.lower() in CORE]; check(not clash, f"taslak dosya adlari ESP32 cekirdegininkilerle cakismiyor (Windows) {clash or ''}")

# 6. Mekanik denetimin sabitleri olculer.scad ile ayni
mek = read("testler/mekanik_denetim.py"); m = re.search(r"HEAD_Z, AY, AZ, E, DT = ([\d., ]+)", mek); got = [float(x) for x in m[1].split(",")]
want = [float(scad[k]) for k in ("HEAD_Z", "AY", "AZ", "E")]; check(got[:4] == want and abs(got[4] - want[3] - 6.8) < 1e-9, f"mekanik_denetim.py sabitleri olculer.scad ile ayni {got}")

# 7. STL basilabilir mi: tabla z=0'da, 180 mm'lik yaziciya sigiyor
for p in sorted((ROOT / "mekanik/STL").glob("*.stl")) + sorted((ROOT / "aksesuarlar/STL").glob("*.stl")):
    b = p.read_bytes(); n = struct.unpack_from("<I", b, 80)[0]; lo, hi = [1e9] * 3, [-1e9] * 3; whole = len(b) == 84 + 50 * n
    for i in range(n if whole else 0):
        v = struct.unpack_from("<9f", b, 96 + 50 * i)
        for j in range(9): lo[j % 3] = min(lo[j % 3], v[j]); hi[j % 3] = max(hi[j % 3], v[j])
    size = [hi[j] - lo[j] for j in range(3)]; check(whole and n > 0 and abs(lo[2]) < .01 and max(size) < 180, f"STL {p.stem}: {size[0]:.0f} x {size[1]:.0f} x {size[2]:.0f} mm, tablada")

# 8. Paylasima uygunluk
files = [p for p in ROOT.rglob("*") if p.is_file() and "__pycache__" not in p.parts]
check(not any(p.name == "net_secrets.h" for p in files), "net_secrets.h pakette yok")
leak = [p.relative_to(ROOT).as_posix() for p in files if p.suffix in (".md", ".py", ".h", ".cpp", ".ino", ".scad", ".csv", ".yml", ".java", ".gradle") and re.search(r"[A-Z]:\\Users\\|AppData|[\w.]+@(?:gmail|hotmail|outlook)\.", p.read_text(encoding="utf-8", errors="replace")) and p.name != "belge_denetimi.py"]
check(not leak, f"kisisel yol veya e-posta yok {leak or ''}")
mit, cc = read("LICENSE"), read("LISANS-CIZIMLER.md"); check("MIT License" in mit and "creativecommons.org/licenses/by/4.0" in cc and "](LICENSE)" in OKU and "](LISANS-CIZIMLER.md)" in OKU, "lisanslar: yazilim MIT, cizimler CC BY 4.0, README ikisine de baglaniyor")
print(f"\nBELGE DENETIMI {'GECTI' if not bad else f'KALDI ({bad})'}"); raise SystemExit(bool(bad))

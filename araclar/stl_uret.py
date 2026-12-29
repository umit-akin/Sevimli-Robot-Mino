#!/usr/bin/env python3
"""Butun STL dosyalarini OpenSCAD kaynagindan yeniden uretir (paralel).

Kullanim:  python araclar/stl_uret.py [parca ...] [--referans KLASOR]
OpenSCAD 2021.01 gerekir. PATH'te degilse OPENSCAD ortam degiskenine openscad.com yolunu yaz.
Her STL, baskiya uygun yone cevrilip z=0'a oturtulur. --referans, denetim icin montaj konumundaki halini yazar.
"""
import argparse, concurrent.futures as cf, os, pathlib, shutil, struct, subprocess, tempfile, time
ROOT = pathlib.Path(__file__).resolve().parents[1]
SRC, OUT = ROOT / "mekanik/kaynak", ROOT / "mekanik/STL"
# ad: (kaynak, part, baski donusu)   donus: x90 = x ekseni cevresinde +90 vb.
PARTS = {
    "govde_on": ("govde", "on", ""), "govde_arka": ("govde", "arka", ""), "taban": ("govde", "taban", ""),
    "sasi": ("govde", "sasi", ""), "servo_tablasi": ("govde", "servo_tablasi", "x180"),
    "donen_tabla": ("govde", "donen_tabla", ""), "kart_klipsi_x8": ("govde", "klips", ""),
    "bas_on": ("bas", "on", "x180"), "bas_arka": ("bas", "arka", ""), "bas_arka_izgarasiz": ("bas", "arka_duz", ""),
    "tilt_braketi": ("bas", "braket", "x180"), "tilt_diregi": ("bas", "direk", "y90"),
    "oled_adaptor_sol": ("bas", "oled_sol", ""), "oled_adaptor_sag": ("bas", "oled_sag", ""),
    "vizor_kalibi": ("bas", "kalip", ""), "vizor_mastari": ("bas", "kalip_mastar", ""),
    "KUPON_servo_yuvasi": ("kupon", "servo", ""), "KUPON_boynuz": ("kupon", "boynuz", ""),
    "KUPON_vida_ve_kart": ("kupon", "vida", ""),
}
REFS = {"REF_vizor": ("bas", "vizor"), "REF_oled": ("bas", "oled_zarf"),
        "REF_pan_govde": ("govde", "pan_servo_govde"), "REF_pan_boynuz": ("govde", "pan_boynuz"),
        "REF_tilt_govde": ("bas", "tilt_servo_govde"), "REF_tilt_boynuz": ("bas", "tilt_boynuz"),
        "REF_vida_govde": ("govde", "vida_govde"), "REF_pan_durdurucu": ("govde", "pan_durdurucu"), "REF_vida_tabla": ("govde", "vida_tabla"), "REF_kartlar": ("govde", "kartlar"),
        "REF_vida_bas": ("bas", "vida_bas"), "REF_vida_pivot": ("bas", "vida_pivot"), "REF_bas_moduller": ("bas", "bas_moduller")}

def openscad():
    exe = os.environ.get("OPENSCAD") or shutil.which("openscad.com") or shutil.which("openscad") or r"C:\Program Files\OpenSCAD\openscad.com"
    if not pathlib.Path(exe).exists():
        raise SystemExit("OpenSCAD bulunamadi. OPENSCAD ortam degiskenine openscad.com yolunu yaz.")
    return exe

def render(exe, src, part, out):
    r = subprocess.run([exe, "-o", str(out), "-D", f'part="{part}"', str(SRC / f"{src}.scad")], capture_output=True, text=True, encoding="utf-8", errors="replace")
    bad = [l for l in r.stderr.splitlines() if "WARNING" in l or "ERROR" in l]
    if r.returncode or bad:
        raise RuntimeError(f"{src}:{part}\n" + "\n".join(bad or r.stderr.splitlines()[-8:]))

def read_ascii(p):
    pts, tri = [], []
    for line in p.open(encoding="ascii"):
        w = line.split()
        if w and w[0] == "vertex":
            tri.append((float(w[1]), float(w[2]), float(w[3])))
            if len(tri) == 3: pts.append(tri); tri = []
    return pts

TURN = {"": lambda v: v, "x180": lambda v: (v[0], -v[1], -v[2]), "y90": lambda v: (v[2], v[1], -v[0]), "y-90": lambda v: (-v[2], v[1], v[0])}

def write_binary(tris, out, turn=""):
    f = TURN[turn]; tris = [[f(v) for v in t] for t in tris]
    if turn is not None and out.parent == OUT:
        lo = [min(v[k] for t in tris for v in t) for k in range(3)]; hi = [max(v[k] for t in tris for v in t) for k in range(3)]
        d = (-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2])
        tris = [[tuple(v[k] + d[k] for k in range(3)) for v in t] for t in tris]
    b = bytearray(b"MINO v0.5".ljust(80, b" ")); b += struct.pack("<I", len(tris))
    for a, c, e in tris:
        u = [c[k] - a[k] for k in range(3)]; w = [e[k] - a[k] for k in range(3)]
        n = (u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]); m = sum(x * x for x in n) ** .5 or 1
        b += struct.pack("<12fH", *(x / m for x in n), *a, *c, *e, 0)
    out.write_bytes(b)

def main():
    ap = argparse.ArgumentParser(); ap.add_argument("parca", nargs="*"); ap.add_argument("--referans", type=pathlib.Path)
    a = ap.parse_args(); exe = openscad(); OUT.mkdir(parents=True, exist_ok=True)
    if a.referans: a.referans.mkdir(parents=True, exist_ok=True)
    jobs = {k: v for k, v in PARTS.items() if not a.parca or k in a.parca}
    if a.referans: jobs.update({k: (*v, None) for k, v in REFS.items() if not a.parca or k in a.parca})
    if unknown := set(a.parca) - set(PARTS) - set(REFS): raise SystemExit(f"Bilinmeyen parca: {sorted(unknown)}")
    start = time.time(); failed = 0
    with tempfile.TemporaryDirectory() as t, cf.ThreadPoolExecutor(max(1, os.cpu_count() or 1)) as pool:
        def one(name):
            src, part, turn = jobs[name]; t0 = time.time(); tmp = pathlib.Path(t) / f"{name}.stl"
            render(exe, src, part, tmp); tris = read_ascii(tmp)
            if turn is not None: write_binary(tris, OUT / f"{name}.stl", turn)
            if a.referans: write_binary(tris, a.referans / f"{name}.stl")
            return f"{name:22s} {len(tris):6d} ucgen {time.time() - t0:5.0f} sn"
        for name, fut in [(n, pool.submit(one, n)) for n in jobs]:
            try: print(fut.result(), flush=True)
            except Exception as e: failed += 1; print(f"KALDI {name}: {e}", flush=True)
    print(f"{len(jobs) - failed}/{len(jobs)} parca, {time.time() - start:.0f} sn")
    raise SystemExit(1 if failed else 0)

if __name__ == "__main__":
    main()

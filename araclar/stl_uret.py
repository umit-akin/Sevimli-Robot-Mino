#!/usr/bin/env python3
"""Butun STL dosyalarini OpenSCAD kaynagindan yeniden uretir (paralel).

Kullanim:  python araclar/stl_uret.py [parca ...] [--referans KLASOR]
OpenSCAD 2021.01 gerekir. PATH'te degilse OPENSCAD ortam degiskenine openscad.com yolunu yaz.
Her STL, baskiya uygun yone cevrilip z=0'a oturtulur. --referans, denetim icin montaj konumundaki halini yazar.
"""
import argparse, concurrent.futures as cf, math, os, pathlib, re, shutil, struct, subprocess, tempfile, time
ROOT = pathlib.Path(__file__).resolve().parents[1]
SRC, OUT, AKS = ROOT / "mekanik/kaynak", ROOT / "mekanik/STL", ROOT / "aksesuarlar/STL"
WIDE = ROOT / "mekanik/STL_genis_boyun"
HAPTIC = ROOT / "mekanik/STL_titresim"
HAPTIC_PARTS = {"taban_titresim": ("govde", "taban_titresim", ""), "titresim_yuvasi_x2": ("titresim_yuvasi", "yuva", "")}
WIDE_PARTS = {"bas_on", "bas_arka", "bas_arka_izgarasiz", "oled_adaptor_sag", "boyun_flex"}
# ad: (kaynak, part, baski donusu)   donus: x90 = x ekseni cevresinde +90 vb.
PARTS = {
    "govde_on": ("govde", "on", ""), "govde_arka": ("govde", "arka", ""), "taban": ("govde", "taban", ""),
    "sasi": ("govde", "sasi", ""), "servo_tablasi": ("govde", "servo_tablasi", "x180"),
    "donen_tabla": ("govde", "donen_tabla", ""), "boyun_flex": ("govde", "boyun_flex", ""), "kart_klipsi_x8": ("govde", "klips", ""),
    "bas_on": ("bas", "on", "x180"), "bas_arka": ("bas", "arka", ""), "bas_arka_izgarasiz": ("bas", "arka_duz", ""),
    "tilt_braketi": ("bas", "braket", "x180"), "tilt_diregi": ("bas", "direk", "y90"),
    "oled_adaptor_sol": ("bas", "oled_sol", ""), "oled_adaptor_sag": ("bas", "oled_sag", ""),
    "vizor_kalibi": ("bas", "kalip", ""), "vizor_mastari": ("bas", "kalip_mastar", ""),
    "KUPON_servo_yuvasi": ("kupon", "servo", ""), "KUPON_boynuz": ("kupon", "boynuz", ""),
    "KUPON_vida_ve_kart": ("kupon", "vida", ""),
}
# Aksesuarlar aksesuarlar/STL icine yazilir. "KULAK" gibi donus: o yuvanin dogrultusu yukari bakar (olculer.scad).
AKSESUAR = {
    "arkalik_sivri": ("aksesuar", "arkalik", ""), "dino_sirti": ("aksesuar", "dino", ""),
    "kulak_sag": ("aksesuar", "kulak", "x180"), "kulak_ic_sag": ("aksesuar", "kulak_ic", "x180"),
    "kurdele": ("aksesuar", "kurdele", "x180"), "anten_sap_sag": ("aksesuar", "anten_sap", "KULAK"), "anten_top_x2": ("aksesuar", "anten_top", ""),
    "rozet": ("aksesuar", "rozet", "GOGUS"), "rozet_isaret": ("aksesuar", "rozet_isaret", "GOGUS"),
    "penguen_kanadi_sag": ("aksesuar", "kanat", "KOL"), "robot_kolu_sag": ("aksesuar", "robot_kol", "KOL"),
}
PARTS |= AKSESUAR
AYNA = {n: n[:-3] + "sol" for n in AKSESUAR if n.endswith("_sag")}      # sol parcalar sagin aynasi; ikisi birlikte yazilir
REFS = {"REF_vizor": ("bas", "vizor"), "REF_oled": ("bas", "oled_zarf"),
        "REF_pan_govde": ("govde", "pan_servo_govde"), "REF_pan_boynuz": ("govde", "pan_boynuz"),
        "REF_tilt_govde": ("bas", "tilt_servo_govde"), "REF_tilt_boynuz": ("bas", "tilt_boynuz"),
        "REF_vida_govde": ("govde", "vida_govde"), "REF_pan_durdurucu": ("govde", "pan_durdurucu"), "REF_vida_tabla": ("govde", "vida_tabla"), "REF_kartlar": ("govde", "kartlar"),
        "REF_miknatis_bas": ("bas", "miknatis"), "REF_miknatis_govde": ("govde", "miknatis"), "REF_dis_bas": ("bas", "dis"), "REF_dis_govde": ("govde", "dis"),
        "REF_miknatis_aks_bas": ("aksesuar", "miknatis_bas"), "REF_miknatis_aks_govde": ("aksesuar", "miknatis_govde"),
        "REF_vida_bas": ("bas", "vida_bas"), "REF_vida_pivot": ("bas", "vida_pivot"), "REF_bas_moduller": ("bas", "bas_moduller")}

def openscad():
    exe = os.environ.get("OPENSCAD") or shutil.which("openscad.com") or shutil.which("openscad") or r"C:\Program Files\OpenSCAD\openscad.com"
    if not pathlib.Path(exe).exists():
        raise SystemExit("OpenSCAD bulunamadi. OPENSCAD ortam degiskenine openscad.com yolunu yaz.")
    return exe

def render(exe, src, part, out, wide=False):
    r = subprocess.run([exe, "-o", str(out), "-D", f'part="{part}"', *(["-D", "WIDE_TILT=true"] if wide and src in ("bas","govde") else []), str(SRC / f"{src}.scad")], capture_output=True, text=True, encoding="utf-8", errors="replace")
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
def up(name):
    n = [float(x) for x in re.search(rf"YUVA_{name}_N=\[([^\]]+)\]", (SRC / "olculer.scad").read_text(encoding="utf-8"))[1].split(",")]
    m = math.sqrt(sum(x * x for x in n)); ct, f = n[2] / m, math.atan2(n[1], n[0]); st, cf_, sf = math.sqrt(1 - ct * ct), math.cos(f), math.sin(f)
    def turn(v): x, y = v[0] * cf_ + v[1] * sf, -v[0] * sf + v[1] * cf_; return (x * ct - v[2] * st, y, x * st + v[2] * ct)
    return turn
TURN |= {k: up(k) for k in ("KULAK", "GOGUS", "KOL")}

def write_binary(tris, out, turn=""):
    f = TURN[turn]; tris = [[f(v) for v in t] for t in tris]
    if turn is not None and out.parent in (OUT, AKS, WIDE, HAPTIC):
        lo = [min(v[k] for t in tris for v in t) for k in range(3)]; hi = [max(v[k] for t in tris for v in t) for k in range(3)]
        d = (-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2])
        tris = [[tuple(v[k] + d[k] for k in range(3)) for v in t] for t in tris]
    b = bytearray(b"MINO v0.6".ljust(80, b" ")); b += struct.pack("<I", len(tris))
    for a, c, e in tris:
        u = [c[k] - a[k] for k in range(3)]; w = [e[k] - a[k] for k in range(3)]
        n = (u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]); m = sum(x * x for x in n) ** .5 or 1
        b += struct.pack("<12fH", *(x / m for x in n), *a, *c, *e, 0)
    out.write_bytes(b)

def main():
    ap = argparse.ArgumentParser(); ap.add_argument("parca", nargs="*"); ap.add_argument("--referans", type=pathlib.Path)
    ap.add_argument("--genis", action="store_true"); ap.add_argument("--titresim", action="store_true"); ap.add_argument("--workers", type=int, default=min(4, os.cpu_count() or 1))
    a = ap.parse_args(); exe = openscad(); OUT.mkdir(parents=True, exist_ok=True); AKS.mkdir(parents=True, exist_ok=True)
    if a.titresim: HAPTIC.mkdir(parents=True, exist_ok=True)
    if a.genis: WIDE.mkdir(parents=True, exist_ok=True)
    if a.referans: a.referans.mkdir(parents=True, exist_ok=True)
    jobs = {k: v for k, v in PARTS.items() if not a.parca or k in a.parca}
    if a.titresim: jobs = {k:v for k,v in HAPTIC_PARTS.items() if not a.parca or k in a.parca}
    if a.genis and not a.referans: jobs = {k:v for k,v in jobs.items() if k in WIDE_PARTS}
    if a.referans and not a.titresim: jobs.update({k: (*v, None) for k, v in REFS.items() if not a.parca or k in a.parca})
    if unknown := set(a.parca) - set(PARTS) - set(REFS) - set(HAPTIC_PARTS): raise SystemExit(f"Bilinmeyen parca: {sorted(unknown)}")
    start = time.time(); failed = 0
    with tempfile.TemporaryDirectory() as t, cf.ThreadPoolExecutor(max(1, a.workers)) as pool:
        def one(name):
            src, part, turn = jobs[name]; t0 = time.time(); tmp = pathlib.Path(t) / f"{name}.stl"
            render(exe, src, part, tmp, a.genis); tris = read_ascii(tmp)
            for k in ("sag", "sol") if name in AYNA else (None,):
                n = AYNA[name] if k == "sol" else name; flip = lambda ts: [[(-v[0], v[1], v[2]) for v in (t[0], t[2], t[1])] for t in ts] if k == "sol" else ts
                if turn is not None and (not a.genis or name in WIDE_PARTS): write_binary(flip([[TURN[turn](v) for v in t] for t in tris]), (HAPTIC if a.titresim else WIDE if a.genis else AKS if name in AKSESUAR else OUT) / f"{n}.stl")
                if a.referans: write_binary(flip(tris), a.referans / f"{n}.stl")
            return f"{name:22s} {len(tris):6d} ucgen {time.time() - t0:5.0f} sn"
        for name, fut in [(n, pool.submit(one, n)) for n in jobs]:
            try: print(fut.result(), flush=True)
            except Exception as e: failed += 1; print(f"KALDI {name}: {e}", flush=True)
    print(f"{len(jobs) - failed}/{len(jobs)} parca, {time.time() - start:.0f} sn")
    raise SystemExit(1 if failed else 0)

if __name__ == "__main__":
    main()

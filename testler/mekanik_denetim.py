#!/usr/bin/env python3
"""Mekanik denetim: ag butunlugu, montaj carpismalari, boyun hareket sinirlari, takma yollari, tornavida erisimi.

Kullanim:  python testler/mekanik_denetim.py REFERANS_KLASORU [--adim 0.35]
Referans klasoru:  python araclar/stl_uret.py --referans REFERANS_KLASORU
numpy ve vtk gerekir. Parcalar montaj konumunda okunur; bir parcanin yuzeyinden alinan noktalar digerinin
icinde mi diye isaretli uzaklikla bakilir. Bu, olcu denetimidir; mukavemet, surtunme ve gercek parca olcusu denetlenmez.
"""
import argparse, concurrent.futures as cf, math, os, pathlib, sys, time
import numpy as np, vtk
from vtk.util.numpy_support import vtk_to_numpy, numpy_to_vtk, numpy_to_vtkIdTypeArray
for s in (sys.stdout, sys.stderr): s.reconfigure(encoding="utf-8", errors="replace")
HEAD_Z, AY, AZ, E, DT = 98.0, 2.0, 4.5, 48.6, 55.4
TOUCH = 0.12            # bundan derin olmayan girisim "temas" sayilir (ag ucgenleme payi + oturma yuzeyleri)
BODY = ["govde_on", "govde_arka", "taban", "sasi", "servo_tablasi", "REF_pan_govde", "REF_vida_govde", "REF_pan_durdurucu", "REF_kartlar"]
PAN = ["donen_tabla", "REF_pan_boynuz", "tilt_diregi", "REF_tilt_boynuz", "REF_vida_tabla", "REF_vida_pivot"]
HEAD = ["bas_on", "bas_arka", "tilt_braketi", "REF_tilt_govde", "oled_adaptor_sol", "oled_adaptor_sag", "REF_oled", "REF_vizor", "REF_vida_bas", "REF_bas_moduller"]
LOCAL = set(HEAD) | {"tilt_diregi", "REF_tilt_boynuz", "REF_vida_pivot", "bas_arka_izgarasiz"}       # bas yerel eksenli dosyalar
# Bilerek ic ice olan ciftler: servo mili boynuzun icinde; vizor yapisma payi
SKIP = {frozenset(p) for p in (("REF_pan_govde", "REF_pan_boynuz"), ("REF_tilt_govde", "REF_tilt_boynuz"))}
M = {}

def stl(path):
    r = vtk.vtkSTLReader(); r.SetFileName(str(path)); r.Update(); pd = r.GetOutput()
    return vtk_to_numpy(pd.GetPoints().GetData()).astype(float), vtk_to_numpy(pd.GetPolys().GetConnectivityArray()).reshape(-1, 3)

def load(folder):
    for name in {*BODY, *PAN, *HEAD, "bas_arka_izgarasiz"}:
        v, t = stl(folder / f"{name}.stl")
        if name in LOCAL: v = np.c_[v[:, 0], -v[:, 2], HEAD_Z + v[:, 1]]
        M[name] = (v, t)

def poly(name):
    v, t = M[name]; pd = vtk.vtkPolyData(); p = vtk.vtkPoints(); p.SetData(numpy_to_vtk(v, deep=1)); pd.SetPoints(p)
    c = vtk.vtkCellArray(); c.ImportLegacyFormat(numpy_to_vtkIdTypeArray(np.c_[np.full(len(t), 3), t].astype(np.int64).ravel(), deep=1)); pd.SetPolys(c)
    n = vtk.vtkPolyDataNormals(); n.SetInputData(pd); n.SplittingOff(); n.ConsistencyOff(); n.Update(); return n.GetOutput()

class Solid:
    """Bir parcanin isaretli uzaklik alani (eksi = icerde), 0.35 mm izgarada; aradegerlemeyle sorgulanir."""
    cache = {}
    def __init__(self, name, h):
        v, t = M[name]; self.lo, self.h = v.min(0) - 2 * h, h
        self.n = np.ceil((v.max(0) + 2 * h - self.lo) / h).astype(int) + 1
        im = vtk.vtkImageData(); im.SetDimensions(*map(int, self.n)); im.SetSpacing(h, h, h); im.SetOrigin(*self.lo)
        im.AllocateScalars(vtk.VTK_UNSIGNED_CHAR, 1); vtk_to_numpy(im.GetPointData().GetScalars())[:] = 1
        st = vtk.vtkPolyDataToImageStencil(); st.SetInputData(poly(name)); st.SetOutputOrigin(*self.lo); st.SetOutputSpacing(h, h, h); st.SetOutputWholeExtent(im.GetExtent()); st.SetTolerance(0)
        k = vtk.vtkImageStencil(); k.SetInputData(im); k.SetStencilConnection(st.GetOutputPort()); k.ReverseStencilOff(); k.SetBackgroundValue(0); k.Update()
        self.inside = vtk_to_numpy(k.GetOutput().GetPointData().GetScalars()).reshape(self.n[::-1]).astype(bool)
        self.loc = vtk.vtkStaticCellLocator(); self.pd = poly(name); self.loc.SetDataSet(self.pd); self.loc.BuildLocator()
    @classmethod
    def get(cls, name, h):
        if name not in cls.cache: cls.cache[name] = cls(name, h)
        return cls.cache[name]
    def deepest(self, p):
        """p noktalarindan bu katinin en derinine girenin derinligi (mm) ve yeri."""
        q = (p - self.lo) / self.h; i = np.rint(q).astype(int); ok = np.all((i >= 0) & (i < self.n), axis=1)
        p, i = p[ok], i[ok]
        if not len(p): return 0., None
        p = p[self.inside[i[:, 2], i[:, 1], i[:, 0]]]
        if not len(p): return 0., None
        # izgara yuvarlamasi yuzeye yakin noktalari yanlis siniflayabilir: kesin uzaklik + kesin ic testi
        best, where = 0., None; cp, cid, sid, d2 = [0.] * 3, vtk.reference(0), vtk.reference(0), vtk.reference(0.)
        dist = np.empty(len(p))
        for k, x in enumerate(p): self.loc.FindClosestPoint(x, cp, cid, sid, d2); dist[k] = math.sqrt(float(d2))
        for k in np.argsort(-dist)[:400]:
            if dist[k] <= best: break
            if self.is_inside(p[k]): best, where = float(dist[k]), p[k]; break
        return best, where
    def is_inside(self, x):
        votes = 0
        for d in ((.577, .211, .789), (-.31, .87, .383), (.12, -.55, .826)):
            pts = vtk.vtkPoints(); e = [x[k] + 400 * d[k] for k in range(3)]; self.loc.IntersectWithLine(list(map(float, x)), e, 1e-9, pts, None); votes += pts.GetNumberOfPoints() % 2
        return votes >= 2

_samples = {}
def samples(name, step):
    """Yuzey ustunde en cok 'step' aralikli noktalar (kose, kenar ve alan)."""
    if name in _samples: return _samples[name]
    v, t = M[name]; a, b, c = v[t[:, 0]], v[t[:, 1]], v[t[:, 2]]
    L = np.maximum(np.maximum(np.linalg.norm(b - a, axis=1), np.linalg.norm(c - a, axis=1)), np.linalg.norm(c - b, axis=1))
    n = np.maximum(1, np.ceil(L / step)).astype(int); out = [v]
    for k in np.unique(n):
        s = n == k; ij = np.array([(i, j) for i in range(k + 1) for j in range(k + 1 - i)], float) / k
        out.append((a[s][:, None] * (1 - ij.sum(1))[None, :, None] + b[s][:, None] * ij[:, 0][None, :, None] + c[s][:, None] * ij[:, 1][None, :, None]).reshape(-1, 3))
    p = np.concatenate(out); key = np.unique(np.rint(p / (step * .5)).astype(np.int64), axis=0, return_index=True)[1]
    _samples[name] = p[key]; return _samples[name]

def rotZ(a): a = math.radians(a); c, s = math.cos(a), math.sin(a); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.]])
def tilt(a):  # + = burun asagi (one egilme), eksen X
    a = math.radians(-a); c, s = math.cos(a), math.sin(a); return np.array([[1., 0, 0], [0, c, -s], [0, s, c]])
PIV = np.array([0, -AZ, HEAD_Z + AY])
def frame(name, pan, tl):
    """Parcanin dunya konumu: x -> R x + t"""
    if name in BODY: return np.eye(3), np.zeros(3)
    R = rotZ(pan)
    if name in PAN: return R, np.zeros(3)
    T = tilt(tl); return R @ T, R @ (PIV - T @ PIV)

def clash(a, b, pan=0., tl=0., shift=None, h=.35, step=.5):
    """a ve b'nin birbirine en derin girisimi (mm), dunya eksenlerinde yeri."""
    (Ra, ta), (Rb, tb) = frame(a, pan, tl), frame(b, pan, tl); worst, pos = 0., None
    if shift is not None: ta = ta + np.asarray(shift, float)
    for p, (Rp, tp), s, (Rs, ts) in ((a, (Ra, ta), b, (Rb, tb)), (b, (Rb, tb), a, (Ra, ta))):
        w = samples(p, step) @ Rp.T + tp; q = (w - ts) @ Rs
        d, x = Solid.get(s, h).deepest(q)
        if d > worst: worst, pos = d, Rs @ x + ts
    return worst, pos

def mesh_checks():
    for name, (v, t) in sorted(M.items()):
        u, inv = np.unique(np.rint(v * 1e4).astype(np.int64), axis=0, return_inverse=True); f = inv.reshape(-1)[t]
        e = np.concatenate([f[:, [0, 1]], f[:, [1, 2]], f[:, [2, 0]]]); e = e[e[:, 0] != e[:, 1]]
        d, n = np.unique(e, axis=0, return_counts=True); s = {tuple(x): int(c) for x, c in zip(d, n)}
        bad = sum(1 for (i, j), c in s.items() if s.get((j, i), 0) != c)
        a, b, c = v[t[:, 0]], v[t[:, 1]], v[t[:, 2]]; vol = float(np.einsum("ij,ij->i", a, np.cross(b, c)).sum() / 6)
        # bagli bilesen sayisi: kopuk parca kalmamali
        par = np.arange(len(u))
        def root(i):
            while par[i] != i: par[i] = par[par[i]]; i = par[i]
            return i
        for i, j in d: par[root(i)] = root(j)
        comp = len({root(i) for i in np.unique(f)})
        yield name, bad, vol, comp

def report(ok, text): print(("GECTI  " if ok else "KALDI  ") + text, flush=True); return ok

def main():
    ap = argparse.ArgumentParser(); ap.add_argument("ref", type=pathlib.Path); ap.add_argument("--adim", type=float, default=.35)
    ap.add_argument("--bolum", choices=["hepsi", "ag", "durus", "hareket", "takma"], default="hepsi"); a = ap.parse_args(); t0 = time.time(); load(a.ref); good = True
    want = lambda s: a.bolum in ("hepsi", s)
    if want("ag"):
        for p in (pathlib.Path(__file__).resolve().parents[1] / "mekanik/STL").glob("*.stl"): M[f"STL/{p.stem}"] = stl(p)   # basilacak dosyalarin hepsi
        for name, bad, vol, comp in mesh_checks():
            good &= report(bad == 0 and vol > 0 and (comp == 1 or name.startswith("REF")), f"ag {name}: acik kenar {bad}, hacim {vol / 1000:.1f} cm3, govde {comp}")
        for name in [n for n in M if n.startswith("STL/")]:                      # baski dosyasi ile denetlenen parca ayni mi
            k = name[4:]
            if k in M: va, vb = (float(np.einsum("ij,ij->i", v[t[:, 0]], np.cross(v[t[:, 1]], v[t[:, 2]])).sum() / 6) for v, t in (M[name], M[k])); good &= report(abs(va - vb) < 1 and len(M[name][1]) == len(M[k][1]), f"baski dosyasi {k} = denetlenen parca")
            del M[name]
    allp = BODY + PAN + HEAD
    pairs = [(x, y) for i, x in enumerate(allp) for y in allp[i + 1:] if frozenset((x, y)) not in SKIP]
    if want("durus"):
        n = 0
        for x, y in pairs:
            d, p = clash(x, y, h=a.adim)
            if d > TOUCH: n += 1; good = report(False, f"durus {x} / {y}: {d:.2f} mm  @ {np.round(p, 1)}")
        report(n == 0, f"durus: {len(pairs)} parca cifti, bas ortada, carpisan {n}")
    if want("hareket"):
        # Yalniz birbirine gore hareket eden ciftler. Tilt cifti pandan bagimsiz; govde-bas cifti iki aciya da bagli.
        def sweep(group, poses, label):
            nonlocal good; worst = {}
            for pan, tl in poses:
                for x, y in group:
                    if frozenset((x, y)) in SKIP: continue
                    d, p = clash(x, y, pan, tl, h=a.adim, step=.7)
                    if d > worst.get((x, y), (TOUCH,))[0]: worst[(x, y)] = (d, pan, tl, p)
            for (x, y), (d, pan, tl, p) in worst.items(): report(False, f"{label} {x} / {y}: {d:.2f} mm, pan {pan} tilt {tl} @ {np.round(p, 1)}")
            good &= report(not worst, f"{label}: {len(poses)} poz x {len(group)} cift")
        PL, TL = (-29, -15, 0, 15, 29), (-12, -6, 0, 6, 12)
        sweep([(x, y) for x in BODY for y in PAN], [(p, 0) for p in range(-29, 30, 4)] + [(29, 0)], "pan supurmesi")
        sweep([(x, y) for x in PAN for y in HEAD], [(0, t) for t in range(-12, 13, 3)], "tilt supurmesi")
        sweep([(x, y) for x in ("govde_on", "govde_arka") for y in ("bas_on", "bas_arka", "REF_vizor")], [(p, t) for p in PL for t in TL], "govde-bas (birlesik)")
        # Durdurucular: sinirin biraz otesinde parca gercekten dayanmali
        for s in (-1, 1):
            d = clash("donen_tabla", "REF_pan_durdurucu", s * 33, 0, h=a.adim)[0]; good &= report(d > TOUCH, f"pan durdurucu {s * 33:+d} derece: vida olugun ucuna dayaniyor ({d:.2f} mm)")
            d = max(clash("tilt_diregi", h_, 0, s * 14.5, h=a.adim)[0] for h_ in ("bas_on", "bas_arka")); good &= report(d > TOUCH, f"tilt durdurucu {s * 14.5:+.1f} derece: direk bas agzina dayaniyor ({d:.2f} mm)")
        # Bas yukari cekilince donen tabla govde agzinin altinda kalmali; dikey bosluk boynuzun yuvadan cikmasina yetmemeli
        lift = next((k / 10 for k in range(1, 40) if max(clash("donen_tabla", g, shift=(0, 0, k / 10), h=a.adim)[0] for g in ("govde_on", "govde_arka")) > TOUCH), 9.9)
        horn = samples("REF_pan_boynuz", .5) @ rotZ(20).T - [0, 0, lift + .3]; hold = Solid.get("donen_tabla", a.adim).deepest(horn)[0]
        good &= report(.3 <= lift <= 2.5 and hold > TOUCH, f"bas yukari cekilince {lift:.1f} mm sonra govde agzina dayaniyor; bu yukseklikte boynuz kolu hala yuvada ({hold:.1f} mm)")
        # Agirlik merkezi: basili parcalar 1,24 g/cm3 (dolu), vizor 1,19, SG90 9 g, OLED 9 g, mikrofon + dokunma + kablo 6 g
        tot, mom = 0., np.zeros(3)
        for name, rho, mass in (("bas_on", 1.24, 0), ("bas_arka", 1.24, 0), ("tilt_braketi", 1.24, 0), ("oled_adaptor_sol", 1.24, 0), ("oled_adaptor_sag", 1.24, 0), ("REF_vizor", 1.19, 0), ("REF_tilt_govde", 0, 9), ("REF_oled", 0, 9), ("REF_bas_moduller", 0, 6)):
            v, t = M[name]; A, B, C = v[t[:, 0]], v[t[:, 1]], v[t[:, 2]]; w = np.einsum("ij,ij->i", A, np.cross(B, C)) / 6; g = ((A + B + C) / 4 * w[:, None]).sum(0) / w.sum(); m = mass or w.sum() / 1000 * rho; tot += m; mom += m * g
        dy, dz = (mom / tot - PIV)[1:]; arm = max(abs(dy * math.cos(q) + dz * math.sin(q)) for q in (math.radians(z) for z in range(-13, 14))); tq = tot * arm / 10000
        good &= report(tq < .3, f"bas yaklasik {tot:.0f} g, agirlik merkezi eksenin {abs(dy):.1f} mm {'onunde' if dy > 0 else 'arkasinda'}, {abs(dz):.1f} mm {'ustunde' if dz > 0 else 'altinda'}; en buyuk moment {tq:.2f} kg.cm (SG90 anma 1,2-1,8)")
    if want("takma"):
        def path(movers, fixed, shifts, label):
            nonlocal good; bad = None
            for sh in shifts:
                for m in movers:
                    for f in fixed:
                        d, p = clash(m, f, shift=sh, h=a.adim, step=.7)
                        if d > TOUCH and (bad is None or d > bad[0]): bad = (d, m, f, sh, p)
            good &= report(bad is None, f"takma {label}" + ("" if bad is None else f": {bad[1]} / {bad[2]} {bad[0]:.2f} mm, kayma {bad[3]} @ {np.round(bad[4], 1)}"))
        asm = ["tilt_braketi", "REF_tilt_govde", "REF_tilt_boynuz", "tilt_diregi", "REF_vida_pivot"]
        path(["REF_pan_govde"], ["servo_tablasi"], [(0, 0, -k) for k in range(1, 26, 3)], "pan servosu tablaya alttan")
        path(["REF_tilt_govde", "REF_tilt_boynuz"], ["tilt_braketi", "tilt_diregi"], [(-k, 0, 0) for k in range(1, 28, 3)], "tilt servosu + boynuz brakete soldan")
        path(asm, ["bas_on", "oled_adaptor_sol", "oled_adaptor_sag", "REF_oled", "REF_bas_moduller"], [(0, -k, 0) for k in range(1, 26, 3)], "boyun grubu on kabuga arkadan")
        path(["donen_tabla"], ["bas_on"], [(0, -k, 0) for k in range(1, 30, 4)], "donen tabla direge bagliyken on kabuk")
        path(["bas_arka"], ["bas_on", *asm], [(0, -k, 0) for k in range(1, 26, 3)], "bas arka kapagi arkadan")
        path(["REF_oled", "oled_adaptor_sol", "oled_adaptor_sag"], ["bas_on"], [(0, -k, 0) for k in range(1, 20, 3)], "OLED + adaptorler on kabuga arkadan")
        path(["servo_tablasi", "REF_pan_govde"], ["sasi", "REF_kartlar"], [(0, 0, k) for k in range(1, 26, 3)], "servo tablasi sasiye ustten")
        path(["donen_tabla", "REF_vida_tabla"], ["servo_tablasi", "REF_pan_govde", "REF_pan_boynuz", "REF_pan_durdurucu"], [(0, 0, k) for k in range(1, 12, 2)], "donen tabla boynuza ustten")
        inner = ["sasi", "servo_tablasi", "REF_pan_govde", "donen_tabla", "REF_kartlar", "REF_pan_durdurucu"]
        path(["govde_on"], inner, [(0, k, 0) for k in range(1, 40, 4)], "on govde onden")
        path(["govde_arka"], [*inner, "govde_on"], [(0, -k, 0) for k in range(1, 40, 4)], "arka govde arkadan")
        path(["taban"], ["govde_on", "govde_arka", "sasi"], [(0, 0, -k) for k in range(1, 10, 2)], "taban alttan")
        # Tornavida: Ø5 mm silindir vida ekseni boyunca, o adimda takili olan parcalardan gecmemeli
        def driver(label, start, axis, length, fixed, r=2.2):
            nonlocal good; ax = np.array(axis, float); u = np.cross(ax, [0.3, .5, .8]); u /= np.linalg.norm(u); w = np.cross(ax, u)
            pts = np.array([np.array(start) + ax * s + q * (u * math.cos(f) + w * math.sin(f)) for s in np.arange(0, length, .7) for q in (r, r / 2, 0) for f in np.linspace(0, 2 * math.pi, 20)[:-1]])
            hit = [(round(d, 2), f) for f in fixed if (d := Solid.get(f, a.adim).deepest(pts)[0]) > TOUCH]; good &= report(not hit, f"tornavida {label}" + (f": {hit}" if hit else ""))
        for sx in (-1, 1):
            for sy in (-1, 1):
                driver(f"taban vidasi {sx:+d}{sy:+d}", (sx * 24, sy * 14.5, -.3), (0, 0, -1), 60, ["taban", "govde_on", "govde_arka"])
                driver(f"servo tablasi vidasi {sx:+d}{sy:+d}", (sx * 24, sy * 14.5, DT - 2.1), (0, 0, 1), 60, ["servo_tablasi", "sasi", "donen_tabla", "tilt_diregi"])
        for x, y in ((-12, 21.8), (12, 21.8), (.4, -21.3), (19, -21)): driver(f"braket vidasi ({x},{y})", (x, -4.9, HEAD_Z + y), (0, -1, 0), 60, ["bas_on", *asm])
        for x in (-26.7, 26.7):
            for y in (-12.5, 12.5): driver(f"bas arka vidasi ({x},{y})", (x, -8.6, HEAD_Z + y), (0, -1, 0), 60, ["bas_on", "bas_arka", *asm])
        # Servo govdesine yalniz ilk 9 mm'de bakilir: daha asagidaki kablo cikisi esnektir, kenara bukulur.
        for y in (-8.5, 19.3):
            driver(f"pan kulak vidasi y={y}", (0, y, E - 4.5), (0, 0, -1), 40, ["servo_tablasi"], 1.9); driver(f"pan kulak vidasi y={y}, servo yani", (0, y, E - 4.5), (0, 0, -1), 9, ["REF_pan_govde"], 1.9)
        for y in (2 + 8.5, 2 - 19.3):
            driver(f"tilt kulak vidasi y={y}", (-5.3 - 4.5, -AZ, HEAD_Z + y), (-1, 0, 0), 40, ["tilt_braketi", "tilt_diregi"], 1.9); driver(f"tilt kulak vidasi y={y}, servo yani", (-5.3 - 4.5, -AZ, HEAD_Z + y), (-1, 0, 0), 9, ["REF_tilt_govde"], 1.9)
        driver("karsi yatak vidasi", (17.2, -AZ, HEAD_Z + AY), (1, 0, 0), 40, ["tilt_braketi", "tilt_diregi"])
        for y in (-6.4, 3.4): driver(f"direk vidasi y={y}", (8.8, y, 59.8), (0, 0, -1), 40, ["donen_tabla"])
    print(f"\n{'MEKANIK DENETIM GECTI' if good else 'MEKANIK DENETIM KALDI'} ({a.bolum}), {time.time() - t0:.0f} sn"); raise SystemExit(0 if good else 1)

if __name__ == "__main__":
    main()

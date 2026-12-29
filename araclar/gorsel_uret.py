#!/usr/bin/env python3
"""Belgelerdeki 3B goruntuleri referans STL'lerden uretir. Ekran karti gerekmez; numpy ve pillow yeterli.

Kullanim:  python araclar/gorsel_uret.py REFERANS_KLASORU [CIKTI_KLASORU] [goruntu ...]
Kesitlerde malzemenin ici duz renkle boyanir.
"""
import math, pathlib, re, sys, time
import numpy as np
from PIL import Image, ImageDraw, ImageFont
ROOT = pathlib.Path(__file__).resolve().parents[1]
REF = pathlib.Path(sys.argv[1]); OUT = pathlib.Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "belgeler/resimler"
HEAD_Z, AY, AZ = 100, 2, 4.5
LOCAL = {"bas_on", "bas_arka", "tilt_braketi", "REF_tilt_govde", "oled_adaptor_sol", "oled_adaptor_sag", "REF_oled", "REF_vizor", "tilt_diregi", "REF_tilt_boynuz", "GOZLER", "REF_miknatis_bas", "arkalik_sivri", "kulak_sag", "kulak_sol", "kulak_ic_sag", "kulak_ic_sol", "kurdele", "anten_sap_sag", "anten_sap_sol", "ANTEN_TOP_SAG", "ANTEN_TOP_SOL", "dino_sirti"}
TILTS = LOCAL - {"tilt_diregi", "REF_tilt_boynuz"}
COLOR = {"govde_on": "#eceae2", "govde_arka": "#dcd8cc", "bas_on": "#eceae2", "bas_arka": "#dcd8cc", "taban": "#5aa9a1", "donen_tabla": "#3a3f45", "boyun_flex": "#30343a", "GOZLER": "#7be6d5", "sasi": "#c3cad0",
         "servo_tablasi": "#93a7b6", "tilt_diregi": "#3a3f45", "tilt_braketi": "#d98c5f", "REF_vizor": "#22323d", "REF_oled": "#1d7a6c", "oled_adaptor_sol": "#8d9aa3", "oled_adaptor_sag": "#8d9aa3",
         "REF_pan_govde": "#2f6fd0", "REF_tilt_govde": "#2f6fd0", "REF_pan_boynuz": "#f3c74f", "REF_tilt_boynuz": "#f3c74f"}
ALL = list(COLOR)
COLOR |= {"REF_miknatis_bas": "#c2410c", "REF_miknatis_govde": "#c2410c", "arkalik_sivri": "#e8785e", "kulak_sag": "#eceae2", "kulak_sol": "#eceae2", "kulak_ic_sag": "#f2a0a6", "kulak_ic_sol": "#f2a0a6", "kurdele": "#e2566b", "dino_sirti": "#4fae8b",
          "anten_sap_sag": "#34383d", "anten_sap_sol": "#34383d", "ANTEN_TOP_SAG": "#f3c74f", "ANTEN_TOP_SOL": "#f3c74f", "rozet": "#34383d", "rozet_isaret": "#7be6d5", "penguen_kanadi_sag": "#2f3a4a", "penguen_kanadi_sol": "#2f3a4a", "robot_kolu_sag": "#9fb0bd", "robot_kolu_sol": "#9fb0bd"}
rgb = lambda h: np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)], float) / 255
_mesh = {}

def vec(name): return np.array([float(x) for x in re.search(rf"{name}=\[([^\]]+)\]", (ROOT / "mekanik/kaynak/olculer.scad").read_text(encoding="utf-8"))[1].split(",")])
def eyes():
    """Yalniz gorsel: vizorun onunde iki yuvarlak goz."""
    out = []
    for s in (-1, 1):
        t = np.linspace(0, 2 * math.pi, 49); sg = lambda x: np.sign(x) * abs(x) ** .55; x, y = s * 7.6 + 4.6 * sg(np.cos(t)), 1 + 5.9 * sg(np.sin(t)); z = -25.2 + .149 * abs(x)      # duz levha: golge kirilmasin
        for i in range(48): out.append([(s * 7.6, 1, -25.2 + .149 * 7.6), (x[i + 1], y[i + 1], z[i + 1]), (x[i], y[i], z[i])])
    return np.array(out, float)
def mesh(name):
    if name == "GOZLER": return eyes()
    if name.startswith("ANTEN_TOP"):
        v = mesh("anten_top_x2")[..., [0, 2, 1]] * [1, 1, -1]; p, n = vec("YUVA_KULAK_P"), vec("YUVA_KULAK_N"); v = v + p + 2 * n + [6.2, 22, 0]
        return v if name.endswith("SAG") else (v * [-1, 1, 1])[:, [0, 2, 1]]
    if name not in _mesh:
        b = (REF / f"{name}.stl").read_bytes(); n = int.from_bytes(b[80:84], "little")
        _mesh[name] = np.frombuffer(b, np.dtype([("n", "<3f4"), ("v", "<9f4"), ("a", "<u2")]), n, 84)["v"].reshape(-1, 3, 3).astype(float)
    return _mesh[name]

def rx(a): c, s = math.cos(math.radians(a)), math.sin(math.radians(a)); return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])
def rz(a): c, s = math.cos(math.radians(a)), math.sin(math.radians(a)); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.]])

def part(name, pan=0, tilt=0, shift=(0, 0, 0), cut=None):
    """cut: (nokta, yon); 'yon' tarafinda kalan kisim atilir."""
    v = mesh(name)
    if name in LOCAL: v = np.stack([v[..., 0], -v[..., 2], HEAD_Z + v[..., 1]], -1)
    if name in TILTS: p = np.array([0, -AZ, HEAD_Z + AY]); v = (v - p) @ rx(-tilt).T + p
    if name in LOCAL or name in ("donen_tabla", "boyun_flex", "REF_pan_boynuz"): v = v @ rz(pan).T
    return name, v + np.array(shift, float), cut

def shoot(fn, parts, az, el, size=(1100, 1100), zoom=1., focus=None, labels=(), title=None):
    t0 = time.time(); SS = 2; W, H = size[0] * SS, size[1] * SS; A, L = math.radians(az), math.radians(el)
    f = np.array([math.cos(L) * math.sin(A), math.cos(L) * math.cos(A), math.sin(L)]); r = np.array([-math.cos(A), math.sin(A), 0.]); u = np.cross(f, r); u = u if u[2] > 0 else -u
    B = np.stack([r, u, f]); pts = np.concatenate([v.reshape(-1, 3) for _, v, _ in parts]) @ B.T
    lo, hi = pts.min(0), pts.max(0); c = (np.array(focus) @ B.T) if focus is not None else (lo + hi) / 2; k = min(W / (hi[0] - lo[0]), H / (hi[1] - lo[1])) * .9 * zoom
    depth = np.full(W * H, -1e9); idn = np.zeros(W * H, np.int32); nrm = np.zeros((W * H, 3), np.float32)
    for i, (name, v, cut) in enumerate(parts):
        q = v @ B.T; n = np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0]); ln = np.linalg.norm(n, axis=1); ok = ln > 1e-9; q, n, vv = q[ok], n[ok] / ln[ok, None], v[ok]
        px = q.copy(); px[..., 0] = (q[..., 0] - c[0]) * k + W / 2; px[..., 1] = H / 2 - (q[..., 1] - c[1]) * k
        # En uzun kenar taban olacak bicimde kose sirasini cevir; noktalar taban boyunca ve tepeye dogru ayri siklikta
        # alinir. Boylece uzun, ince ucgenler alanlariyla orantili nokta uretir.
        E = np.stack([np.linalg.norm(px[:, (a + 1) % 3, :2] - px[:, a, :2], axis=1) for a in range(3)], 1); st = E.argmax(1); od = (st[:, None] + np.arange(3)) % 3; row = np.arange(len(px))[:, None]
        px, vv = px[row, od], vv[row, od]; base = E.max(1); area = np.abs((px[:, 1, 0] - px[:, 0, 0]) * (px[:, 2, 1] - px[:, 0, 1]) - (px[:, 1, 1] - px[:, 0, 1]) * (px[:, 2, 0] - px[:, 0, 0]))
        lev = lambda x: np.ceil(np.log(np.maximum(x * 1.2, 1)) / math.log(1.3)).astype(int); key = lev(base) * 100 + lev(area / np.maximum(base, 1e-9))
        for g_key in np.unique(key):
            g = np.nonzero(key == g_key)[0]; na, nb = math.ceil(1.3 ** (g_key // 100)), math.ceil(1.3 ** (g_key % 100)); a, b = np.meshgrid(np.arange(na + 1) / na, np.arange(nb + 1) / nb, indexing="ij"); a, b = a.ravel(), b.ravel(); b2 = b; b0, b1 = (1 - a) * (1 - b), a * (1 - b)
            for part_g in np.array_split(g, max(1, len(g) * len(b0) // 2_000_000)):
                T = px[part_g]; P = b0[None, :, None] * T[:, None, 0] + b1[None, :, None] * T[:, None, 1] + b2[None, :, None] * T[:, None, 2]; tri = np.repeat(part_g, len(b0)); P = P.reshape(-1, 3)
                x, y = np.rint(P[:, 0]).astype(int), np.rint(P[:, 1]).astype(int); keep = (x >= 0) & (x < W) & (y >= 0) & (y < H)
                if cut is not None:
                    Z = vv[part_g]; w3 = (b0[None, :, None] * Z[:, None, 0] + b1[None, :, None] * Z[:, None, 1] + b2[None, :, None] * Z[:, None, 2]).reshape(-1, 3); keep &= (w3 - np.array(cut[0], float)) @ np.array(cut[1], float) <= 0
                x, y, z, tri = x[keep], y[keep], P[keep, 2], tri[keep]
                if not len(x): continue
                idx = y * W + x; o = np.lexsort((z, idx)); idx, z, tri = idx[o], z[o], tri[o]; last = np.r_[idx[1:] != idx[:-1], True]; idx, z, tri = idx[last], z[last], tri[last]
                better = z > depth[idx]; idx, z, tri = idx[better], z[better], tri[better]; depth[idx], idn[idx], nrm[idx] = z, i + 1, n[tri]
    img = np.ones((W * H, 3)); hit = idn > 0; cols = np.array([[1, 1, 1]] + [rgb(COLOR[p[0]]) for p in parts]); base = cols[idn[hit]]; N = nrm[hit]; back = N[:, 2] < -.02
    key = np.array([-.45, .6, .66]); shade = .52 + .40 * np.clip(N @ key, 0, 1) + .12 * np.clip(N[:, 2], 0, 1); col = np.clip(base * shade[:, None], 0, 1)
    hatch = ((np.nonzero(hit)[0] % W + np.nonzero(hit)[0] // W) // (5 * SS)) % 2; col[back] = (base * .62)[back] * (1 - .16 * hatch[back][:, None]); img[hit] = col
    img, D, I2 = img.reshape(H, W, 3), depth.reshape(H, W), idn.reshape(H, W); NN = nrm.reshape(H, W, 3); edge = np.zeros((H, W), bool); mm = 1.2
    for ax in (0, 1):
        d = np.abs(np.diff(D, axis=ax)) > mm; j = np.diff(I2, axis=ax) != 0; cr = (np.take(NN, range(1, NN.shape[ax]), ax) * np.take(NN, range(0, NN.shape[ax] - 1), ax)).sum(-1) < .55; both = (np.take(I2, range(1, I2.shape[ax]), ax) > 0) | (np.take(I2, range(0, I2.shape[ax] - 1), ax) > 0)
        sl = (slice(None, -1), slice(None)) if ax == 0 else (slice(None), slice(None, -1)); edge[sl] |= (d | j | cr) & both
    img[edge] = img[edge] * .25 + .05; im = Image.fromarray((img * 255).astype(np.uint8)).resize(size, Image.LANCZOS); dr = ImageDraw.Draw(im)
    font = next((ImageFont.truetype(p, 24) for p in ("C:/Windows/Fonts/segoeui.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf") if pathlib.Path(p).exists()), None) or ImageFont.load_default()
    for p, txt, (dx, dy) in labels:
        g = np.array(p, float) @ B.T; x, y = ((g[0] - c[0]) * k + W / 2) / SS, (H / 2 - (g[1] - c[1]) * k) / SS; bx = dr.textbbox((x + dx, y + dy), txt, font=font, anchor="mm"); dr.line([(x, y), (x + dx, y + dy)], fill="#30363c", width=2); dr.ellipse([x - 4, y - 4, x + 4, y + 4], fill="#c2410c")
        dr.rounded_rectangle([bx[0] - 8, bx[1] - 6, bx[2] + 8, bx[3] + 6], 7, fill="white", outline="#30363c", width=2); dr.text((x + dx, y + dy), txt, fill="#111", font=font, anchor="mm")
    if title: dr.text((size[0] / 2, 26), title, fill="#111", font=font, anchor="mm")
    OUT.mkdir(parents=True, exist_ok=True); im.convert("RGB").save(OUT / fn, optimize=True); print(f"{fn} {time.time() - t0:.0f} sn", flush=True)

SHELL = ["govde_on", "govde_arka", "bas_on", "bas_arka", "REF_vizor", "GOZLER", "taban"]
BOYUN = ["donen_tabla", "tilt_diregi", "boyun_flex"]
INNER = [n for n in ALL if n not in SHELL]
AKS = {"arkalik": ["arkalik_sivri"], "kulak": ["kulak_sag", "kulak_sol", "kulak_ic_sag", "kulak_ic_sol"], "kurdele": ["kurdele"], "anten": ["anten_sap_sag", "anten_sap_sol", "ANTEN_TOP_SAG", "ANTEN_TOP_SOL"],
       "dino": ["dino_sirti"], "rozet": ["rozet", "rozet_isaret"], "kanat": ["penguen_kanadi_sag", "penguen_kanadi_sol"], "robot": ["robot_kolu_sag", "robot_kolu_sol"]}
def robot(ek=(), pan=0, tilt=0, shift=(0, 0, 0), kay={}, cut=None):
    return [part(n, pan, tilt, np.add(shift, kay.get(n, (0, 0, 0))), cut) for n in SHELL + BOYUN + [p for k in ek for p in AKS[k]]]
def fit(fn, parts, az, el, size, mm, focus, **k):
    """mm: ekranda 1 mm'nin nokta sayisi. Yan yana konacak karelerde olcek ayni kalir."""
    A, L = math.radians(az), math.radians(el); f = np.array([math.cos(L) * math.sin(A), math.cos(L) * math.cos(A), math.sin(L)]); r = np.array([-math.cos(A), math.sin(A), 0.]); u = np.cross(f, r); u = u if u[2] > 0 else -u
    p = np.concatenate([v.reshape(-1, 3) for _, v, _ in parts]); shoot(fn, parts, az, el, size, zoom=mm / (min(size[0] / np.ptp(p @ r), size[1] / np.ptp(p @ u)) * .9), focus=focus, **k)
def clean(im):
    """Cizgi olmayan tek tuk koyu noktalari siler."""
    a = np.asarray(im.convert("RGB")).astype(float); g = a.mean(2); H, W = g.shape; q = np.pad(g, 3, mode="edge"); m = np.median(np.lib.stride_tricks.sliding_window_view(q, (7, 7)).reshape(H, W, 49), axis=2); d = ((m - g) > 28) & (m < 238)
    c = np.cumsum(np.cumsum(np.pad(d, ((6, 5), (6, 5))).astype(int), 0), 1); n = c[11:, 11:] - c[:-11, 11:] - c[11:, :-11] + c[:-11, :-11]; bad = d & (n[:H, :W] <= 7)
    if bad.any():
        for k in range(3): w = np.pad(a[..., k], 3, mode="edge"); v = np.lib.stride_tricks.sliding_window_view(w, (7, 7))[bad]; a[..., k][bad] = np.median(v.reshape(len(v), 49), axis=1)
    return Image.fromarray(a.astype(np.uint8))
def font(s, bold=False):
    return next((ImageFont.truetype(p, s) for p in (("C:/Windows/Fonts/segoeuib.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf") if bold else ("C:/Windows/Fonts/segoeui.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) if pathlib.Path(p).exists()), None) or ImageFont.load_default()
def sheet(fn, rows, top, sub):
    """rows: kare dosya adlari. Kareler birlestirilince silinir."""
    im = [[clean(Image.open(OUT / x)) for x in r] for r in rows]; w, h = im[0][0].size; o = Image.new("RGB", (w * len(im[0]), 96 + h * len(im)), "white"); d = ImageDraw.Draw(o)
    for i, (t, s) in enumerate(zip(top, sub)): d.text((w * (i + .5), 38), t, fill="#111", font=font(26, True), anchor="mm"); d.text((w * (i + .5), 74), s, fill="#4b5563", font=font(20), anchor="mm")
    for j, r in enumerate(im):
        for i, x in enumerate(r): o.paste(x, (w * i, 96 + h * j))
    o.save(OUT / fn, optimize=True); [(OUT / x).unlink() for r in rows for x in r]; print(fn, o.size, flush=True)
def gif(fn, frames, ms):
    """frames: her karede yan yana konacak dosyalar."""
    fr = []
    for f in frames:
        im = [clean(Image.open(OUT / x)) for x in f]; o = Image.new("RGB", (sum(x.width for x in im), im[0].height), "white"); x0 = 0
        for x in im: o.paste(x, (x0, 0)); x0 += x.width
        fr.append(o)
    px = np.concatenate([np.asarray(fr[k * len(fr) // 3]).reshape(-1, 3) for k in range(3)]); px = px[px.min(1) < 250]; c = np.ptp(px.astype(int), axis=1) > 40      # renkli kucuk parcalar palette yer bulsun
    q = np.concatenate([px[~c][np.linspace(0, (~c).sum() - 1, 60000).astype(int)], px[c][np.linspace(0, c.sum() - 1, 40000).astype(int)], np.full((20000, 3), 255)]); pal = Image.fromarray(q.astype(np.uint8).reshape(400, 300, 3)).quantize(240, dither=0); fr = [f.quantize(palette=pal, dither=0) for f in fr]; fr[0].save(OUT / fn, save_all=True, append_images=fr[1:], duration=ms, loop=0, optimize=False)
    [(OUT / x).unlink(missing_ok=True) for x in {x for f in frames for x in f}]; print(fn, len(fr), "kare", (OUT / fn).stat().st_size // 1024, "KB", flush=True)

def views():
    c = ((8.8, 0, 0), (1, 0, 0))
    yield "kesit", lambda: shoot("mino_kesit.png", [part(n, cut=c) for n in ALL if n != "GOZLER"], 90, 0, (1100, 1250), labels=[
        ((8.8, 0, 52), "servo tablası", (-400, 10)), ((8.8, 14, 57.5), "döner tabla", (-330, -10)), ((8.8, -4.5, 88), "tilt direği", (330, 60)), ((8.8, -4.5, 102), "tilt ekseni", (330, -20)), ((8.8, 20, 12.4), "şasi rafı", (-330, -40)), ((8.8, 0, 0), "taban (hoparlör ızgarası)", (0, 45)), ((8.8, 24, 100), "vizör", (130, 70)), ((8.8, 13, 69), "flex boyun", (300, 40))])
    yield "boyun", lambda: shoot("mino_boyun_on.png", [part(n) for n in INNER if "oled" not in n], 32, 14, (900, 1100))
    def patlak():
        s = {"taban": (0, 0, -30), "sasi": (0, 0, 0), "REF_pan_govde": (0, 0, 14), "servo_tablasi": (0, 0, 36), "REF_pan_boynuz": (0, 0, 44), "donen_tabla": (0, 0, 60), "boyun_flex": (0, 34, 74), "tilt_diregi": (0, 0, 80), "REF_tilt_boynuz": (-30, 0, 98), "REF_tilt_govde": (-42, 0, 98),
             "tilt_braketi": (0, 0, 126), "oled_adaptor_sol": (0, 46, 98), "oled_adaptor_sag": (0, 46, 98), "REF_oled": (0, 60, 98), "bas_on": (0, 105, 98), "REF_vizor": (0, 125, 98), "GOZLER": (0, 125, 98), "bas_arka": (0, -62, 98), "govde_on": (0, 88, 0), "govde_arka": (0, -88, 0)}
        L = [((0, 0, -31), "taban", (0, 60)), ((0, 121, 30), "gövde ön", (-150, 60)), ((0, -121, 30), "gövde arka", (150, 60)), ((25, 0, 30), "şasi", (-150, 90)), ((25, 0, 88), "servo tablası", (-190, 40)), ((15, 0, 120), "döner tabla", (-190, 0)), ((10, 50, 143), "flex boyun", (-190, 30)), ((13, 0, 170), "tilt direği", (190, 20)), ((13, 0, 225), "tilt braketi", (0, -90)), ((20, 125, 198), "baş ön + vizör", (-60, -160)), ((20, -70, 198), "baş arka", (90, -170))]
        shoot("mino_patlak.png", [part(n, shift=s[n]) for n in ALL if n in s], 68, 14, (1500, 1250), labels=L)
    yield "patlak", patlak
    def kapak(): shoot("mino_kapak.png", [q for ek, p, t, dx in ((["arkalik", "rozet"], 28, 4, 176), (["kulak", "kanat"], 18, 6, 88), ([], 0, 0, 0), (["anten", "robot", "rozet"], -14, -6, -88), (["kurdele", "kanat"], -22, 5, -176)) for q in robot(ek, p, t, (dx, 0, 0))], 0, 7, (2000, 760), zoom=1.06)
    yield "kapak", kapak
    SET = {"sade": ([], "Sade", "yuvalar görünmez"), "arkalik": (["arkalik"], "Sivri arkalık", "arka yuva"), "kulak": (["kulak"], "Kedi kulakları", "iki üst yan yuva"), "kurdele": (["kurdele", "rozet"], "Kurdele + rozet", "üst yan ve göğüs"),
           "anten": (["anten", "robot"], "Anten + robot kolu", "üst yan ve kol"), "dino": (["dino", "kanat"], "Dino sırtı + kanat", "arka ve kol")}
    def aks(keys, az, el, y, tag):
        for k in keys: fit(f"_{tag}_{k}.png", robot(SET[k][0]), az, el, (340, 540), 3.25, (0, y, 74))
    for tag, az, el, y in (("on", 32, 6, 0), ("arka", 128, 10, -8)): yield f"aks_{tag}", lambda az=az, el=el, y=y, tag=tag: aks(SET, az, el, y, tag)
    yield "aks_birlestir", lambda: sheet("aksesuarlar.png", [[f"_{t}_{k}.png" for k in SET] for t in ("on", "arka")], [v[1] for v in SET.values()], [v[2] for v in SET.values()])
    def gizli():
        k = {"arkalik_sivri": (0, -40, 0), "kulak_sag": (10, 0, 24), "kulak_ic_sag": (10, 0, 24), "kulak_sol": (-10, 0, 24), "kulak_ic_sol": (-10, 0, 24), "robot_kolu_sag": (30, 0, 0), "robot_kolu_sol": (-30, 0, 0)}
        fit("_g1.png", robot(["arkalik", "kulak", "robot"], kay=k), 140, 18, (680, 800), 3.7, (0, -8, 78))
        fit("_g2.png", [part("bas_arka"), part("REF_miknatis_bas")], -24, 12, (680, 800), 7.6, (0, -14, 101)); fit("_g3.png", [part("govde_on"), part("REF_miknatis_govde")], 205, 20, (680, 800), 7, (0, 14, 36))
        sheet("miknatis_yuvalari.png", [["_g1.png", "_g2.png", "_g3.png"]], ["Dışarıdan", "Başın içi: 4 mıknatıs", "Gövdenin içi: 3 mıknatıs"], ["aksesuar çıkınca yüzey pürüzsüz", "iki üst yan, arkada üst ve alt", "göğüs ve iki kol"])
    yield "gizli", gizli
    N = 13; ang = lambda i: -math.cos(math.pi * i / (N - 1)); pp = list(range(N)) + list(range(N - 2, 0, -1))
    def kare(lo, hi):
        for i in range(lo, hi): fit(f"_ga{i:02d}.png", robot(tilt=10 * ang(i)), 90, 0, (500, 460), 7, (0, -2, 80)); fit(f"_gb{i:02d}.png", robot(["kulak", "kanat", "rozet"], tilt=10 * ang(i)), 40, 5, (400, 460), 2.85, (0, 0, 74))
    for a, b in ((0, 5), (5, 9), (9, 13)): yield f"egilme{a}", lambda a=a, b=b: kare(a, b)
    yield "egilme_gif", lambda: gif("hareket_egilme.gif", [[f"_ga{i:02d}.png", f"_gb{i:02d}.png"] for i in pp], 90)
    M = 24                                                                  # dans: donme + egilme birlikte
    def dans(lo, hi):
        for i in range(lo, hi): w = 2 * math.pi * i / M; fit(f"_d{i:02d}.png", [q for ek, dx, f in ((["anten", "robot", "rozet"], 48, 0), (["kulak", "kanat"], -48, math.pi)) for q in robot(ek, 25 * math.sin(w + f), 10 * math.sin(2 * w + f), (dx, 0, 0))], 8, 6, (700, 520), 3.1, (0, 0, 76))
    for a in range(0, M, 6): yield f"dans{a}", lambda a=a: dans(a, a + 6)
    yield "dans_gif", lambda: gif("hareket_dans.gif", [[f"_d{i:02d}.png"] for i in range(M)], 80)
if __name__ == "__main__":
    want = set(sys.argv[3:]); [fn() for name, fn in views() if not want or name in want]

#!/usr/bin/env python3
"""Belgelerdeki 3B goruntuleri referans STL'lerden uretir. Ekran karti gerekmez; numpy ve pillow yeterli.

Kullanim:  python araclar/gorsel_uret.py REFERANS_KLASORU [CIKTI_KLASORU] [goruntu ...]
Kesitlerde malzemenin ici duz renkle boyanir.
"""
import math, pathlib, sys, time
import numpy as np
from PIL import Image, ImageDraw, ImageFont
ROOT = pathlib.Path(__file__).resolve().parents[1]
REF = pathlib.Path(sys.argv[1]); OUT = pathlib.Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "belgeler/resimler"
HEAD_Z, AY, AZ = 98, 2, 4.5
LOCAL = {"bas_on", "bas_arka", "tilt_braketi", "REF_tilt_govde", "oled_adaptor_sol", "oled_adaptor_sag", "REF_oled", "REF_vizor", "tilt_diregi", "REF_tilt_boynuz"}
TILTS = LOCAL - {"tilt_diregi", "REF_tilt_boynuz"}
COLOR = {"govde_on": "#eceae2", "govde_arka": "#dcd8cc", "bas_on": "#eceae2", "bas_arka": "#dcd8cc", "taban": "#5aa9a1", "donen_tabla": "#5aa9a1", "sasi": "#c3cad0",
         "servo_tablasi": "#93a7b6", "tilt_diregi": "#3f7396", "tilt_braketi": "#d98c5f", "REF_vizor": "#22323d", "REF_oled": "#1d7a6c", "oled_adaptor_sol": "#8d9aa3", "oled_adaptor_sag": "#8d9aa3",
         "REF_pan_govde": "#2f6fd0", "REF_tilt_govde": "#2f6fd0", "REF_pan_boynuz": "#f3c74f", "REF_tilt_boynuz": "#f3c74f"}
ALL = list(COLOR)
rgb = lambda h: np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)], float) / 255
_mesh = {}

def mesh(name):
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
    if name in LOCAL or name in ("donen_tabla", "REF_pan_boynuz"): v = v @ rz(pan).T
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
    OUT.mkdir(parents=True, exist_ok=True); im.quantize(200, dither=0).save(OUT / fn, optimize=True); print(f"{fn} {time.time() - t0:.0f} sn", flush=True)

SHELL = ["govde_on", "govde_arka", "bas_on", "bas_arka", "REF_vizor", "taban"]
INNER = [n for n in ALL if n not in SHELL]
def views():
    yield "dis", lambda: shoot("mino_dis.png", [part(n) for n in SHELL + ["donen_tabla", "tilt_diregi"]], 28, 10, (900, 1100))
    def kesit():
        c = ((8.8, 0, 0), (1, 0, 0)); shoot("mino_kesit.png", [part(n, cut=c) for n in ALL], 90, 0, (1100, 1250), labels=[
            ((8.8, 0, 52), "servo tablası", (-400, 10)), ((8.8, 14, 57.5), "döner tabla", (-330, -10)), ((8.8, -4.5, 92), "tilt direği", (330, 60)), ((8.8, -4.5, 100), "tilt ekseni", (330, -20)), ((8.8, 20, 12.4), "şasi rafı", (-330, -40)), ((8.8, 0, 0), "taban (hoparlör ızgarası)", (0, 45)), ((8.8, 24, 98), "vizör", (-230, -120))])
    yield "kesit", kesit
    yield "kesit2", lambda: shoot("mino_kesit_on.png", [part(n, cut=((0, -4.5, 0), (0, 1, 0))) for n in ALL], 0, 0, (1000, 1250), labels=[((-15, -4.5, 100), "tilt servosu", (330, -200)), ((15.5, -4.5, 100), "karşı yatak", (-300, -170)), ((8.8, -4.5, 80), "tilt direği", (-330, 20)), ((0, -4.5, 40), "pan servosu", (300, 30)), ((24, -4.5, 30), "güç kartı yuvası", (-60, -140))])
    yield "boyun", lambda: shoot("mino_boyun_on.png", [part(n) for n in INNER if "oled" not in n], 32, 14, (900, 1100))
    yield "boyun2", lambda: shoot("mino_boyun_arka.png", [part(n) for n in INNER], 205, 18, (900, 1100))
    def poz():
        body = [n for n in SHELL + ["donen_tabla", "tilt_diregi"]]; shoot("mino_pozlar.png", [part(n, p, t, (dx, 0, 0)) for n in body for p, t, dx in ((-25, 10, 92), (0, 0, 0), (25, -10, -92))], 0, 5, (1700, 900))
    yield "poz", poz
    def patlak():
        s = {"taban": (0, 0, -30), "sasi": (0, 0, 0), "REF_pan_govde": (0, 0, 14), "servo_tablasi": (0, 0, 36), "REF_pan_boynuz": (0, 0, 44), "donen_tabla": (0, 0, 60), "tilt_diregi": (0, 0, 80), "REF_tilt_boynuz": (-30, 0, 98), "REF_tilt_govde": (-42, 0, 98),
             "tilt_braketi": (0, 0, 126), "oled_adaptor_sol": (0, 46, 98), "oled_adaptor_sag": (0, 46, 98), "REF_oled": (0, 60, 98), "bas_on": (0, 105, 98), "REF_vizor": (0, 125, 98), "bas_arka": (0, -62, 98), "govde_on": (0, 88, 0), "govde_arka": (0, -88, 0)}
        L = [((0, 0, -31), "taban", (0, 60)), ((0, 121, 30), "gövde ön", (-150, 60)), ((0, -121, 30), "gövde arka", (150, 60)), ((25, 0, 30), "şasi", (-150, 90)), ((25, 0, 88), "servo tablası", (-190, 40)), ((15, 0, 120), "döner tabla", (-190, 0)), ((13, 0, 170), "tilt direği", (190, 20)), ((13, 0, 225), "tilt braketi", (0, -90)), ((20, 125, 196), "baş ön + vizör", (-60, -160)), ((20, -70, 196), "baş arka", (90, -170))]
        shoot("mino_patlak.png", [part(n, shift=s[n]) for n in ALL], 68, 14, (1500, 1250), labels=L)
    yield "patlak", patlak
if __name__ == "__main__":
    want = set(sys.argv[3:]); [fn() for name, fn in views() if not want or name in want]

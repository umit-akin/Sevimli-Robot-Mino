#!/usr/bin/env python3
"""Iki esitleme denetimi hatayi gercekten yakaliyor mu? Robot ve uygulama kodunun kopyasina tek tek hata konur; denetim KALMALIDIR.

Kullanim: python testler/esitleme/denetim_sinamasi.py [hata_no ...]    (g++ ve node gerekir; NODE ve CXX ortam degiskenleri)
"""
import concurrent.futures as cf, os, pathlib, shutil, subprocess, sys, tempfile, time
ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "testler")); sys.stdout.reconfigure(encoding="utf-8", errors="replace")
from run_tests import NODE, node_env, sanal_flags, CXX
R, U = "yazilim/MINO_C3/", "android/app/src/main/assets/mino.js"
FAULTS = [   # ad, dosya, eski, yeni, hangi denetim
    ("robot uygulamadan cikista uyumuyor", R + "app.cpp", "if(phone.close()==Live::Link::LEFT)parted(false);", "phone.close();", "tutarlilik ble"),
    ("baglaninca sevinmiyor", R + "app.cpp", "setMood(STARRY,Expr::LINK_MS+2600);motion.gesture(NOD);chirp(Tune::LINK);", "setMood(SADNESS,4000);", "tutarlilik ble"),
    ("baglanti simgesi cizilmiyor", R + "app.cpp", "face.setLinked(phone.on());", "", "tutarlilik ble"),
    ("ekrandaki dokunma robota gecmiyor", R + "app.cpp", "onTouch(s[1]-'0',false,true);return;", "return;", "tutarlilik wifi"),
    ("sesli komut yaziya cevrilmiyor", R + "app.cpp", "live.event(Live::E_HEARD,m.label,percent(m.score));", "", "tutarlilik ble"),
    ("bas acisi ters", R + "behavior.h", "pan.pos/50:0", "-pan.pos/50:0", "tutarlilik ble"),
    ("goruntunun bir satiri bozuk", U, "out[o++] = p[i++]; }", "out[o++] = o === 600 ? 0 : p[i++]; }", "tutarlilik ble"),
    ("kopunca uyumuyor", R + "app.cpp", "if(phone.tick(now)==Link::LOST)parted(true);", "phone.tick(now);", "kopma"),
    ("kopar kopmaz uyuyor", R + "live.h", "DROP_MS=4000", "DROP_MS=300", "kopma"),
    ("kacan olaylar istenmiyor", U, "this.push('evt ' + m.last, true)", "this.push('ping')", "kopma"),
    ("dolu tamponda paket yutuluyor", R + "live.h", "if(!send(b,HEAD+n))return;", "send(b,HEAD+n);", "hat"),
    ("bilgi paketi bir kez gidiyor", R + "live.h", "(infoDue||now-infoAt>=INFO_MS)", "infoDue", "hat"),
    ("nabiz atilmiyor", U, "if (now - this.sentAt > PING_MS) this.push('ping');", "", "uzun"),
    ("saat tasinca koptu saniyor", R + "live.h", "now-seenAt>=(fading_?DROP_MS:QUIET_MS)", "now>seenAt+(fading_?DROP_MS:QUIET_MS)", "uzun"),
]
def trial(i):
    name, file, old, new, audit = FAULTS[i]
    with tempfile.TemporaryDirectory() as tmp:
        t = pathlib.Path(tmp)
        for d in ("yazilim/MINO_C3", "testler", "android/app/src/main/assets", "sesler"): shutil.copytree(ROOT / d, t / d, ignore=shutil.ignore_patterns("__pycache__", "*.wav", "demo", "stl"))
        p = t / file; s = p.read_text(encoding="utf-8"); assert s.count(old) == 1, f"{name}: aranan kod {s.count(old)} kez bulundu"
        p.write_text(s.replace(old, new), encoding="utf-8", newline="\n"); exe = t / "sanal.exe"
        c = subprocess.run([CXX, *sanal_flags(t), str(t / "testler/sanal_mino.cpp"), "-o", str(exe)], capture_output=True, text=True, encoding="utf-8", errors="replace")
        if c.returncode: return i, None, "derlenmedi: " + c.stderr[-300:]
        kind, *arg = audit.split(); script = "denetim_tutarlilik.js" if kind == "tutarlilik" else "denetim_baglanti.js"
        r = subprocess.run([*NODE, str(t / "testler/esitleme" / script), str(exe), *(arg if kind == "tutarlilik" else [kind])], capture_output=True, text=True, encoding="utf-8", errors="replace", env=dict(node_env(), KISA="1"))
        rate = next((l.split("%")[-1] for l in r.stdout.splitlines() if "Basari orani" in l), "coktu")
        return i, r.returncode != 0, rate
def main():
    todo = [int(a) for a in sys.argv[1:]] or range(len(FAULTS)); start, caught = time.time(), 0
    with cf.ThreadPoolExecutor(max_workers=min(3, os.cpu_count() or 2)) as pool:
        for i, ok, rate in pool.map(trial, todo): caught += ok is True; print(f"{'YAKALANDI' if ok else 'KACTI    '} {i:2} {FAULTS[i][0]} (en zayif grup %{rate})", flush=True)
    print(f"{caught}/{len(todo)} hata yakalandi, {time.time() - start:.0f} sn"); raise SystemExit(caught != len(todo))
if __name__ == "__main__": main()

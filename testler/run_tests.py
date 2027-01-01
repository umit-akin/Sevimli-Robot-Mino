#!/usr/bin/env python3
"""Donanimsiz yazilim testleri. Python 3 ve g++ gerekir (Windows'ta w64devkit veya MinGW, PATH'te).

Kullanim:  python testler/run_tests.py [grup ...]     
          gruplar: model dsp protokol yuz dans ogrenme canli uygulama cekirdek ekran ekran_arayuz esitleme boyun0 boyun1 boyun2 cdc egitim ses kopru
Derleme ve testler paralel calisir. Baska derleyici icin CXX ortam degiskenini ver.
cekirdek ve esitleme Node.js ister. Node yoksa Arduino IDE 2'nin icindeki kullanilir; NODE ortam degiskeniyle baskasi verilebilir.
"""
import array, concurrent.futures as cf, csv, json, math, os, pathlib, shutil, subprocess, sys, tempfile, time, wave
ROOT = pathlib.Path(__file__).resolve().parents[1]
TESTS = ROOT / "testler"
CXX = os.environ.get("CXX", "g++")
FLAGS = ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror"]
IDE = pathlib.Path("C:/Program Files/Arduino IDE/Arduino IDE.exe")
NODE = [os.environ["NODE"]] if os.environ.get("NODE") else ["node"] if shutil.which("node") else [str(IDE)] if IDE.is_file() else []
def node_env(): return dict(os.environ, ELECTRON_RUN_AS_NODE="1")
def sanal_flags(root):
    """Sanal Mino: iki radyo acik, PIN ve ag parolasi yalniz deneme icin."""
    return [*FLAGS, "-DMINO_LOCAL_SIMULATOR=1", "-DMINO_ENABLE_WIFI=1", "-DMINO_NECK_ARMED=2", "-DARDUINO_USB_CDC_ON_BOOT=1", "-I", str(root / "testler/mocks/kart")]
sys.path.insert(0, str(ROOT / "araclar"))
for stream in (sys.stdout, sys.stderr):
    stream.reconfigure(encoding="utf-8", errors="replace")

def sh(*args, ok=True):
    r = subprocess.run([str(a) for a in args], cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace")
    if ok and r.returncode:
        raise RuntimeError(f"{pathlib.Path(str(args[0])).name} hata {r.returncode}\n{r.stdout}{r.stderr}")
    return r

def cpp(t, name, src, *extra):
    exe = t / (name + ".exe")
    sh(CXX, *FLAGS, *extra, TESTS / src, "-o", exe)
    return sh(exe).stdout.strip()

def security(t):
    exe=t / "pair.exe";sh(CXX,*FLAGS,"-I",TESTS / "mocks/kart",TESTS / "test_pairing.cpp","-lcrypto","-o",exe)
    out=sh(exe).stdout.strip()
    appExe=t / "pair_app.exe";sh(CXX,*FLAGS,"-DMINO_NECK_ARMED=2","-DARDUINO_USB_CDC_ON_BOOT=1","-I",TESTS / "mocks/kart",TESTS / "test_pairing_app.cpp","-lcrypto","-o",appExe)
    return out+"\n"+sh(appExe).stdout.strip()

def motion(t, armed):
    return cpp(t, f"motion{armed}", "test_motion.cpp", f"-DMINO_NECK_ARMED={armed}", "-DARDUINO_USB_CDC_ON_BOOT=1", "-I", TESTS / "mocks")

def app(t):
    """Butun program sahte kartta: basta, 24,8 gun ve 49,7 gun (millis tasmasi) sonrasinda ayni calismali."""
    exe = t / "app.exe"
    sh(CXX, *FLAGS, "-DMINO_NECK_ARMED=2", "-DARDUINO_USB_CDC_ON_BOOT=1", "-DMINO_ENABLE_BLE=0", "-DMINO_ENABLE_WIFI=0", "-I", TESTS / "mocks/kart", TESTS / "test_app.cpp", "-o", exe)
    return "\n".join(sh(exe, start).stdout.strip() for start in ("0", "0x7FFFA000", "0xFFFF8000"))

def ota_boot_app(t):
    exe = t / "ota_boot_app.exe"
    sh(CXX, *FLAGS, "-DMINO_NECK_ARMED=2", "-DARDUINO_USB_CDC_ON_BOOT=1", "-DMINO_ENABLE_BLE=0", "-DMINO_ENABLE_WIFI=0", "-I", TESTS / "mocks/kart", TESTS / "test_ota_boot_app.cpp", "-o", exe)
    return "\n".join(sh(exe, case).stdout.strip() for case in ("success", "stale", "missing", "no-audio", "bad-marker", "corrupt", "no-oled", "nvs-fail"))

def node(script, *args):
    assert NODE, "Node.js bulunamadi (NODE ortam degiskenini ver)"
    r = subprocess.run([*NODE, str(TESTS / "esitleme" / script), *map(str, args)], cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace", env=dict(node_env(), KISA="1"))
    if r.returncode: raise RuntimeError(r.stdout[-3000:] + r.stderr[-1500:])
    return next((l for l in reversed(r.stdout.splitlines()) if l.startswith("GECTI")), "") or "KALDI cikti yok"

def sync(t):
    """Robot yazilimi ile uygulama karsilikli: iki denetimin kisa hali. Tamami belgeler/ESITLEME.md icinde."""
    exe = t / "sanal.exe"; sh(CXX, *sanal_flags(ROOT), TESTS / "sanal_mino.cpp", "-o", exe)
    return node("denetim_tutarlilik.js", exe, "hepsi") + "\n" + node("denetim_baglanti.js", exe, "hat") + "\n" + node("denetim_baglanti.js", exe, "kopma") + "\n" + node("denetim_yasam.js", exe, "hepsi")

def cdc_guard(t):
    """USB CDC kapaliyken GPIO20/21 kullanan yapi derlenmemeli; yalniz pan derlenmeli."""
    base = [CXX, *FLAGS, "-fsyntax-only", "-DARDUINO_USB_CDC_ON_BOOT=0", "-I", TESTS / "mocks", TESTS / "test_motion.cpp"]
    for flag, should in (("-DMINO_NECK_ARMED=2", False), ("-DMINO_HAPTIC=1", False), ("-DMINO_NECK_ARMED=3", False), ("-DMINO_NECK_ARMED=1", True)):
        good = sh(*base, flag, ok=False).returncode == 0
        assert good == should, flag
    return "GECTI derleme kilidi: CDC kapaliyken tilt/titresim reddedildi"

def tone(p, freq, phase=0.0, n=16384):
    p.parent.mkdir(parents=True, exist_ok=True)
    vals = array.array("h", [0 if i < 512 else int(2500 * math.sin(2 * math.pi * freq * (i - 512) / 16000 + phase)) for i in range(n)])
    with wave.open(str(p), "wb") as f:
        f.setparams((1, 2, 16000, n, "NONE", "not compressed")); f.writeframes(vals.tobytes())

def training(t):
    for split, n in (("train", 4), ("test", 2)):
        for label, freq in (("unknown", 370), ("merhaba", 1200)):
            for i in range(n):
                tone(t / "veri" / split / label / f"{i}.wav", freq + i * 3, .2 if split == "test" else 0)
    sh(sys.executable, ROOT / "araclar/train_model.py", t / "veri", "--output", t / "factory.h", "--report", t / "rapor.csv")
    rows = list(csv.DictReader((t / "rapor.csv").open(encoding="utf-8")))
    assert len(rows) == 4 and all(r["true"] == r["prediction"] for r in rows)
    return "GECTI egitim araci: sentetik ton 4/4 (insan sesi basarisi degildir)"

def voices(t):
    tone(t / "ses/merhaba.wav", 700)
    sh(sys.executable, ROOT / "araclar/pack_voices.py", t / "ses", "--output", t / "ses.h")
    assert "{voice_1,16384}" in (t / "ses.h").read_text(encoding="utf-8")
    sh(sys.executable, ROOT / "araclar/pack_voices.py", ROOT / "sesler/demo", "--output", t / "demo.h")
    def lens(p): return [l for l in p.read_text(encoding="utf-8").splitlines() if l.startswith("{voice_")]
    assert lens(t / "demo.h") == lens(ROOT / "yazilim/MINO_C3/voice_assets.h"), "gomulu sesler demo klasoruyle ayni degil"
    return "GECTI ses paketi: ffmpeg'siz donusum, 17 gomulu ses demo klasoruyle ayni uzunlukta"

def bridge(t):
    from ai_bridge import sanitize_reply, validate_message
    assert validate_message({"message": "Merhaba"}) == "Merhaba"
    for bad in ({}, {"message": "   "}, {"message": "a" * 501}, {"message": 42}, []):
        try: validate_message(bad)
        except ValueError: continue
        raise AssertionError(bad)
    assert sanitize_reply({"reply": 7, "action": "delete"})["action"] == "none"
    assert sanitize_reply({"reply": "a" * 400, "action": "heart"}) == {"reply": "a" * 300, "action": "heart"}
    json.dumps(sanitize_reply({"reply": "ş"}))
    return "GECTI yapay zeka koprusu: girdi ve eylem denetimi"

def growth(t):
    exe=t / "yasam.exe";sh(CXX,*sanal_flags(ROOT),TESTS / "test_growth.cpp","-o",exe)
    return sh(exe).stdout.strip()

def portable_profile(t):
    exe=t / "profil.exe";sh(CXX,*sanal_flags(ROOT),TESTS / "test_sync_profile.cpp","-o",exe)
    return sh(exe).stdout.strip()

def audit_input(t):
    return cpp(t, "audit_input", "test_audit_input.cpp")
def audit_store(t):
    exe=t / "audit_store.exe";sh(CXX,*sanal_flags(ROOT),TESTS / "test_audit_store.cpp","-o",exe)
    return sh(exe).stdout.strip()
def audit_wire(t):
    exe=t / "audit_wire.exe";sh(CXX,*sanal_flags(ROOT),TESTS / "test_audit_wire.cpp","-o",exe)
    return node("test_audit_wire.js",exe)

def main():
    start, failed = time.time(), 0
    with tempfile.TemporaryDirectory() as tmp:
        jobs = [("model", lambda t: cpp(t, "model", "test_model.cpp")), ("dsp", lambda t: cpp(t, "dsp", "test_dsp.cpp")),
                ("protokol", lambda t: cpp(t, "protokol", "test_protocol.cpp")), ("eslestirme", lambda t: security(t)),
                ("yuz", lambda t: cpp(t, "yuz", "test_face.cpp")), ("dans", lambda t: cpp(t, "dans", "test_dance.cpp")),
                ("ogrenme", lambda t: cpp(t, "ogrenme", "test_learn.cpp")), ("yasam", growth), ("yasam360", lambda t: cpp(t, "yasam360", "esitleme/test_growth_360.cpp")), ("ota", lambda t: cpp(t, "ota", "test_ota_receiver.cpp","-I",TESTS/"mocks/ota")), ("ota_boot", lambda t: cpp(t, "ota_boot", "test_ota_boot.cpp","-I",TESTS/"mocks/ota",TESTS/"mocks/ota/arduino_core.cpp")), ("ota_boot_app", ota_boot_app), ("canli", lambda t: cpp(t, "canli", "test_live.cpp")), ("esitleme", sync), ("uygulama", app), ("profil", portable_profile),
                ("cekirdek", lambda t: node("test_mino.js")), ("ekran", lambda t: node("test_ekran_sync.js")), ("ekran_arayuz", lambda t: node("test_sanal_egitim_arayuz.js")), ("denetim_girdi",audit_input), ("denetim_kayit",audit_store), ("denetim_profil",audit_wire), *[(f"boyun{a}", lambda t, a=a: motion(t, a)) for a in (0, 1, 2)],
                ("titresim_genis", lambda t: cpp(t, "titresim_genis", "test_motion.cpp", "-DMINO_HAPTIC=1", "-DMINO_WIDE_TILT=1", "-DMINO_NECK_ARMED=2", "-DARDUINO_USB_CDC_ON_BOOT=1", "-I", TESTS / "mocks")), ("cdc", cdc_guard), ("egitim", training), ("ses", voices), ("kopru", bridge)]
        jobs = [j for j in jobs if len(sys.argv) < 2 or j[0] in sys.argv[1:]]; assert jobs, "bilinmeyen grup"
        with cf.ThreadPoolExecutor(max_workers=max(2, os.cpu_count() or 2)) as pool:
            futures = []
            for name, fn in jobs:
                d = pathlib.Path(tmp) / name; d.mkdir(); futures.append((name, pool.submit(fn, d)))
            for name, fut in futures:
                try: print(fut.result())
                except Exception as e: failed += 1; print(f"KALDI {name}: {e}")
    print(f"\n{len(jobs) - failed}/{len(jobs)} grup gecti, {time.time() - start:.0f} sn")
    raise SystemExit(1 if failed else 0)

if __name__ == "__main__":
    main()

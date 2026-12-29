#!/usr/bin/env python3
"""Donanimsiz yazilim testleri. Python 3 ve g++ gerekir (Windows'ta w64devkit veya MinGW, PATH'te).

Kullanim:  python testler/run_tests.py [grup ...]     (gruplar: model dsp protokol boyun0 boyun1 boyun2 cdc egitim ses kopru)
Derleme ve testler paralel calisir. Baska derleyici icin CXX ortam degiskenini ver.
"""
import array, concurrent.futures as cf, csv, json, math, os, pathlib, subprocess, sys, tempfile, time, wave
ROOT = pathlib.Path(__file__).resolve().parents[1]
TESTS = ROOT / "testler"
CXX = os.environ.get("CXX", "g++")
FLAGS = ["-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror"]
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

def motion(t, armed):
    return cpp(t, f"motion{armed}", "test_motion.cpp", f"-DMINO_NECK_ARMED={armed}", "-DARDUINO_USB_CDC_ON_BOOT=1", "-I", TESTS / "mocks")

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

def main():
    start, failed = time.time(), 0
    with tempfile.TemporaryDirectory() as tmp:
        jobs = [("model", lambda t: cpp(t, "model", "test_model.cpp")), ("dsp", lambda t: cpp(t, "dsp", "test_dsp.cpp")),
                ("protokol", lambda t: cpp(t, "protokol", "test_protocol.cpp")), *[(f"boyun{a}", lambda t, a=a: motion(t, a)) for a in (0, 1, 2)],
                ("cdc", cdc_guard), ("egitim", training), ("ses", voices), ("kopru", bridge)]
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

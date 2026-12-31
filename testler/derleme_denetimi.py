#!/usr/bin/env python3
"""Gercek ESP32-C3 derleme denetimi: dort profili arduino-cli ile derler, flash ve RAM kullanimini yazar.

Kullanim:  python testler/derleme_denetimi.py [--cli ARDUINO_CLI] [--ayar cli.yaml] [--profil AD ...] [--calisma KLASOR]
Cekirdek esp32:esp32@3.3.5 ve YAZILIM.md'deki kutuphane surumleri kurulu olmalidir.
--calisma verilirse o klasor saklanir ve sonraki calistirma hizlanir; Windows'ta kisa bir yol sec.
Taslak gecici klasore kopyalanir; ag acik profiller icin orada rastgele bir deneme PIN'i uretilir. Proje klasorune yazmaz.
"""
import argparse, pathlib, re, secrets, shutil, subprocess, sys, tempfile, time
for s in (sys.stdout, sys.stderr): s.reconfigure(encoding="utf-8", errors="replace")
SRC = pathlib.Path(__file__).resolve().parents[1] / "yazilim" / "MINO_C3"
FQBN = "esp32:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=huge_app,FlashSize=4M"
PROFILES = {                                         # ad: (ag acik mi, ek tanimlar)
    "varsayilan": (False, {}),
    "ag_boyun1": (True, {"MINO_NECK_ARMED": 1}),
    "ag_boyun2_titresim": (True, {"MINO_NECK_ARMED": 2, "MINO_HAPTIC": 1}),
    "genis_boyun2_titresim": (True, {"MINO_NECK_ARMED":2, "MINO_HAPTIC":1, "MINO_WIDE_TILT":1, "MINO_KAPAN_OZEL2":1}),
    "wifi_kapali": (False, {"MINO_ENABLE_WIFI":0, "MINO_ONLINE_SERVICES":0}),
    "ssd1306": (False, {"MINO_OLED_SH1106": 0}),
}
FLASH_LIMIT, RAM_LIMIT = 85, 60                      # yuzde; ustu uyari degil, KALDI sayilir

def build(name, cli, work):
    net, defs = PROFILES[name]; sk = work / "taslak" / "MINO_C3"
    # Yol hep ayni: kutuphaneler bir kez derlenir. Onceki profilin dosyalari kalmasin diye taslak iki yerde de silinir.
    for old in (sk, work / "b" / "sketch"): shutil.rmtree(old, ignore_errors=True); assert not old.exists(), old
    shutil.copytree(SRC, sk, ignore=shutil.ignore_patterns("net_secrets.h"))
    if net:
        pin = f"{secrets.randbelow(800000) + 150000:06d}"
        (sk / "net_secrets.h").write_text(f'#pragma once\n#define MINO_CONTROL_PIN "{pin}"\n#define MINO_AP_PASSWORD "{secrets.token_hex(8)}"\n', encoding="ascii")
    # Tanimlar yalniz taslaga eklenir; boylece cekirdek her profilde yeniden derlenmez.
    cfg = sk / "config.h"; cfg.write_text(cfg.read_text(encoding="utf-8").replace("#pragma once\n", "#pragma once\n" + "".join(f"#define {k} {v}\n" for k, v in defs.items()), 1), encoding="utf-8", newline="\n")
    t = time.time(); r = subprocess.run([*cli, "compile", "--fqbn", FQBN, "--warnings", "all", "--build-path", str(work / "b"), str(sk)], capture_output=True, text=True, encoding="utf-8", errors="replace")
    out = r.stdout + r.stderr; fl = re.search(r"Sketch uses (\d+) bytes \((\d+)%\)", out); rm = re.search(r"Global variables use (\d+) bytes \((\d+)%\)", out)
    warn = sorted({l.strip() for l in out.splitlines() if "warning:" in l and "MINO_C3" in l})
    ok = r.returncode == 0 and bool(fl and rm) and int(fl[2]) <= FLASH_LIMIT and int(rm[2]) <= RAM_LIMIT and not warn
    print(("GECTI  " if ok else "KALDI  ") + f"derleme {name}: " + (f"flash {int(fl[1]):,} bayt (%{fl[2]}), RAM {int(rm[1]):,} bayt (%{rm[2]})" if fl and rm else "tamamlanmadi") + f", taslakta uyari {len(warn)}, {time.time() - t:.0f} sn", flush=True)
    for l in warn[:10]: print("   " + l, flush=True)
    if r.returncode: print("\n".join([l for l in out.splitlines() if "error" in l.lower()][:15] or out.splitlines()[-15:]), flush=True)
    return ok

if __name__ == "__main__":
    ap = argparse.ArgumentParser(); ap.add_argument("--cli", default="arduino-cli"); ap.add_argument("--ayar"); ap.add_argument("--profil", nargs="*", choices=list(PROFILES), default=list(PROFILES)); ap.add_argument("--calisma", type=pathlib.Path); a = ap.parse_args()
    cli = [a.cli, *(["--config-file", a.ayar] if a.ayar else []), "--no-color"]
    if a.calisma: a.calisma.mkdir(parents=True, exist_ok=True); res = [build(p, cli, a.calisma) for p in a.profil]
    else:
        with tempfile.TemporaryDirectory() as d: res = [build(p, cli, pathlib.Path(d)) for p in a.profil]
    print("DERLEME DENETIMI " + ("GECTI" if all(res) else "KALDI")); raise SystemExit(0 if all(res) else 1)

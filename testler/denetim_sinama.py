#!/usr/bin/env python3
"""Denetimlerin denetimi: gecici bir kopyaya bilinen hatalari tek tek koyar ve ilgili denetimin KALDI dedigini dogrular.
Once hatasiz kopyanin gectigine bakar; hata, orada olmayan yeni bir KALDI satiri cikarmalidir.

Kullanim:  python testler/denetim_sinama.py [REFERANS_KLASORU]
Referans klasoru verilirse mekanik hatalar da sinanir (numpy, vtk). Proje klasorune yazmaz.
"""
import concurrent.futures as cf, pathlib, shutil, struct, subprocess, sys, tempfile, time
ROOT = pathlib.Path(__file__).resolve().parents[1]; Y = "yazilim/MINO_C3/"
for s in (sys.stdout, sys.stderr): s.reconfigure(encoding="utf-8", errors="replace")
RUN = lambda g: ["testler/run_tests.py", g]; EL, BE = ["testler/elektronik_denetim.py"], ["testler/belge_denetimi.py"]
CASES = [   # (konan hata, dosya, eski, yeni, yakalamasi gereken denetim)
    ("ogrenme yine duz yuvarliyor (v0.4.1 hatasi)", Y + "model.h", "r>int((seed>>16)%uint32_t(den))", "2*r>=den", RUN("model")),
    ("FFT sanal kismi siralamiyor", Y + "model.h", "t=im[i];im[i]=im[j];im[j]=t;", "", RUN("model")),
    ("mikrofon kaymasi atilmiyor (v0.4.1 hatasi)", Y + "dsp.h", "const int32_t y=x-(acc>>7);", "const int32_t y=x;", RUN("dsp")),
    ("ses esigi ortama uymuyor (v0.4.1 hatasi)", Y + "dsp.h", "level16+=(x-level16)/64;", "level16+=0;", RUN("dsp")),
    ("boyun gec frenliyor", Y + "neck.h", "(isqrt(uint32_t(ACC*ACC)+uint32_t(8*ACC)*uint32_t(room))-ACC)/2", "isqrt(uint32_t(3*ACC)*uint32_t(room))", RUN("boyun2")),
    ("asama 0'da servoya darbe gidiyor (v0.4.1 hatasi)", Y + "behavior.h", "if(!Config::PAN_ARMED)return;", "", RUN("boyun0")),
    ("hareket bitince servo kesilmiyor", Y + "behavior.h", "release();settled=0;", "settled=0;", RUN("boyun1")),
    ("yanlis PIN bekletmiyor (v0.4.1 hatasi)", Y + "protocol.h", "return fails>=5&&(int32_t)(until-now)>0;", "(void)now;return false;", RUN("protokol")),
    ("USB CDC kilidi yok", Y + "behavior.h", "(MINO_NECK_ARMED >= 2 || MINO_HAPTIC) && !ARDUINO_USB_CDC_ON_BOOT", "0", RUN("cdc")),
    ("acilista goz kirpilmiyor", Y + "scene.h", "{2850,WINK,", "{2850,JOY,", RUN("yuz")),
    ("dans boynun yetisemeyecegi kadar hizli", Y + "dance.h", "Tune::N_SNAKE,220,true", "Tune::N_SNAKE,120,true", RUN("dans")),
    ("uzun dokunma basiliyken uyutuyor, kapanisa sira gelmiyor", Y + "behavior.h", "taps=0;longSent=true;}", "taps=0;longSent=offSent=true;return 3;}", RUN("boyun0")),
    ("cevapsiz kalan soru yine de ogretiyor", Y + "app.cpp", 'Serial.println("Cevap yok: hicbir sey ogrenilmedi");', "KWS::learn(proto[KWS::HELLO],fv);", RUN("uygulama")),
    ("kapaliyken telefon komutlari calisiyor", Y + "app.cpp", "if(off||scene.id==Scene::BYE){ ", "if(false){ ", RUN("uygulama")),
    ("profil kaydinin boyutu degisti, eski ayarlar silinir", Y + "behavior.h", 'char name[21]="Owner";', 'char name[21]="Owner";uint32_t yeni=0;', RUN("uygulama")),
    ("SDA acilis pinine tasindi", Y + "config.h", "SDA=4,", "SDA=2,", EL),
    ("mikrofona 5 V verildi", "elektronik/baglanti.csv", "JH1;1;3V3;C3 3V3;", "JH1;1;5V_AMP;C3 3V3;", EL),
    ("vida listesi eksik (v0.4.1 hatasi)", "elektronik/malzemeler.csv", "Vida;13;M2x8", "Vida;12;M2x8", EL),
    ("C1 kucuk secildi", "elektronik/malzemeler.csv", "1000 uF, 10 V", "470 uF, 10 V", EL),
    ("varsayilan yazilimda servo acik (v0.4.1 hatasi)", Y + "config.h", "#define MINO_NECK_ARMED 0", "#define MINO_NECK_ARMED 2", BE),
    ("belgede servo delik araligi 33,4 (v0.4.1 hatasi)", "belgeler/MONTAJ.md", "| 27,8 mm |", "| 33,4 mm |", BE),
    ("kirik belge baglantisi", "belgeler/YAZILIM.md", "](MONTAJ.md)", "](YOK.md)", BE),
    ("aksesuar tablosunda parca eksik", "aksesuarlar/README.md", "`dino_sirti`", "dino sirti", BE),
]
def move(p, d):
    b = bytearray(p.read_bytes())
    for i in range(struct.unpack_from("<I", b, 80)[0]):
        v = struct.unpack_from("<9f", b, 96 + 50 * i); struct.pack_into("<9f", b, 96 + 50 * i, *[v[j] + d[j % 3] for j in range(9)])
    p.write_bytes(b)
def drop(p, _): b = bytearray(p.read_bytes()); n = struct.unpack_from("<I", b, 80)[0]; struct.pack_into("<I", b, 80, n - 1); p.write_bytes(b[:-50])
MECH = [("pan servosu 5,4 mm kaymis (v0.4.1 hatasi)", "REF_pan_govde", move, (0, -5.4, 0), "durus"),
        ("pan durdurucu vidasi yok", "REF_pan_durdurucu", move, (0, 0, -30), "hareket"),
        ("servo tablasinin yolunda kart var", "REF_kartlar", move, (0, 0, 12), "takma"),
        ("STL'de delik var", "tilt_braketi", drop, None, "ag"),
        ("flex boyun 1 mm yuksek, basa degiyor", "boyun_flex", move, (0, 0, 1), "aksesuar"),
        ("kol miknatisinin yeri disaridan belli oluyor", "REF_dis_govde", move, (.2, 0, 0), "aksesuar"),
        ("kulak kafanin icine giriyor", "kulak_sag", move, (0, -.6, 0), "aksesuar")]

def call(cwd, args): r = subprocess.run([sys.executable, *args], cwd=cwd, capture_output=True, text=True, encoding="utf-8", errors="replace"); return r.returncode, [l for l in (r.stdout + r.stderr).splitlines() if "KALDI" in l]
def copy(d): w = pathlib.Path(d) / "p"; shutil.copytree(ROOT, w, ignore=shutil.ignore_patterns("*.apk", "__pycache__", "gecici")); return w
def clean(args):
    with tempfile.TemporaryDirectory() as d: code, why = call(copy(d), args); return " ".join(args), code == 0 and not why, why[:3]
def soft(c):
    label, f, old, new, args = c
    with tempfile.TemporaryDirectory() as d:
        w = copy(d); p = w / f; t = p.read_text(encoding="utf-8"); assert t.count(old) == 1, (label, t.count(old)); p.write_text(t.replace(old, new), encoding="utf-8", newline="\n")
        code, why = call(w, args); return label, code != 0 and bool(why), why[:1]
def mech(c, ref):
    label, name, fn, arg, sec = c
    with tempfile.TemporaryDirectory() as d:
        w = pathlib.Path(d) / "ref"; shutil.copytree(ref, w); fn(w / f"{name}.stl", arg); code, why = call(ROOT, ["testler/mekanik_denetim.py", str(w), "--bolum", sec]); return label, code != 0 and bool(why), why[:1]
if __name__ == "__main__":
    t0 = time.time(); ref = pathlib.Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else None
    base = [EL, BE, ["testler/run_tests.py"]]
    with cf.ThreadPoolExecutor(2) as pool: b = list(pool.map(clean, base))
    for label, ok, why in b: print(("GECTI  hatasiz kopya geciyor: " if ok else "KALDI  hatasiz kopya gecmiyor: ") + label + ("" if ok else f" {why}"), flush=True)
    if not all(ok for _, ok, _ in b): raise SystemExit("Once bu denetimler gecmeli.")
    with cf.ThreadPoolExecutor(2) as pool: res = list(pool.map(soft, CASES)) + (list(pool.map(lambda c: mech(c, ref), MECH)) if ref else [])
    for label, ok, why in res: print(("GECTI  yakalandi: " if ok else "KALDI  yakalanmadi: ") + label + (f"\n         {why[0][:150]}" if ok else ""))
    n = sum(ok for _, ok, _ in res); print(f"\nDENETIM SINAMASI {'GECTI' if n == len(res) else 'KALDI'}: {n}/{len(res)} hata yakalandi, {time.time() - t0:.0f} sn"); raise SystemExit(n != len(res))

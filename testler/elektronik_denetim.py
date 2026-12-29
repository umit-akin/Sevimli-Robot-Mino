#!/usr/bin/env python3
"""Elektronik denetim: yazilimdaki pinler ile baglanti listesi, guc butcesi ve malzeme listesi birbirini tutuyor mu?

Kullanim:  python testler/elektronik_denetim.py      (ek paket gerekmez)
Bu, belge ve hesap denetimidir; gercek kartta olcum yerine gecmez.
"""
import csv, pathlib, re, sys
ROOT = pathlib.Path(__file__).resolve().parents[1]; D = ROOT / "elektronik"
for s in (sys.stdout, sys.stderr): s.reconfigure(encoding="utf-8", errors="replace")
bad = 0
def check(ok, text):
    global bad; bad += not ok; print(("GECTI  " if ok else "KALDI  ") + text)
def table(name):
    with (D / name).open(encoding="utf-8-sig", newline="") as f:
        rows = list(csv.reader(f, delimiter=";"))
    assert all(len(r) == len(rows[0]) for r in rows), f"{name}: sutun sayisi tutmuyor"
    return [dict(zip(rows[0], r)) for r in rows[1:]]

cfg = (ROOT / "yazilim/MINO_C3/config.h").read_text(encoding="utf-8")
pins = {k: int(v) for k, v in re.findall(r"\b(SDA|SCL|BCLK|WS|MIC|AMP|TOUCH|PAN|TILT|HAPTIC)=(\d+)", cfg)}
wires, power, bom = table("baglanti.csv"), table("guc_butcesi.csv"), table("malzemeler.csv")
expect = {"SDA": "SDA", "SCL": "SCL", "BCLK": "BCLK", "WS": "WS", "MIC_SD": "MIC", "AMP_DIN": "AMP", "TOUCH": "TOUCH", "PAN": "PAN", "TILT": "TILT", "TITRESIM": "HAPTIC"}

# 1. Pinler
check(len(pins) == 10 and len(set(pins.values())) == 10, f"config.h: 10 islev, 10 ayri GPIO {pins}")
EXPOSED = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 20, 21}
check(set(pins.values()) <= EXPOSED, "butun pinler Super Mini kartinda disari cikiyor")
check(not set(pins.values()) & {2, 8, 9}, "acilis (strapping) pinleri 2, 8, 9 bos")
check(not set(pins.values()) & {18, 19}, "USB pinleri 18, 19 bos")
sig = {}
for w in wires:
    if m := re.fullmatch(r"GPIO(\d+)", w["Kaynak"]):
        check(w["Hat"] in expect and pins[expect[w["Hat"]]] == int(m[1]), f"{w['Soket']}-{w['Uc']} {w['Hat']}: baglanti.csv GPIO{m[1]} = config.h {expect.get(w['Hat'])}")
        sig.setdefault(int(m[1]), set()).add(w["Hat"])
check(set(sig) == set(pins.values()), "config.h'deki her pin baglanti listesinde var")
check(all(len(v) == 1 for v in sig.values()), "bir GPIO iki farkli hatta kullanilmiyor")
uart = {k for k, v in pins.items() if v in (20, 21)}
beh = (ROOT / "yazilim/MINO_C3/behavior.h").read_text(encoding="utf-8")
check(uart == {"TILT", "HAPTIC"} and "#error" in beh and "ARDUINO_USB_CDC_ON_BOOT" in beh, "GPIO20/21 (UART0) kullanan yapi USB CDC kapaliyken derlenmiyor")

# 2. Gerilim seviyeleri ve soketler
into_c3 = {"MIC_SD": "INMP441", "TOUCH": "TTP223", "SDA": "OLED", "SCL": "OLED"}
v33 = " ".join(w["Hedef"] for w in wires if w["Hat"] == "3V3")
check(all(part in v33 for part in into_c3.values()), "C3'e sinyal veren her modul 3,3 V'tan besleniyor (5 V'a dayanikli pin yok)")
check(not any(w["Hat"].startswith("5V") and any(p in w["Hedef"] for p in into_c3.values()) for w in wires), "bu modullere 5 V gitmiyor")
socks = {}
for w in wires: socks.setdefault(w["Soket"], []).append(w)
for s, ws in socks.items():
    check([w["Uc"] for w in ws] == [str(i + 1) for i in range(len(ws))], f"{s}: uclar sirali ({len(ws)})")
    if any(w["Hat"].startswith("5V") or w["Hat"] == "3V3" for w in ws) or s == "JH2": check(any(w["Hat"] == "GND" for w in ws), f"{s}: kendi GND ucu var")
check(all(not w["Hedef"].startswith("GND") and "GND baglama" in w["Not"] for w in socks["JS"]), "hoparlor uclari GND'ye bagli degil")
check(all("C3" not in w["Kaynak"] for w in wires if w["Hat"] in ("5V_SERVO", "5V_AMP")), "servo ve amplifikator C3 uzerinden beslenmiyor")
head = [w for s in ("JH1", "JH2", "JT") for w in socks[s]]
dia = {"AWG28": 1.2, "AWG26": 1.4}; area = sum(3.1416 / 4 * dia[w["Tel"]] ** 2 for w in head)
OPEN = 3.1416 * (18.0 ** 2 - 12.8 ** 2) * (276 - 29 - 200) / 360   # iki olugun pan -29 derecedeki (en dar) ortak alani, mm2
check(area / OPEN < .45, f"boyundan gecen {len(head)} tel: {area:.1f} mm2, acikligin %{100 * area / OPEN:.0f}'i (sinir %45)")

# 3. Guc
def total(branch, col): return sum(int(r["Adet"]) * int(r[col]) for r in power if branch in (None, r["Dal"]))
peak, typ, sv, el = total(None, "Tepe_mA"), total(None, "Tipik_mA"), total("SERVO", "Tepe_mA"), total("ELEKTRONIK", "Tepe_mA")
check(peak <= 3000 * .85, f"adaptor 3000 mA: tipik {typ} mA, hepsi ayni anda tepe {peak} mA (%15 pay birakiyor)")
HOLD, TRIP = 1100, 2200
check(total("SERVO", "Tipik_mA") < HOLD * .7 and sv < TRIP, f"F1 servo dali: tipik {total('SERVO', 'Tipik_mA')} mA < tutma {HOLD}; iki servo kilitli {sv} mA > tutma, uzarsa keser")
check(el <= HOLD, f"F2 elektronik dali: tepe {el} mA <= tutma {HOLD} mA")
c3 = next(int(r["Tepe_mA"]) for r in power if r["Kalem"].startswith("ESP32"))
lo = 4.75 - .1 - .45                                # adaptor alt siniri - PTC/kablo - Schottky
check(lo - 3.3 >= .3, f"C3 5V ucu en kotu {lo:.2f} V: 3,3 V regulatore {lo - 3.3:.2f} V pay (gereken yaklasik 0,3 V)")
rail = sum(int(r["Tepe_mA"]) for r in power if r["Kalem"].startswith(("ESP32", "OLED", "INMP")))
check(rail <= 500, f"C3 kartindaki 3,3 V regulator: {rail} mA <= 500 mA (kart uretimine gore degisir)")
cap = next(int(re.search(r"(\d+) uF", b["Ozellik (alirken bak)"])[1]) for b in bom if "(C1)" in b["Parca"])
check((dip := 700e-3 * 1e-3 / (cap * 1e-6)) <= .75, f"C1 {cap} uF: 700 mA kalkis adiminda adaptor 1 ms gec kalsa bile servo gerilimi {dip:.2f} V duser (sinir 0,75)")

# 4. Malzeme listesi yeterli mi
names = " | ".join(b["Parca"] for b in bom)
for need in ("ESP32-C3", "OLED", "INMP441", "MAX98357A", "TTP223", "SG90", "hoparlor", "adaptor", "PTC", "Schottky", "47 kohm", "100 kohm", "M2x20", "M2x10", "M2x8", "M2x6", "somun", "kopuk bant", "kaucuk ayak"):
    check(need in names, f"malzeme listesinde var: {need}")
qty = {b["Parca"]: int(b["Adet"]) for b in bom}
use = {"M2x20": 4, "M2x10": 4 + 1, "M2x8": 2 + 2 + 4 + 4 + 1, "M2x6": 8 + 4 + 4, "M2 somun": 4, "SG90 mikro servo (180 derece)": 2, "PTC sigorta (F1, F2)": 2}
for k, n in use.items(): check(qty[k] == n, f"{k}: listede {qty[k]}, montajda {n}")
refs = set(re.findall(r"\b([RCDFQ]\d)\b", " ".join(w["Hedef"] + " " + w["Kaynak"] + " " + w["Not"] for w in wires))) - {"C3"}   # C3 = ESP32-C3
have = set(re.findall(r"\b([RCDFQ]\d)\b", " ".join(b["Parca"] + " " + b["Ozellik (alirken bak)"] + " " + b["Not"] for b in bom)))
check(refs <= have, f"semadaki parca kodlari listede var: {sorted(refs)}")
print(f"\nELEKTRONIK DENETIM {'GECTI' if not bad else f'KALDI ({bad})'}"); raise SystemExit(bool(bad))

# Kablolama ve güç

> Çift 10×3 mm 3 V coin motor ve MX1508 için [alternatif titreşim bağlantısı ve motor yuvaları](YAMA_BOYUN_UYKU_TITRESIM.md). Aşağıdaki tablo stok tek MOSFET devresine aittir; iki seçeneği birlikte bağlama.

Tam liste: [baglanti.csv](../elektronik/baglanti.csv). Akım hesabı: [guc_butcesi.csv](../elektronik/guc_butcesi.csv). Alınacaklar: [malzemeler.csv](../elektronik/malzemeler.csv). Bu üç tablo ile yazılımdaki pinler otomatik karşılaştırılır:

```powershell
python testler/elektronik_denetim.py
```

![Bağlantı şeması](resimler/baglanti.png)

## Güç kartı

24,5 x 30 mm delikli plaket. Şasinin sağdaki iki ayağının oluğuna üstten kayar.

```
5 V 3 A adaptör (+) ─┬─ F1 (PTC 1,1 A) ─┬─────────── servolar kırmızı
                     │                  └─ C1 1000 µF
                     └─ F2 (PTC 1,1 A) ─┬─────────── MAX98357A VIN  (C2 10 µF + C4 100 nF modülün dibinde)
                                        └─ D1 ─ JP1 ─ C3 "5V" bacağı
adaptör (−) ───────────── bütün GND'ler burada birleşir
```

- Adaptörü ilk kez bağlamadan önce artı ve eksi arasında kısa devre olmadığını ölç. Sonra yalnız adaptörü tak ve çıkışların 4,9–5,2 V olduğunu gör.
- C1'in şeritli bacağı eksidir. D1'in çizgili ucu C3 tarafına bakar.
- **USB takmadan önce JP1'i çıkar.** Birçok Super Mini kartında USB'nin 5 V'u ile "5V" bacağı doğrudan bağlıdır; atlama takılı kalırsa adaptör bilgisayarın USB portunu besler. Yalnız USB takılıyken servo ve hoparlör çalışmaz, bu normaldir. Servo denerken hem adaptörü hem USB'yi (JP1 çıkık) tak; GND zaten ortaktır.

## Pinler

| GPIO | Hat | Gider |
|---|---|---|
| 0 | PAN | Pan servosu sinyal |
| 1 | TOUCH | TTP223 OUT |
| 3 | MIC_SD | INMP441 SD (100 kΩ ile GND) |
| 4, 5 | SDA, SCL | OLED |
| 6 | BCLK | INMP441 SCK ve MAX98357A BCLK |
| 7 | WS | INMP441 WS ve MAX98357A LRC |
| 10 | AMP_DIN | MAX98357A DIN (47 kΩ ile GND) |
| 20 | TILT | Tilt servosu sinyal |
| 21 | TITRESIM | İsteğe bağlı, MOSFET üzerinden |
| 2, 8, 9 | boş | Açılış pinleri, bağlama |

## Boyundan geçen teller

12 tel: JH1 (5), JH2 (4) ve tilt servosu (3). AWG28 silikon tel kullan; kalın Dupont kablo sığmaz. Demeti baş ortadayken döner tablanın arkasındaki yarıktan geçir, 6 cm boşluk bırak, iki ucunu kablo bağıyla sabitle. Fişleri tel yarıktan geçtikten sonra tak.

## Sık yapılan hatalar

- INMP441 L/R bacağını boş bırakma: GND'ye bağla.
- Hoparlörün hiçbir ucunu GND'ye bağlama; MAX98357A'nın iki ucu da sürer.
- OLED, mikrofon ve dokunma modülünü 5 V ile besleme. C3 pinleri 3,3 V'tur.
- MAX98357A'nın SD ve GAIN bacaklarını boş bırak.
- Servoyu C3 kartının 5V veya 3V3 bacağından besleme.

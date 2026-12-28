# Sevimli Robot Mino

**ESP32-C3 Super Mini · Türkçe · çevrim dışı TinyML · Bluetooth LE · Android · 3B baskı**

MINO; masada duran, sesinize, dokunuşlara ve telefon kumandasına tepki veren küçük, öğretilebilir bir robot. İnternet gerekmez. İsteğe bağlı telefon köprüsü hava durumu ve kısa AI tepkilerini getirir. Geliştirilebilir bir prototiptir; canlı ya da hayvan düzeyinde zekâ değildir.

## Yeni: MINO v0.4.1 OVAL — teknik resim ve servis montajı

![MINO v0.4.1 OVAL - bitmiş ürünün CAD renderı, ön, yan ve arka görünüş](mechanical/v04/MINO_v041_Son_Gorunum.jpg)

**Bitmiş görünüm (CAD renderı):** güncel ön/arka gövde ve dört M2 bağlantılı arka baş STL yüzeylerinden oluşturuldu. OLED gözleri, durum LED’i ve vida başları temsili; fiziksel cihaz fotoğrafı değildir.

![v0.4.1 teknik geometri ve M2 bağlantı haritası](mechanical/v04/technical/MINO_V041_Teknik_Onizleme.jpg)

Önceki dış form renderı: [v0.4 oval CAD](mechanical/v04/MINO_v04_oval_CAD.jpg); güncel vida/kapak detayları teknik paftadadır.

Oval form korunarak gövde iki yarıya ayrıldı; iki arka M2 ve dört alt M2 ile servis montajı, başta dört arka M2 ve iki boyun bağlantısı. Rulman cepleri, baş anahtarı, kablo yolu, LED yuvası ve iç çakışmalar düzeltilmiştir. 990 nötr-pose parça çifti, iki gövde yarısının takılma yolu ve altı arka vida ekseni sayısal kontrol; üç gerçek C3 derlemesi ve host regresyonu başarılı. **Fiziksel donanım henüz test edilmedi.** Yeni servo profili varsayılan kapalı; mekanik tutucular/dişliler doğrulanmadan etkinleştirme.

- **Yeni: [Elektronik raf, kart yerleşimi ve kablolama](mechanical/v04/electronics/README.md)** · [4 pafta montaj PDF](mechanical/v04/electronics/MINO_Elektronik_Montaj.pdf) · [Kart ve kablo yolu](mechanical/v04/electronics/MINO_Elektronik_Yerlesim.png) · [M2 raf montajı](mechanical/v04/electronics/MINO_Raf_Montaj.png) · [Kablolama](mechanical/v04/electronics/MINO_Kablolama.png). 5 yeni STL; gerçek kart, kablo ve güç ölçüleri gerekli. Oval kasa/firmware aynı.
- **Yeni: [İlk baskı ve manuel boyun test seti](mechanical/v04/bench/README.md)** · [Ölçülü kılavuz](mechanical/v04/bench/MINO_Ilk_Baski_Kilavuzu.pdf) · [Ölçü formu](mechanical/v04/bench/OLCU_FORMU.csv). Üretim geometrisi değişmedi.
- [7 pafta A3 teknik resimler / vida, geçme, bant ve kesit](mechanical/v04/technical/MINO_V041_Teknik_Resimler.pdf)
- [Kapak vida geometrisi PNG](mechanical/v04/technical/MINO_V041_Kapak_Baglantilari.png) · [Vida/delik ve bant yakın plan PNG](mechanical/v04/technical/MINO_V041_Vida_Delik_Haritasi.png)
- [Görselli ayrıntılı montaj PDF](mechanical/v04/technical/MINO_V041_Montaj_Kilavuzu.pdf) · [Türkçe metin](docs/MINO_V041_MONTAJ.md)
- [Yeni mekanik ve montaj](mechanical/v04/README.md)
- [Yeni firmware/elektronik talimatı](docs/MINO_V04_OVAL.md)
- [Güncel iki model incelemesi ve test raporu](tests/DOGRULAMA_V041.md)
- [Değişiklik listesi](CHANGELOG.md)

Aşağıdaki v0.3 dosyaları geriye uyumluluk için korunuyor. Yeni oval kasa için eski v0.3 STL'leri kullanma.

![MINO V0.3 özgün CAD görünümü](docs/images/mino-cad.png)

**V0.3:** gerçek ESP32-C3 hedef derlemesi, Android SDK ile üretilmiş imzalı ön prototip APK, yerel sentetik Türkçe yanıtlar, güvenli varsayılan ağ ayarları, daha sağlam BLE protokolü ve baskı kuponu. Fiziksel robot ve telefon testleri henüz yapılmadı.

## v0.3 geriye uyumluluk dosyaları

| İhtiyaç | Dosya / klasör |
|---|---|
| Türkçe montaj PDF | [Montaj kılavuzu](docs/MINO_Montaj_Kilavuzu.pdf) |
| Katman yerleşimi | [Yerleşim PDF](docs/Katmanli_Yerlesim.pdf), [malzemeler](docs/MALZEMELER.csv) |
| Bağlantılar ve montaj | [Adım adım montaj](docs/MONTAJ.md), [pinler](docs/pinler.csv) |
| Arduino | [MINO_C3/](MINO_C3/) — MINO_C3.ino |
| Android | [Kaynak](android/), [ön prototip APK](android/dist/MINO_Companion_v0.3_debug.apk) |
| Öğrenme | [Eğitim rehberi](docs/EGITIM.md), [araçlar](tools/) |
| Kod blokları ve kullanım | [Kod rehberi](docs/KOD_REHBERI.md) |
| 3B baskı | [SCAD](mechanical/MINO_C3.scad), [STL](mechanical/STL/), [mekanik rehber](mechanical/README.md) |
| Bluetooth / Wi-Fi / AI | [Ağ ve telefon](docs/AG_VE_ANDROID.md) |
| Test | [Doğrulama](tests/DOGRULAMA.md), [fiziksel kabul](docs/TEST_PLANI.md) |

## Bağlantılar ve güvenlik

SSD1306 (v0.3) / SH1106 (v0.4.1), INMP441, MAX98357A, 4 Ω 3 W hoparlör, TTP223, iki SG90 ve isteğe bağlı titreşim motoru.

| İşlev | C3 GPIO |
|---|---:|
| OLED SDA / SCL | 4 / 5 |
| I2S BCLK / WS (ortak) | 6 / 7 |
| Mikrofon SD / amp DIN | 3 / 10 |
| Dokunmatik OUT | 1 |
| v0.3 pan/tilt veya v0.4.1 sol/sağ servo PWM | 0 / 20 |
| Titreşim MOSFET gate | 21 (varsayılan kapalı) |

İlk testte kartı USB'den, servo ve amp'i harici regüle 5 V kaynaktan besle; ortak GND.
Servo akımını kart regülatöründen geçirme. SPK+/SPK− GND'ye bağlanmaz.
GPIO20/21 UART0'la paylaşılır: native USB CDC (18/19); motor jumper'ı boot testinde kapalı.
LiPo yalnız mekanik rezerv; doğrulanmamış pil/şarj/boost modüllerini bağlama.
[v0.4.1 ayrıntılı montaj](docs/MINO_V041_MONTAJ.md) · [eski v0.3 şema](docs/MONTAJ.md).

## v0.3 montaj (yeni oval kasa için kullanılmaz)

Nominal 60 × 56 × 95 mm; yüz başına 1 mm serbest boşluk, iki tarafta toplam 2 mm.
M2 vida geçiş 2,4 mm, başlangıç pilotu 1,7 mm.
12 STL türü (11 montaj parçası + kupon); head_joiner'dan iki adet.

![MINO katmanlı montaj](docs/images/montaj-katmanlari.png)

1. Gerçek modülleri kumpasla ölç, tolerance_coupon.stl bas.
2. Alt gövde, iki raf, kapak ve kablo paylarını kuru prova et.
3. Servo horn takmadan 90° merkezle, mekanik sınır ve kablo payını doğrula.
4. Elektronik testi açık gövdede tamamla, M2 ile gevşek monte et.
5. Hareket, ses, akım ve ısınma kontrolü. Görseller CAD'dir, cihaz fotoğrafı değildir.

## Firmware kurulum

Arduino-ESP32 3.3.5, NimBLE-Arduino 2.6.1, Adafruit SSD1306 2.5.18,
GFX 2.0.1, BusIO 1.17.4 ile derlendi. ESP32C3 Dev Module, USB CDC On Boot Enabled,
gerçek cihaz 4 MB ise Huge APP / No OTA. MINO_C3/MINO_C3.ino dosyasını aç.

Bluetooth/Wi-Fi için önce yerel özel dosyayı oluştur:

```sh
cp MINO_C3/net_secrets.example.h MINO_C3/net_secrets.h
```

Kendi benzersiz altı rakamlı PIN'ini ve AP için 12+ karakterli parolanı tanımla.
Boş PIN ile robot çevrim dışıdır. Özel dosyayı ve kişisel firmware binary'sini paylaşma.

```sh
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=huge_app,FlashSize=4M MINO_C3
```

Serial Monitor 115200 / Newline:

```text
cmd merhaba
cmd gozkirp
cmd dans
stats
rms
```

Bunlar doğrudan eylem testidir. Eğitim: önce `teach unknown` sonra `teach hey`,
1 saniye bekle, kısa "Hey Mino" söyle. Min 3, tercihen 10–20 örnek. Ad değişince hey silinir.
`teach merhaba`, `teach gozkirp`, `teach dans` ile kişiselleştir.
17 özgün eSpeak NG sentetik Türkçe yanıt, 16 kHz PCM8 paketi mevcut; doğal anime oyuncusu sesi değildir.
Fabrika kişisel tanıma modeli güvenlik için boş. Sentetik örnek model insan konuşması doğruluğu göstermez.

## Android panel

APK SDK araçlarıyla üretilip debug sertifikasıyla imzalanmıştır, Play Store sürümü değil.
Gerçek telefon ve kartla eşleşme henüz test edilmedi. BLE ile ad, bağ, ses, kişilik, online izin,
Wi-Fi ayarları; besle/okşa/oyna, uyku ve uyandırma. Hava ve AI doğrulanmış online izni ve BLE
bağlantısı ile telefondan gelir. Yerel HTTP yalnız güvenilir LAN'da etkileşim içindir, internete açma.

## Test

```sh
python3 tests/run_tests.py
```

Gerçek derleme sonuçları, C++/Python, 131 geometri ve sınırlamalar: [test raporu](tests/DOGRULAMA.md).
GitHub Actions tekrarlanabilir derleme akışı da dahil.

## Teknik referanslar

- [ESP32-C3 GPIO](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/gpio.html)
- [ESP32-C3 I2S](https://docs.espressif.com/projects/esp-idf/en/v5.4/esp32c3/api-reference/peripherals/i2s.html)
- [Arduino ESP32 LEDC](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/ledc.html)
- [Preferences](https://docs.espressif.com/projects/arduino-esp32/en/latest/libraries/preferences.html)
- [NimBLE-Arduino](https://h2zero.github.io/NimBLE-Arduino/)
- [Android BLE](https://developer.android.com/reference/android/bluetooth/BluetoothGatt)
- [INMP441](https://invensense.tdk.com/wp-content/uploads/2015/02/INMP441.pdf)
- [MAX98357A](https://www.analog.com/en/products/MAX98357A.html)
- [Open-Meteo](https://open-meteo.com/en/docs), [eSpeak NG](https://github.com/espeak-ng/espeak-ng)

Herkese açık proje; ayrı yeniden kullanım lisansı henüz belirtilmemiştir.

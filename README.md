# Sevimli Robot Mino

**ESP32-C3 Super Mini · Türkçe · çevrim dışı TinyML · Bluetooth LE · Android · 3B baskı**

MINO; masada duran, sesinize, dokunuşlara ve telefon kumandasına tepki veren küçük, öğretilebilir bir robot. İnternet gerekmez. İsteğe bağlı telefon köprüsü hava durumu ve kısa AI tepkilerini getirir. Geliştirilebilir bir prototiptir; canlı ya da hayvan düzeyinde zekâ değildir.

## Yeni: MINO v0.4 OVAL — deneysel ön sürüm

![MINO v0.4 gerçek CAD ön, yan ve arka görünümü](mechanical/v04/MINO_v04_oval_CAD.jpg)

Oval gövde, kavisli pleksi, SH1106 OLED seçeneği, merkez mikrofon, çift yan ızgara, alt şarj ışığı, sökülebilir baş ve deneysel diferansiyel. Üç gerçek ESP32-C3 derlemesi, host ve dijital geometri kontrolleri geçti; **fiziksel donanım henüz test edilmedi**. Yeni profil servo varsayılan kapalı.

- [Yeni mekanik ve montaj](mechanical/v04/README.md)
- [Yeni firmware/elektronik talimatı](docs/MINO_V04_OVAL.md)
- [Yeni test raporu](tests/DOGRULAMA_V04.md)

Aşağıdaki v0.3 dosyaları geriye uyumluluk için korunuyor. Yeni oval kasa için eski v0.3 STL'leri kullanma.

![MINO V0.3 özgün CAD görünümü](docs/images/mino-cad.png)

**V0.3:** gerçek ESP32-C3 hedef derlemesi, Android SDK ile üretilmiş imzalı ön prototip APK, yerel sentetik Türkçe yanıtlar, güvenli varsayılan ağ ayarları, daha sağlam BLE protokolü ve baskı kuponu. Fiziksel robot ve telefon testleri henüz yapılmadı.

## Dosyalar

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

SSD1306, INMP441, MAX98357A, 4 Ω 3 W hoparlör, TTP223, iki SG90 ve isteğe bağlı titreşim motoru.

| İşlev | C3 GPIO |
|---|---:|
| OLED SDA / SCL | 4 / 5 |
| I2S BCLK / WS (ortak) | 6 / 7 |
| Mikrofon SD / amp DIN | 3 / 10 |
| Dokunmatik OUT | 1 |
| Pan / tilt servo PWM | 0 / 20 |
| Titreşim MOSFET gate | 21 (varsayılan kapalı) |

İlk testte kartı USB'den, servo ve amp'i harici regüle 5 V kaynaktan besle; ortak GND.
Servo akımını kart regülatöründen geçirme. SPK+/SPK− GND'ye bağlanmaz.
GPIO20/21 UART0'la paylaşılır: native USB CDC (18/19); motor jumper'ı boot testinde kapalı.
LiPo yalnız mekanik rezerv; doğrulanmamış pil/şarj/boost modüllerini bağlama.
[Ayrıntılı şema](docs/MONTAJ.md).

## Montaj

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

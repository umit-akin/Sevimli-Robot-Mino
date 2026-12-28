# Sevimli Robot Mino V0.3 — doğrulama

| Kontrol | Sonuç |
|---|---|
| Gerçek C3 SDK derlemesi, varsayılan (PIN boş, ses dahil) | Geçti. Flash 1.602.796 / 3.145.728 B (50%); statik RAM 100.196 / 327.680 B (30%) |
| Gerçek C3 SDK derlemesi, geçici test PIN ile BLE/Wi-Fi | Geçti. Flash 1.603.710 B (50%); statik RAM 100.196 B (30%), 227.484 B kaldı |
| Gerçek C3 SDK derlemesi, iki radyo derlemeden çıkarılmış | Geçti. Flash 691.864 B (21%); statik RAM 70.040 B (21%) |
| Arduino CLI | 1.6.1; Arduino-ESP32 3.3.5, NimBLE 2.6.1, SSD1306 2.5.18, GFX 2.0.1, BusIO 1.17.4 |
| Android SDK, Java derleme, AAPT2, D8, zipalign, APK imza doğrulama | Geçti. SDK 35 / Build Tools 35.0.0, JDK 17.0.21.1; min SDK 26, v2/v3 imzaları geçerli. Gradle/Android Studio derlemesi yerelde denenmedi. |
| Host C++ | Model, pet ve ağ protokolü testleri geçti |
| Python | AI girdi/eylem validasyonu 2 test geçti; sentetik ton eğitim 4/4; WAV pack testi geçti |
| Sentetik Türkçe KWS | 96 train / 48 test, 47/48 farklı TTS ayarında (aynı motor); insan konuşması başarı oranı DEĞİL. Opsiyonel demo, varsayılan model boş. |
| Türkçe yanıtlar | 17 özgün sentetik WAV, PCM8 270.649 B; fiziksel akustik test yapılmadı |
| CAD | 131/131 kontrol geçti; 12 STL türü, manifold çift kenar + pozitif hacim, tahmini zarf ve ±13° boşluk |
| ZIP | Paket bütünlüğü son aşamada doğrulanır |
| Fiziksel donanım | Yapılmadı: kart, mikrofon, OLED, amp, servo, motor, akım, LiPo, BLE/Wi-Fi, gerçek ses/telefon/montaj |

FQBN: esp32:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=huge_app,FlashSize=4M
(yerelde RISC-V hedef derleme sonucu; gerçek flash kapasitesini ölç).
Statik RAM rakamı çalışma anındaki Wi-Fi/BLE/DMA/stack/min heap değildir. 65/85 KB başlatma
koruması ve stats ölçümü fiziksel kartta değerlendirilmeli. Tek I2S RX/TX değişimi donanımda doğrulanmalı.
Test PIN ve derleme anahtarı pakete dahil edilmedi. APK debug imzalı, Play Store sürümü değil.

```sh
python3 tests/run_tests.py
```

Masa başı ile donanım kabulü farklıdır. Gerçek kartta [kabul listesi](../docs/TEST_PLANI.md).

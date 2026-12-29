# Yazılım: kurulum, ayarlar, komutlar

## Arduino IDE ile yükleme

1. **Dosya > Tercihler > Ek kart yöneticisi URL'leri**: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. **Kart yöneticisi**: `esp32` (Espressif) **3.3.5**.
3. **Kütüphane yöneticisi**: NimBLE-Arduino 2.6.1, Adafruit GFX 2.0.1, Adafruit BusIO 1.17.4, Adafruit SH110X 2.1.15, Adafruit SSD1306 2.5.18. Denetim bu sürümlerle yapıldı.
4. `yazilim/MINO_C3/MINO_C3.ino` dosyasını aç. **Araçlar** menüsü:

| Ayar | Değer |
|---|---|
| Kart | ESP32C3 Dev Module |
| USB CDC On Boot | **Enabled** (kapalıysa tilt servosu olan yapı derlenmez) |
| Flash Size | 4MB |
| Partition Scheme | Huge APP (3MB No OTA/1MB SPIFFS) |

5. Yükle. Kart görünmezse BOOT düğmesine basılı tutup USB'yi tak.
6. Seri monitör: 115200 baud, satır sonu "Yeni satır". `help` yaz.

## config.h içinde değiştirebileceklerin

| Ayar | Varsayılan | Ne zaman değişir |
|---|---|---|
| `MINO_NECK_ARMED` | 0 | Boyun aşamaları: 0 servo yok, 1 yalnız sağ-sol, 2 ikisi. [MONTAJ.md](MONTAJ.md) sırasıyla |
| `MINO_OLED_SH1106` | 1 | Ekran kayık veya karlıysa 0 yap (SSD1306) |
| `MINO_HAPTIC` | 0 | Titreşim devresini kurduysan 1 |
| `PAN_US10_PER_DEG`, `TILT_US10_PER_DEG` | 56 | Servo kalibrasyonunda ölçtüğün değer |
| `PAN_TRIM_US`, `TILT_TRIM_US` | 0 | Baş tam ortada durmuyorsa |
| `PAN_REVERSE`, `TILT_REVERSE` | false | Yön tersse |
| `MIC_LEFT` | 0 | `mic` komutu "diğer yuvada" derse 1 |

Hatalı bir değer (örneğin sınırı aşan açı) derleme sırasında reddedilir.

Bluetooth ve Wi-Fi için `net_secrets.example.h` dosyasını aynı klasörde `net_secrets.h` adıyla kopyala, 6 haneli PIN ve en az 12 karakterli AP parolası yaz. Bu dosya yoksa radyo hiç açılmaz. Dosyayı kimseyle paylaşma.

## Seri komutlar

| Komut | İşlev |
|---|---|
| `help`, `stats` | Yardım; sahip, bağ, bellek ve öğrenilen örnek sayıları |
| `mic` | Mikrofonun hangi yuvada ses verdiğini gösterir |
| `rms` | Ses düzeyi, gürültü tabanı ve eşiği sürekli yazar; tekrar yazınca durur |
| `neck status` / `neck center` | Boyun durumu / ortaya al |
| `neck jog TILT PAN` | Derece olarak tek hareket, 1,5 sn sonra ortaya döner. Yalnız USB'den |
| `cmd ETİKET` | Tepkiyi ses olmadan dener: `cmd kalp` |
| `teach ETİKET`, `cancel`, `forget ETİKET` | Bir ses örneği öğret, vazgeç, unuttur |
| `map ozel1 kalp` | Özel kelimeyi bir tepkiye bağla |
| `name`, `owner`, `volume`, `vad`, `mode calm` veya `mode play` | Ayarlar |
| `mute`, `unmute`, `save` | Sesi kapat, aç; profili hemen kaydet |
| `ble on/off`, `wifi ap/sta/off/forget` | Radyolar |
| `phone feed/pet/game/g1/g2/g3` | Telefon düğmelerini USB'den dener |
| `reset YES` | Profili, öğrenilenleri ve Wi-Fi kaydını siler |

`dur` komutu acil durdurma değildir. Tehlikede adaptörü çek.

## Dosyalar

| Dosya | İşlev |
|---|---|
| `config.h` | Pinler, sınırlar, bütün ayarlar |
| `app.cpp` | Ana döngü, komutlar, tepkiler, kayıt |
| `neck.h` | Boyun matematiği: ivme sınırlı izleyici, açı-darbe dönüşümü |
| `behavior.h` | Jestler, servo ve dokunma sürücüsü |
| `dsp.h` | Mikrofon DC süzgeci, kazanç, gürültü tabanı |
| `audio.h` | Tek I2S biriminde sırayla dinleme ve konuşma |
| `model.h` | Ses özelliği (FFT, log-mel) ve örnekle öğrenen sınıflandırıcı |
| `factory_model.h` | Başlangıç modeli; boş gelir |
| `voice_assets.h` | 17 kısa robot sesi |
| `face.h` | OLED göz ve mimikler |
| `pet.h` | Tokluk, enerji, tahmin oyunu |
| `protocol.h`, `mino_net.h`, `net_config.h` | PIN, komut izin listesi, BLE, Wi-Fi |

## Nasıl çalışır

- Mikrofon 16 kHz örnekler. Ses eşiği aşınca 1,024 saniye kaydedilir, 512 sayılık bir ize çevrilir ve öğrenilen 16 etiketle karşılaştırılır. Benzerlik düşükse veya iki etiket birbirine yakınsa robot tepki vermez.
- İnternet gerekmez. Serbest konuşmayı anlamaz, yalnız öğrettiğin kısa kelimeleri ayırt eder.
- Robot konuşurken veya başı hareket ederken dinleme durur; C3'te tek I2S birimi var ve motor sesi yanlış tetikleme yapar.
- Servolar hareket bitince kesilir, böylece titreme ve ısınma olmaz.
- "Mutluluk", "bağ" ve "enerji" 0–100 arası sayaçlardır; duygu değildir.

## Bilgisayarda test

```powershell
python testler/run_tests.py
```

Python 3 ve g++ gerekir. Windows'ta [w64devkit](https://github.com/skeeto/w64devkit) klasörünün `bin` dizinini PATH'e eklemek yeterli.

Derlerken `bits/c++config.h: No such file or directory` hatası çıkarsa neden, Windows'un 260 karakterlik yol sınırıdır: ESP32 çekirdeğini daha kısa bir klasöre kur.

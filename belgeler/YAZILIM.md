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
| Partition Scheme | Minimal SPIFFS (4MB, iki OTA uygulama bölümü) — OTA için [geçiş rehberi](OTA.md) |

5. Yükle. Kart görünmezse BOOT düğmesine basılı tutup USB'yi tak.
6. Seri monitör: 115200 baud, satır sonu "Yeni satır". `help` yaz.

## config.h içinde değiştirebileceklerin

| Ayar | Varsayılan | Ne zaman değişir |
|---|---|---|
| `MINO_NECK_ARMED` | 0 | Boyun aşamaları: 0 servo yok, 1 yalnız sağ-sol, 2 ikisi. [MONTAJ.md](MONTAJ.md) sırasıyla |
| `MINO_OLED_SH1106` | 1 | Ekran kayık veya karlıysa 0 yap (SSD1306) |
| `MINO_HAPTIC` | 0 | MX1508/MOSFET devresini güvenli şekilde kurup ölçtüysen 1 |
| `MINO_WIDE_TILT` | 0 | Yalnız bütün geniş boyun takımı ve fiziksel kalibrasyon doğrulandıysa 1 |
| `MINO_KAPAN_OZEL2` | 0 | Yalnız temizlenip kapan sözüyle yeniden eğitilmiş özel2 için 1 |
| `PAN_US10_PER_DEG`, `TILT_US10_PER_DEG` | 56 | Servo kalibrasyonunda ölçtüğün değer |
| `PAN_TRIM_US`, `TILT_TRIM_US` | 0 | Baş tam ortada durmuyorsa |
| `PAN_REVERSE`, `TILT_REVERSE` | false | Yön tersse |
| `MIC_LEFT` | 0 | `mic` komutu "diğer yuvada" derse 1 |
| `HOLD_SLEEP_MS` | 850 | Uyutmak için en kısa dokunma süresi (ms) |
| `HOLD_PAIR_MS` | 5000 | Fiziksel eşleştirme eşiği (bırakınca) |
| `HOLD_OFF_MS` | 8000 | Kapatmak için dokunma süresi (ms) |

Hatalı bir değer (örneğin sınırı aşan açı) derleme sırasında reddedilir.

v0.9.5 kaynak sürümünde sabit PIN gerekmez. Mino'nun başına 5 saniye basıp bırak; [güvenli eşleştirme kılavuzu](AG_VE_ANDROID.md). Eski şifresiz HTTP kumandası kapalıdır; [Wi-Fi, MQTT, GitHub ve AI servisleri](BAGLANTI_V095.md) için PubSubClient 2.8 ve ArduinoJson 7.4.2 kütüphaneleri gerekir.

[Boyun, uyku saati ve çift titreşim yamasının uygulama kılavuzu](YAMA_BOYUN_UYKU_TITRESIM.md).

## Açılış ve kapanış

- **Açılış:** adaptör takılınca gözler aralanır, etrafa bakar, **göz kırpar** ve "Merhaba, ben Mino" der. Dokunursan sahne kısalır.
- **Kapanış:** Mino'ya 8 saniye dokun (veya menüden KAPAT, seri portta `off`, yetkili uygulamada Kapat). Önce bilgiler kaydedilir, sonra üzgün yüz, gözyaşı ve ekranda **sallanan el** görünür, ekran kapanır. Veda sırasında dokunursan vazgeçer.
- Kapalıyken ekran, ses, mikrofon ve servolar durur; kart uyanık kalır ve az akım çeker. Tek dokunuş, `on` veya telefondaki "Uyan" yeniden açar.
- **Adaptörü çekersen veda oynamaz**, çünkü o anda enerji kesilir. Önce kapat, sonra fişi çek.
- El ekranda sallanır. Kolların motoru yoktur; başı yavaşça iki yana gider.

## Dokunma

| Dokunuş | Normalde | Menüde | Derste | "Bunu mu dedin?" sorusunda |
|---|---|---|---|---|
| 1 | Sevinir | Sonraki | Kelimeyi geç | Evet |
| 2 | Âşık olur, bağ artar | Seç | Son örneği geri al | Hayır |
| 3 | Menüyü açar | Kapat | – | – |
| Uzun (0,85–5 sn) | Bırakınca uyur | Uyanır | Dersi bitir | Soruyu kapat |
| 5–8 sn, bırakınca | Güvenli eşleştirme | Eşleştirme | Dersi bırakıp eşleştirme | Eşleştirme |
| 8 sn | Veda edip kapanır | Aynı | Kaydedip kapanır | Aynı |

Uzun basarken ekran, bırakınca ne olacağını ve kapanmaya ne kadar kaldığını gösterir. Ara vermeden 6 kez okşarsan başı döner. Dans ederken dokunmak dansı durdurur.

Menü: DERS, SINAV, DANS, YÜZLER, SES, KAPAT, ÇIK. 8 saniye dokunmazsan kapanır.

![Ekran kartları](resimler/ekran_kartlari.png)

## Uygulama ve bekleme

Telefon uygulaması bağlanınca bağlantı simgesi çıkar, Mino sevinir; sağ altta küçük telefon simgesi yanık kalır. Uygulamadan çıkınca veya bağlantı kopunca **bekleme**ye geçer: esner, uyur. Başına dokununca uygulamasız yaşamaya devam eder. Ayrıntı: [ESITLEME.md](ESITLEME.md).

## Yüz ifadeleri

26 ifade var; hepsini görmek için menüden YÜZLER'i seç veya `face tour` yaz. Tek ifade: `face kizgin`. Resim robottaki kodla bilgisayarda çizildi.

![Yüz ifadeleri](resimler/yuz_ifadeleri.png)

## Danslar

| Ad | Hareket |
|---|---|
| `sallan` | Yumuşak sağa sola |
| `robot` | Kesik kesik, köşeli |
| `disko` | Güneş gözlüğüyle hızlı çapraz |
| `vals` | Üç vuruşlu daire |
| `halay` | Omuz omuza adım, gülerek |
| `horon` | Hızlı ve küçük titreme |
| `yilan` | Geniş ve kıvrılan |
| `serbest` | Her seferinde farklı |

Dans en çok 7 saniye sürer, kendi melodisi vardır. **Mino neyi sevdiğini öğrenir:** dans bittikten sonraki 6 saniyede okşarsan veya "aferin" dersen o dansı daha sık seçer, dansı yarıda kesersen daha az. Servolar kapalıyken (`MINO_NECK_ARMED` 0) yüz ve müzik yine oynar. Melodiler bu proje için yazıldı.

## Seri komutlar

| Komut | İşlev |
|---|---|
| `help`, `stats` | Yardım; sahip, bağ, bellek, seviye, öğrenilen örnek ve dans beğenisi sayıları |
| `mic` | Mikrofonun hangi yuvada ses verdiğini gösterir |
| `rms` | Ses düzeyi, gürültü tabanı ve eşiği sürekli yazar; tekrar yazınca durur |
| `neck status` / `neck center` | Boyun durumu / ortaya al |
| `neck jog TILT PAN` | Derece olarak tek hareket, 1,5 sn sonra ortaya döner. Yalnız USB'den |
| `cmd ETİKET` | Tepkiyi ses olmadan dener: `cmd kalp` |
| `teach ETİKET`, `cancel`, `forget ETİKET` | Bir ses örneği öğret, vazgeç, unuttur |
| `lesson`, `lesson ETİKET`, `quiz` | Ekranda yönlendirmeli ders, tek kelime dersi, sınav ([EGITIM.md](EGITIM.md)) |
| `undo` | Son öğrenilen örneği veya `forget` işlemini geri al |
| `ask on`, `ask off` | "Bunu mu dedin?" sorusunu aç, kapat |
| `dance`, `dance halay`, `dance list` | Mino'nun seçtiği dans, belirli dans, liste |
| `face kizgin`, `face list`, `face tour` | Tek ifade, liste, hepsi sırayla |
| `menu`, `off`, `on` | Menüyü aç; veda edip kapan; uyan |
| `map ozel1 kalp` | Özel kelimeyi bir tepkiye bağla |
| `name`, `owner`, `volume`, `vad`, `mode calm` veya `mode play` | Ayarlar |
| `mute`, `unmute`, `save` | Sesi kapat, aç; profili hemen kaydet |
| `ble on/off`, `wifi ap/sta/off/forget` | Radyolar |
| `phone feed/pet/game/g1/g2/g3/faces/off` | Telefon düğmelerini USB'den dener |
| `reset YES` | Profili, öğrenilenleri, eşleşme anahtarını ve eski Wi-Fi kaydını siler |

`dur` komutu acil durdurma değildir. Tehlikede adaptörü çek.

## Dosyalar

| Dosya | İşlev |
|---|---|
| `config.h` | Pinler, sınırlar, bütün ayarlar |
| `app.cpp` | Ana döngü, komutlar, tepkiler, kayıt |
| `neck.h` | Boyun matematiği: ivme sınırlı izleyici, açı-darbe dönüşümü |
| `behavior.h` | Jestler, servo ve dokunma sürücüsü |
| `expr.h` | 26 yüz ifadesi, yumuşak geçişler, kartlar, sallanan el |
| `scene.h` | Açılış ve kapanış sahnelerinin zaman çizelgesi |
| `dance.h`, `tune.h` | Danslar ve hesaplanan melodiler |
| `learn.h` | Ders, sınav, soru, dans beğenisi, seviye |
| `menu.h` | Tek dokunma alanıyla menü |
| `dsp.h` | Mikrofon DC süzgeci, kazanç, gürültü tabanı |
| `audio.h` | Tek I2S biriminde sırayla dinleme ve konuşma |
| `model.h` | Ses özelliği (FFT, log-mel) ve örnekle öğrenen sınıflandırıcı |
| `factory_model.h` | Başlangıç modeli; boş gelir |
| `voice_assets.h` | 17 kısa robot sesi |
| `face.h` | OLED sürücüsü: `expr.h` çizimini ekrana gönderir |
| `pet.h` | Tokluk, enerji, tahmin oyunu |
| `live.h` | Uygulamaya canlı yayın: durum, olaylar, ekran görüntüsü, oturum ([ESITLEME.md](ESITLEME.md)) |
| `protocol.h`, `mino_net.h`, `net_config.h` | Komut izin listesi, fiziksel eşleştirme, BLE kimlik doğrulama |

## Nasıl çalışır

- Mikrofon 16 kHz örnekler. Ses eşiği aşınca 1,024 saniye kaydedilir, 512 sayılık bir ize çevrilir ve öğrenilen 16 etiketle karşılaştırılır. Benzerlik düşükse veya iki etiket birbirine yakınsa robot tepki vermez.
- İnternet gerekmez. Serbest konuşmayı anlamaz, yalnız öğrettiğin kısa kelimeleri ayırt eder.
- Robot konuşurken veya başı hareket ederken dinleme durur; C3'te tek I2S birimi var ve motor sesi yanlış tetikleme yapar.
- Yüz, dans, ders, menü ve sahneler karttan bağımsız dosyalardadır; aynı kod bilgisayarda test edilir. Programın tamamı da sahte bir kart üstünde, sanal saatle çalıştırılır.
- Öğrenme durumu ayrı bir kayıttadır. v0.5 ve v0.6'da öğrettiklerin güncellemeden sonra durur.
- Servolar hareket bitince kesilir, böylece titreme ve ısınma olmaz.
- "Mutluluk", "bağ" ve "enerji" 0–100 arası sayaçlardır; duygu değildir.

## Bilgisayarda test

```powershell
python testler/run_tests.py
```

Resimleri yeniden üretmek için: `python araclar/yuz_gorsel.py ADAFRUIT_GFX_SRC` (pillow gerekir).

Python 3 ve g++ gerekir. Windows'ta [w64devkit](https://github.com/skeeto/w64devkit) klasörünün `bin` dizinini PATH'e eklemek yeterli.

Derlerken `bits/c++config.h: No such file or directory` hatası çıkarsa neden, Windows'un 260 karakterlik yol sınırıdır: ESP32 çekirdeğini daha kısa bir klasöre kur.

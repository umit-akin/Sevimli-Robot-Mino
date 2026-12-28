# Kod ve kullanım rehberi

## Program akışı

```cpp
void setup();  // Donanım, NVS, mikrofon, ağ
void loop();   // Servo, dokunma, ağ kuyruğu, göz ve ses blokları
```

Arduino IDE MINO_C3.ino ile aynı klasördeki app.cpp'yi derler.

| Dosya | İşlev | Değiştirilecek yer |
|---|---|---|
| config.h | Pin, ses, servo limitleri | Gerçek kart pinleri, VAD, açı |
| app.cpp | Durum, komutlar, NVS | Yeni davranış |
| model.h | FFT → log-mel → int8 centroid | KWS ve örnek öğrenme |
| factory_model.h | Başlangıç modeli | PC eğitim çıktısı |
| audio.h | Tek I2S RX/TX | Ses, gain |
| voice_assets.h | 16 kHz PCM8 | pack_voices.py çıktısı |
| face.h | OLED göz/mimik/hava | Mood çizimi |
| behavior.h | Servo, touch debounce | Açı/hareket |
| pet.h | Tokluk, enerji, oyun | Zaman, geri bildirim |
| protocol.h | PIN, HTTP izin listesi, ayar validasyonu | Güvenlik |
| network.h | GATT, Wi-Fi, kuyruk | Ağ |
| net_config.h | Radyo, özel dosya | net_secrets.h (Git dışında) |

## TinyML

```cpp
features.extract(clip, fv);
KWS::learn(proto[etiket], fv);  // teach modunda; etiket örnek değişken
KWS::Match m = KWS::predict(proto, fv, Config::MIN_SCORE,
                             Config::MIN_MARGIN, Config::MIN_EXAMPLES);
```

16 kHz 1.024 s örneği 32 FFT × 16 log-mel = 512 int8 özellik. 16 sınıf, her biri 513 bayt.
Unknown ve bilinen etiket min 3 örnek; düşük skor veya fark reddedilir.
Uyurken sadece HEY sınıfı çalışır. Ad değişince HEY temizlenir.
İnternetsiz, tek prototipli denetimli KWS; LLM veya insan düzeyi zekâ değil.

```text
rms
vad 180
teach unknown
teach hey
teach merhaba
stats
forget hey
name MINO
map ozel1 kalp
teach ozel1
save
```
Teach sonrası 1 saniye bekle, tek kısa örnek. Reset YES profil, model ve Wi-Fi kaydını temizler, BLE'yi durdurur.

## Ses

```cpp
audio.begin();          // RX
audio.play(KWS::HELLO); // RX kapanır, TX açılır
audio.tick();           // 256 örnek/blok, sonra RX
```

16 kHz / 32-bit stereo I2S, INMP441 sol, amp iki slota aynı mono örnek.
Ses veya motor gürültüsünde dinleme bekler; flash PCM8 yaklaşık 16 KB/s.

```sh
python3 tools/pack_voices.py voices
python3 tools/pack_voices.py voices/demo  # Hazır sentetik demo
```

## Mimik ve hareket

```cpp
setMood(JOY, 2200);
motion.gesture(NOD);
motion.buzz(90);
audio.play(KWS::HAPPY);
```

react(label) davranış girişi. Bağ 0..100, tokluk/enerji zamanla değişir.
Düşük tokluk üzgün, düşük enerji uykulu, yüksek bağ mutlu göz eğilimi.
Tek/çift dokunma ve 850 ms uzun dokunuş. Gerçek duygu/bilinç değildir.

```text
cmd kalp
cmd dur
phone feed
phone pet
phone game
phone g2
```

1..3 tahmin oyunu. Ses çalarken "dur" dinlenmez; seri kesme mümkündür.
Fiziksel acil durdurucu değildir; gerekirse gücü kes.

## BLE ve Wi-Fi

```text
ble on
wifi ap
wifi sta
wifi off
wifi forget
```
Kişisel PIN olmadığında radyo açılmaz. AP parolası 12–63 bayt.
Şifreli ve doğrulanmış BLE komutu:
```text
PIN|config MINO|60|35|1|0
```
PIN yer tutucudur. Atomik ayar, ad|bağ|ses|oyuncu|online. HTTP yalnız izin listesi, güvenilen LAN,
PIN açık metin, port yönlendirme yok. Hava/AI BLE üzerinden.

## AI köprüsü
```json
{"message":"Merhaba Mino!"}
```
```json
{"reply":"Merhaba!","action":"happy"}
```
Telefon HTTPS veya güvenilen LAN'da endpoint'e gider; C3 yalnız kısa izinli tepki alır.
```sh
python3 tools/ai_bridge.py --model KURULU_MODEL --host PC_YEREL_IP
```
Yer tutucuları değiştir. Model/hesap dahil değil.

## Test
```sh
python3 tests/run_tests.py
```
Gerçek fiziksel kabul listesi için [TEST_PLANI.md](TEST_PLANI.md).

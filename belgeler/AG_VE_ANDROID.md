# Bluetooth, Wi-Fi ve telefon

Hepsi isteğe bağlıdır. `net_secrets.h` yoksa radyolar açılmaz ([YAZILIM.md](YAZILIM.md)).

## Telefon

Hazır uygulama: `android/dist/MINO_Companion_v0.3_debug.apk`. v0.5 yazılımıyla aynı protokolü konuşur; gerçek telefonda denenmedi. Kaynak ve kurulum: [android/README.md](../android/README.md).

Uygulama kurmadan denemek için: seri monitörde `wifi ap` yaz, telefonu `MINO-C3` ağına bağla, tarayıcıda `http://192.168.4.1` aç.

## Güvenlik

- BLE komutları eşleştirme ve şifreleme ister. PIN sabittir (`net_secrets.h`), bu yüzden güvenilmeyen yerde BLE'yi kapalı tut.
- Wi-Fi sayfası şifresiz HTTP'dir. Yalnız evindeki ağda kullan, modemde port yönlendirme yapma.
- Wi-Fi sayfasında art arda yanlış PIN girilirse bekleme süresi uzar.
- Ayar, öğretme ve Wi-Fi parolası yalnız BLE veya USB'den kabul edilir; Wi-Fi sayfasından kabul edilmez.
- Wi-Fi parolası çipte şifresiz saklanır. Robotu verirken veya satarken önce `reset YES` ver.
- Boyun denemesi (`neck jog`) yalnız USB'den çalışır.

## Çevrim içi mod

Varsayılan kapalı. Açılırsa hava durumu ve yapay zeka isteğini telefon yapar; C3 yalnız kısa ve izinli bir tepki alır (`happy`, `sad`, `surprise`, `heart`, `wink`, `dance`, `sleep`, `wake`). Mikrofon sesi hiçbir yere gönderilmez.

Yerel yapay zeka köprüsü (Ollama kurulu olmalı):

```powershell
python araclar/ai_bridge.py --model KURULU_MODEL --host PC_YEREL_IP
```

## Protokol (geliştirici için)

- BLE servisi `EA2C2200-7816-437E-8BD8-E2F04C39C501`; `2201` komut (yazma), `2202` durum, `2203` ayarlar. UUID'nin geri kalanı aynıdır.
- Komut biçimi `PIN|komut`. Normal komutlar 20 bayta sığar, ayarlar MTU 128 ister.
- Durum: `F070B025E080S0G0W000` (tokluk, bağ, enerji, uyku, oyun, kazanım).
- Toplu ayar: `config ad|bağ|ses|oyuncu|online`. Wi-Fi: `join SSID<LF>PAROLA`.

## Wi-Fi bağlanmıyorsa

1. Ağ 2,4 GHz olmalı; C3 5 GHz görmez.
2. `net_config.h` içindeki verici gücü 8,5 dBm'dir. Bazı Super Mini kartlarında anten uyumu zayıf olduğu için yüksek güç bağlantıyı bozuyor ([Arduino forumu](https://forum.arduino.cc/t/no-wifi-connect-with-esp32-c3-super-mini/1324046), [HomeSpan 780](https://github.com/HomeSpan/HomeSpan/issues/780)). Menzil yetmezse kademeli artır.
3. `stats` boş belleği gösterir. Bellek azsa Wi-Fi veya BLE'den yalnız birini aç.

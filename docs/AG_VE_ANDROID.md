# MINO V0.3 bağlantı, kontrol paneli ve çevrim içi mod
## Arduino
Arduino-ESP32 3.x + NimBLE-Arduino 2.x + Adafruit GFX/SSD1306.
net_secrets.example.h dosyasını net_secrets.h olarak kopyala, benzersiz PIN ve AP parolası gir. Aksi halde radyo kapalı;
Wi-Fi ve online izin varsayılan kapalıdır. Bluetooth Classic/SPP yok.
WiFi BLE same 2.4GHz RF zaman paylaşımı; statik derleme bütçesi tests/DOGRULAMA.md içinde; çalışma anı heap ölçülmedi.
Bellek düşükse BLE/Wi-Fi başlatma koruması vardır; USB seri stats ile ölç.
Gerekirse MINO_ENABLE_BLE/WIFI=0 ve yeniden derle; çevrim dışı işlevler kalır.

BLE GATT:
- 128-bit servis EA2C2200-7816-437E-8BD8-E2F04C39C501
- 2201 komut (authenticated+encrypted write), 2202 durum (read),
  2203 ayarlar (authenticated+encrypted read).
  Son üç UUID'de 2200 yerine ilgili değer, geri kalanı aynı.
- PIN|komut, UTF-8. Normal komutlar 20 bayta sığar; ayarlar için MTU 128.
- Durum: F070B025E080S0G0W000 (tokluk, bağ, enerji, uyku, oyun durumu, kazanım).
- Ayar metni: isim|bağ|ses|oyuncu|online|ip|wifi_modu|hey_sayısı|unknown_sayısı.
  Wi-Fi şifresi asla okunmaz.
- feed, pet, game, g1/g2/g3, sleep, wake, dance, heart, wink, stop.
- config MINO|60|35|1|0 (tek atomik ayar); eski name/bond/volume/mode/online komutları da desteklenir.
- join SSID<LF>PAROLA (yalnız authenticated BLE/yerel USB), wififorget.
- wifiap/wifista/wifioff; wx 195 2 (19.5°C, WMO 2, online açıkken).
- ai happy/sad/... (online açıkken; izinli robot tepkisi).
- teachhey/teachunknown/cancelteach (yalnız BLE ayar bağlantısı).
- USB seri: ble on/off, wifi ap/sta/off/forget; phone feed gibi manuel test.

## Hey + robot ismi
Robot adı varsayılan MINO. Android panelinde isim boşsa MINO seçilir.
Ses modelinin hey sınıfı boş. Önce 3+ farklı komut-dışı örnek (teach unknown),
sonra 3+ (tercihen 10–20) kısa "Hey Mino" örneği (teach hey) öğret.
Android ayarlar panelindeki ilgili buton her basımda tek örnek kaydeder:
1 saniye bekle, yaklaşık 1 saniyede söyle. Adı değiştirdiğinde yalnızca hey
sınıfı temizlenir, kişisel "Hey + yeni kısa isim" örneklerini öğretmen gerekir.
Uzun isim/ifadeyi 1 saniyeye sığdırmak zor; kısa isim seç. Cihaz gerçek uyku
davranışındayken ses tanıma yalnız HEY ile uyanır; diğer komutlar boşta reddedilir.
Dokunma ve telefon/USB uyanma çalışır. Gerçek deep sleep değil; mikrofon dinlemede.
Model ses tanıma eğitimine ve eşik kalibrasyonuna bağlı, hazır konuşma modeli yok.
PC train_model.py veri setinde ayrı hey klasörü kullanılabilir.

## Android
android/README.md: Android Studio derleme, telefon kurulum, BLE eşleştirme,
yerel Wi-Fi ve web kumanda. Android SDK ile ön prototip APK üretildi ve imza doğrulandı; telefon testi yapılmadı.
Bağlanınca üstte bağlantı ve kişiselleştirme paneli. 2.4 GHz SSID+şifre
authenticated BLE ile aktarılır, NVS'de saklanır, flash şifreleme kurulmadı.
Özel PIN ve AP parolası olmadan ağ açılmaz. Fiziksel güvenlik ve
güvenilen LAN şart; yerel HTTP şifrelenmez, port forwarding yok.

## Online
Telefon HTTP(S) işleri yaparak C3 SRAM'ini korur. Kendi girdiğin enlem/boylam
için Open-Meteo HTTPS, robotta kısa hava simgesi/sıcaklık. Bu C3'e doğrudan
internet sorgusu değil, telefon köprüsüdür. Hava/AI yalnız BLE + telefon interneti ve robot tarafından doğrulanmış online izin ile çalışır.
AI: kullanıcı seçili JSON endpoint; tools/ai_bridge.py yerel Ollama köprüsü
örneği. Model, API anahtarı veya ücretsiz bulut hizmeti pakete dahil değil.
Yalnız açıkça yazılan mesaj gönderilir; eylem beyaz listesi ve online izin
C3'te de uygulanır. Yanıt telefonda metin, robotta mimik. Gerçek Türkçe
WAV sentetik konuşma demo dosyaları eSpeak NG ile üretildi; doğal anime karakter sesi değildir.

## Teknik kaynaklar
https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/coexist.html
https://h2zero.github.io/NimBLE-Arduino/
https://developer.android.com/reference/android/bluetooth/BluetoothGatt
https://open-meteo.com/en/docs
https://learn.adafruit.com/li-ion-and-lipoly-batteries/protection-circuitry

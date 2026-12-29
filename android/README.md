# MINO Companion Android (v0.3)

Bu klasör v0.5 çalışmasında değiştirilmedi ve yeniden derlenmedi. v0.5 yazılımı aynı BLE/HTTP protokolünü konuşur.
Bilinen eksikler `belgeler/ONERILER.md` içindedir.

Android Studio ile bu android/ dizinini proje olarak aç. JDK 17, Android SDK 35
ve Gradle 8.9 / Android Gradle Plugin 8.7.3 ile sync/build; ilk kurulum için
geliştirme bilgisayarında internet gerekir. SDK araçlarıyla üretilmiş ve debug sertifikasıyla imzası doğrulanmış APK dist/ altında. Fiziksel telefon testi yapılmadı; Gradle wrapper dahil değil ve Gradle build burada denenmedi.
Android Studio'nun uygun yerel Gradle dağıtımını kullan veya Gradle 8.9 kur.
Build > Build APK(s), sonra telefona kur. Hazır debug APK yalnız bu projenin prototip testi içindir; bir sonraki farklı imzalı derleme önceki APK kaldırılmadan kurulmayabilir.
Uygulama Java, platformun native BLE ve HTTP API'lerini kullanır; harici UI SDK yok.

## İlk bağlantı
1. ESP32-C3 Arduino 3.x + NimBLE-Arduino 2.x + Adafruit GFX/SSD1306/SH110X.
   net_secrets.example.h dosyasını net_secrets.h olarak kopyala, **benzersiz 6 rakamlı PIN ve AP parolasını ayarla**; boş PIN ile BLE kapalıdır.
2. Telefonda Bluetooth aç; Android 12+ Yakındaki cihazlar iznini ver.
   Android 8-11 BLE taraması için konum izni/servisi gerekebilir; uygulama konum okumaz.
3. MINO uygulamasını aç, yeni PIN'i gir, Bluetooth ile bağlan. OS eşleştirme sorarsa
   aynı altı haneli PIN'i gir. BLE şifreleme + passkey authentication istenir;
   eski (just-works) eşleştirme varsa unut ve yeniden eşleştir.
4. Ayarlar oku: robot adı, bağ seviyesi, ses düzeyi, oyuncu/sakin, online izin,
   Wi-Fi IP ve mod. Ayarlar kaydet bu alanları BLE üzerinden yollar ve C3 NVS'de saklar.
5. SSID ve Wi-Fi şifresini gir, "Şifreyi BLE ile kaydet ve bağlan".
   MTU 128 müzakere edilir; MTU yetersizse yeniden bağlan. Şifre yalnız
   authenticated/encrypted BLE üzerinden kabul edilir. NVS flash şifreleme açık değil;
   fiziksel erişimi olan biri flash verisini okuyabilir. Android şifreyi kaydetmez.
   "Wi-Fi ağını unut" BLE veya USB seri komutu wifi forget kayıtlı Wi-Fi'yi siler.
6. Robota besleme, okşama, uyku/dans, 1-3 tahmin oyunu; status ile gerçek durum okunur.
7. Wi-Fi yerel mod: robot ve telefon aynı 2.4 GHz ağına bağlı. Ayarlar oku ile IP'yi al.
   AP modunda Android Wi-Fi ayarlarından MINO-C3 ağına bağlan, IP 192.168.4.1.
   Uygulamada Yerel Wi-Fi ile bağlan. Alternatif telefon tarayıcısı http://192.168.4.1.
   Wi-Fi kontrol HTTP üzerinden sadece güvenilen yerel LAN içindir. Port yönlendirme yapma.
   AP/STA, BLE ile birlikte denenebilir ama düşük bellek/performans durumunda
   tek radyoya geçmek gerekebilir. USB seri "ble off" veya "wifi off".

## Hava ve AI
Çevrim içi mod varsayılan kapalı. BLE ayarından aç/kaydet. Enlem/boylamı kendin gir.
"Al ve göster" telefonun HTTPS ile Open-Meteo'dan güncel koşulu alıp
robotta hava ikonu ve °C gösterir (yalnız doğrulanmış BLE ve online izin). Telefon internetli olmalı.
Open-Meteo'nun ücretsiz erişimi kullanım şartlarına bağlıdır; kaynak: https://open-meteo.com/en/docs .
C3 tek başına doğrudan hava API'sini sorgulamaz; telefon/gateway ağ isteklerini taşır.
Telefon MINO'nun internetsiz AP'sine bağlıysa internet erişimi sınırlanabilir; bu durumda
BLE + telefonun normal internet bağlantısını öneririz.

AI: telefon üzerinden açıkça seçtiğin HTTPS endpoint'e JSON POST {"message":"..."}.
Yanıt {"reply":"Türkçe metin","action":"happy"}.
Eylem izin listesi: happy,sad,surprise,heart,wink,dance,sleep,wake,none.
Robot yalnız kısa seçili eylemi alır; mikrofon sesi, Wi-Fi şifresi veya model API tokenı
robota/servise otomatik yüklenmez. AI yanıtı telefon ekranında; C3'te serbest konuşma
sentezi yok. Endpoint ve koordinatlar isteğe bağlı telefonda saklanır; token saklanmaz.
Ücretsiz bulut servisinin sürekli kullanılacağı garantisi yoktur. İstersen zaten
kurduğun bir yerel Ollama modeli ile araclar/ai_bridge.py kullan (model/çalıştırıcı dahil değil).
Örnek: python araclar/ai_bridge.py --model KURULU_MODEL --host PC_YEREL_IP.
Tokenı telefonda gir. HTTP yerel IP'de şifrelenmez; sadece güvenilen özel ağ.
Dış serviste HTTPS zorunlu, yönlendirmeler kapalı. Hiçbir sağlayıcıya otomatik kayıt yok.

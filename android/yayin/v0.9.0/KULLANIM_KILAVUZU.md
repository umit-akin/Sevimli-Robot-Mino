# Mino Android APK v0.9.0 — Türkçe kullanım kılavuzu

## 1. Telefona kurma

1. [Mino-Android-v0.9.0-test.apk](Mino-Android-v0.9.0-test.apk) dosyasını güvenilir proje kaynağından indir.
2. Android sürümünün en az 8.0 olduğunu kontrol et. Bu minimum sürüm paket manifestinden doğrulandı; tüm Android sürümleri fiziksel olarak test edilmedi.
3. İstersen bilgisayarında PowerShell ile dosya bütünlüğünü karşılaştır: `Get-FileHash .\Mino-Android-v0.9.0-test.apk -Algorithm SHA256`. Beklenen değer [SHA256.txt](SHA256.txt) içindedir.
4. Android dosya yöneticisinden APK'ya dokun. Sistem, bu kaynaktan APK kurmaya izin isterse yalnız kullandığın güvenilir dosya yöneticisi/tarayıcı için izin ver; işlemden sonra bu izni kapat.
5. Eski Mino v0.3 veya farklı imzalı Mino kurulmuşsa Android güncellemeyi reddedebilir. Ayarlarını/öğrenme verini koruma durumunu kontrol etmeden eski uygulamayı silme; eski APK kaldırıldığında telefondaki uygulama ayarları silinebilir. Robotta saklanan öğrenme verileri telefondan ayrıdır.

Bu APK deneme sertifikasıyla imzalanmıştır; kalıcı bir dağıtım anahtarıyla imzalanmış üretim sürümü değildir.

## 2. Robotsuz dene

1. Mino’yu aç. Fiziksel robot gerekmeksizin **Sanal Mino** otomatik başlar; ilk açılış kısa sürebilir.
2. Sanal robot açılış animasyonunu tamamlayınca tokluk, bağ ve enerji değerleri ekrana gelir.
3. Başına dokun, **“Merhaba” de**, **“Dans et” de** gibi sanal olayları kullan. Sesli komutları robot sakin ve dinlemeye hazırken gönder; konuşma veya hareket sırasında ses komutu kaçabilir.
4. Mino ekranından **Besle**, **Sev**, **Aferin**, **Uyut/Uyandır**, danslar ve tahmin oyununu dene.

Sanal modun gerçek hoparlör, fiziksel mikrofon veya servo motoru yoktur. Başın görünümü ve robot yazılımı simüle edilir; sesli komutlar sentetik sinyallerdir. İnternet gerekmez.

![Sanal Mino](gorseller/04_konusma.png)

## 3. Gerçek Mino'ya Bluetooth ile bağlanma

- ESP32-C3 robotunda v0.9.0 firmware yüklü olmalı. [Firmware kaynak ZIP'i](kaynak/Mino-ESP32-C3-v0.9.0-kaynak.zip) içinde kurulum belgeleri vardır.
- `net_secrets.example.h` dosyasının kopyasını **yalnız kendi bilgisayarında** `net_secrets.h` adıyla oluştur. Benzersiz 6 rakamlı kontrol PIN'i ve gerektiğinde güçlü AP parolası ayarla. Bunları paylaşma veya depoya koyma.
- Robot ve telefonda Bluetooth'u aç. Mino'yu aç. **Ayarlar** sayfasına geç; robotun kontrol PIN’ini gir ve **Bluetooth ile bağlan** düğmesini kullan. Android 12+ Yakındaki cihazlar izni, Android 8–11 BLE taraması konum izni isteyebilir. Uygulama GPS verisi kullanmaz.
- Telefon eşleşme kodu istediğinde robot PIN'ini gir. Önceki eşleşme engel oluyorsa cihazı telefonun Bluetooth ayarlarından unut ve yeniden eşleştir.
- Robot v0.9.0 firmware ile bağlanınca uygulama **Mino ile eşitle** ekranını açar. Bir yön seçilmeden profil yazılmaz.
  - **Evet · Telefondan robota:** sanal Mino’nun taşınabilir profilini robotun profiline yazar. Robotun mevcut taşınabilir profilinin yerini alır. Yazılan veri geri okunup doğrulanır.
  - **Hayır · Robottan telefona:** robotun taşınabilir profilini telefona alır, sanal Mino’nun ilgili kayıtlarını değiştirir; robotun profiline telefon verisi yazılmaz.
  - **Vazgeç:** sanal Mino’ya döner, iki profilin aktarımını başlatmaz.
- Eşitleme esnasında Android ve robotun OLED ekranlarında yükleme efekti görünür. Başarıdan sonra Mino uyanır gibi silkelenecek şekilde tasarlanmıştır; fiziksel hareket yalnız güvenli, etkin ve boşta olan servo ekseninde gerçekleşir. Kopma veya doğrulama hatasında başarı bildirimi gösterilmez.
- Bağlantıyı kesmek için **Sanal Mino’ya dön** düğmesine dokun. Bağlantı koptuğunda da sanal Mino otomatik geri döner. Eşitlemeden sonraki robot ilerlemesi telefonun kayıtlarına yansıtılır.
- Gerçek eşleştirme, radyo menzili, OLED ve fiziksel hareket bu ön sürümde bağlı donanımla doğrulanmamıştır.

### Hangi bilgiler aktarılıyor?

- Robot adı, tokluk, enerji, bağ, ses düzeyi, oyun modu, çevrim içi izin ve onay sorusu ayarı.
- Kazanılan oyunlar, oyun sayısı, etkileşim, dokunma, besleme ve sevme sayaçları; ders, onay, sınav başarı kayıtları ve sekiz dansın tercih puanları.
- Gerçek mikrofon ses örnekleri/model prototipleri, robotun mikrofon/servo kalibrasyonu, özel kelime eşlemesi, PIN, Wi-Fi parolası, kişisel AI anahtarı ve ağ yapılandırması aktarılmaz. Sanal ses modeli yalnız telefonda kalır; robotun gerçek eğitim örnekleri korunur. Yeni isimle uyandırma sözcüğünü yeniden öğretmek gerekebilir.
- Sanal Mino uygulama kapalıyken çalıştırılmaz ve yokluğunuzda cezalandırıcı açlık/enerji kaybı oluşturmaz. Uygulama açıldığında son kalıcı kaydından devam eder. Uygulama verilerini silmek/kaldırmak telefondaki kaydı siler. Ani işlem sonlandırmasında son yaklaşık bir saniyenin değişiklikleri kaydedilemeyebilir.


## 4. Sayfalar ve hareketler

| Sayfa | İşlev |
|---|---|
| Mino | Durum göstergeleri, besleme, sevme, ödül, uyku, yüz ifadeleri, sekiz dans ve tahmin oyunu |
| Konuşma | Robotun duyduğu komut ve yanıtların olay dökümü; komut düğmeleri |
| Eğitim | Ders, sınav ve tek kelime öğretme; bilinen kelime başına örnek |
| Ayarlar | Bluetooth/Wi-Fi, robot adı, ses/bağ seviyesi, çevrim içi izin ve isteğe bağlı servisler |

Başına kısa dokunuş selamlama; kaydırma okşama; uzun basma uyku veya kapanış davranışını tetikleyebilir. Fiziksel robot ilk testinde mekanik kurulum tamamlanmadan servo özelliklerini etkinleştirme. Projenin kendi montaj ve test belgelerini izle.

## 5. Yerel Wi-Fi

1. Wi-Fi ayarlarını robotla şifreli Bluetooth üzerinden gönder; robotun IP'sini Ayarlar sayfasından oku.
2. Telefonu aynı güvenilen yerel ağda tut; robot erişim noktası kullanılıyorsa robotun ağına bağlan ve varsayılan IP `192.168.4.1` değerini kontrol et.
3. Mino uygulamasında Ayarlar > **Yerel Wi-Fi ile bağlan** düğmesine dokun.
4. HTTP yerel bağlantı şifreli değildir. Yalnız güvenilen ağda dene; dış ağa açma ve port yönlendirme yapma. Kalıcı profil eşitlemesi, eğitim, özel ayarlar ve Wi-Fi parolası için Bluetooth kullan. Yerel Wi-Fi üzerinden kalıcı profil aktarımı yapılmaz.

## 6. Hava ve yapay zekâ (isteğe bağlı)

Varsayılan kapalıdır. Robot ayarlarından çevrim içi tepkileri açıkça etkinleştir ve kaydet. Hava için koordinat girilir; telefon Open-Meteo'ya istek yapar. Yapay zekâ için kendi güvendiğin HTTPS uç noktanı ve gerekiyorsa anahtarını gir. Uygulama yalnız yazdığın mesajı gönderir. Uygulamada erişim anahtarı saklanmaz; açık HTTP kullanılan yerel ağda ağ trafiği okunabilir. Bu hizmetlerin canlı uçtan uca erişimi bu denetimde sınanmadı.

## 7. Sorun giderme

| Sorun | Kontrol |
|---|---|
| APK yüklenemiyor | Android sürümü, dosya bütünlüğü, eski uygulama imzası, kurulum izni |
| Mino bulunamadı | Robot açık mı, firmware v0.9.0 mı, Bluetooth ve izinler açık mı? |
| PIN hatalı | Robotta ayarlanan 6 rakamı tekrar kontrol et, kilit süresini bekle |
| Wi-Fi bağlantısı yok | Aynı yerel ağ, doğru IPv4 adresi ve doğru PIN |
| Sesli komut görünmüyor | Robotun hareketi ve konuşması bitene kadar bekle; ardından kelimeyi söyle |
| Motor/gerçek ses çalışmıyor | Sanal Mino fiziksel motor veya hoparlör çalıştırmaz |

Test sonuçları ve henüz fiziksel olarak doğrulanmamış alanlar için [test raporuna](raporlar/TEST_RAPORU.md) bak.

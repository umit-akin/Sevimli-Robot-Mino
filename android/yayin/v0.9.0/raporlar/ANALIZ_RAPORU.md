# Mino Android APK v0.9.0 — Teknik analiz

**30 Aralık 2026 · Test/ön sürüm.** Kaynak: kullanıcının Google Drive'dan paylaştığı Sevimli_Robot_Mino_v0.8.0.zip (7.295.416 bayt; SHA-256 938d2d99b7984b3e113c95f5f69b29e3ead37fb603e92ac976956c1dd7ec3a5e). 193 arşiv girdisi, yol güvenliği ve CRC denetlendi. Orijinal arşiv ve mevcut GitHub v0.6 mekanik/proje ağacı korunmuştur.

## Mimari ve değişiklikler

| Bileşen | v0.9.0 değişikliği |
|---|---|
| Android/WebView, Java, HTML, JS | Otomatik sanal yaşam; cihaz içi profil ve ayrı sanal ses modeli kaydı; iki yönlü eşitleme seçimi; hatada geri dönüş; yükleme ve uyanış animasyonu. |
| ESP32-C3 | Versiyon 1 taşınabilir profil protokolü: 78 bayt, 104 Base64URL karakteri. GATT 2205 okuması, PIN ile kimlik doğrulanan sync komutu. Profil alanları doğrulandıktan sonra NVS'ye kaydedilir; geçersiz veri reddedilir. |
| Sanal Mino | Gerçek firmware kodu, sahte kart ve radyo ortamı, Emscripten 3.1.74 ile paket içindeki WebAssembly. Sanal prototipler sadece yerel simülatörde saklanır. |
| Oyun | Sayı tahmin düğmeleri firmware'in 1100 ms kabul aralığına uyacak şekilde 1200 ms gecikmeli etkinleştirilir (v0.8 kaynakta saptanan erken tahmin hatası). |
| Paket | Android 0.9.0, versionCode 5, minSdk 26, targetSdk 35, com.mino.companion. |

Profil robot adı, temel bakım ve bağ değerlerini, ses/mode/online/ask ayarlarını, dört 32 bitlik etkileşim sayacını, oyun istatistiklerini, ders/onay ve 16 kelimenin sınav sonuçlarını, 8 dans tercih puanını taşır. Sınav sayaçları firmware'in normal 0–30 sınırında tam korunur. Gerçek donanımın ses prototipleri, mikrofon ve servo kalibrasyonu, özel eşleme, sahip adı, PIN, Wi-Fi bilgileri ve AI anahtarları taşınmaz. Sanal ses prototipleri telefonun yerel kaydında ayrı kalır; gerçek robotun eğitim örneklerine yazılmaz. Robot ve sanal Mino'nun ses temelli seviye/kelime sayısı bu nedenle farklı olabilir. Bir yön seçilmeden profil yazılmaz.

## Güvenlik ve sınırlamalar

- GATT profil özelliği şifreli ve kimliği doğrulanmış BLE okuması ister. Yazmada uygulama PIN'i ve şifreli BLE gereklidir; HTTP izin listesinde profil yazma yoktur. Uzaktan profil aktarımında BLE MTU en az 119 gerekir; küçük MTU'da yükleme düğmesi devre dışıdır.
- Yerel Wi-Fi mevcut HTTP kontrol akışını kullanır; uçtan uca şifreli değildir. Bu nedenle kalıcı profil eşitlemesi Bluetooth'a özeldir. Güvenilmeyen ağlarda kullanılmamalı, port yönlendirme yapılmamalıdır.
- PIN yalnız hatırlama seçildiğinde uygulama özel kayıt alanında tutulur; profil ve sanal modeller cihaza kaydedilir. Manifestte allowBackup=false. Bu bir şifreli kasa veya fiziksel erişime karşı mutlak koruma değildir. Kaldırma/veri sıfırlama kayıtları siler.
- Android tarafında önceki APK v0.3 idi; v0.9.0 kaynaklarından yeniden üretildi. AGP 8.7.3 bağımlılığı ağ erişiminde çözülemedi; doğrudan resmi Android SDK araçları (aapt2, JDK17 javac, D8, zipalign, apksigner) kullanıldı. Gradle ve Android Lint tamamlanmış sayılmaz.
- APK test sertifikası ile imzalanmıştır. Farklı imzalı eski sürüm yerinde güncellenmeyebilir; önce verilerin korunması değerlendirilmeli. Özel imza anahtarı dağıtılmamıştır. Gerçek firmware yapılandırma ve deneme derleme PIN'leri paylaşılmaz.
- Profil RAM'de bütün olarak doğrulanır. NVS üç mevcut anahtara yazılır; başarısız kayıt halinde yeni profil okuması başarıyı doğrulamaz. Güç kesintisiyle üç anahtar arasında atomik bir işlem garanti edilmez; fiziksel güç kesintisi testi gerekir.
- Uygulama ön planda sanal Mino'yu çalıştırır; kapanınca son kaydı saklar. Arka planda sürekli yaşam yoktur. Kayıt aralığı yaklaşık 1 s; ani süreç sonlandırmasında son değişiklikler kaybolabilir.
- Yükleme sırasında OLED kartı animasyonlu, Android'de hareketli çubuk. Doğrulanan işlemden sonra uyanış/silkeleme komutu, yalnız boşta ve güvenli şekilde etkinleştirilmiş boyun ekseninde çalışacak şekilde sınırlandı. OLED/servo davranışı sahte kart testinde doğrulandı, gerçek donanımda değil.
- Gerçek Android telefon ve fiziksel ESP32-C3 bağlı değildi. Android API 35 emülatörü yazılım hızlandırmada açılma zaman aşımına uğradı (ADB offline). Tarayıcı + gerçek WASM ile test, Android WebView veya gerçek BLE testi yerine geçmez. Mevcut analiz penetrasyon testi değildir.

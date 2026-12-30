# Mino v0.9.0 — Test raporu

**30.12.2026 | Sürüm: test/ön sürüm.** Sonuçlar gerçek telefon veya fiziksel robot kabul testi değildir. Kaynak kod, ESP32 derleyicisi, sahte kart/radyo ve uygulamanın gerçek HTML/JS/WASM'ı üzerinden ölçülmüştür. APK'nın kaynak dosyalarıyla eşleşmesi ve imzası doğrulanmıştır.

## Sonuç tablosu

| Denetim | Sonuç | Açıklama |
|---|---:|---|
| v0.9.0 yazılım regresyonları | **18/18 geçti** | Model/DSP, ses, yüz, dans, oyun, hareket sınırları, uygulama, canlı yayın, profil ve NVS, güvenli protokol |
| v0.9.0 yeni profil ve eşitleme tarayıcı senaryoları | **29/29 geçti** | İki bağımsız WASM firmware örneği; native BLE köprüsü taklit edildi; iki yön, kalıcı yerel ses modeli, başarısız yazım, iptal ve kopma |
| v0.9.0 ek mobil ekran/etkileşim senaryoları | **15/15 geçti** | 320×640, 360×800, 412×915, 768×1024, 844×390; besleme, sevme, oyun zamanlaması, ders ve ayar |
| v0.9.0 tam canlı tutarlılık | **%99,90** | 33.566/33.574; en düşük alt grupta %99,90, kabul eşiği %96 |
| v0.9.0 tam bağlantı ve uzun süre | **%99,89** | 213.914/213.920; en düşük grup %99,89, eşik %96; uzun alt gruplar 203.980/203.981 |
| Elektronik ve belge | **Geçti** | v0.9.0 kaynak kopyasında tekrar |
| Mekanik denetim | **Geçti (v0.8.0 temel proje)** | Geometri değişmedi; 50/50 parça yeniden üretildi, çarpışma/mesafe denetimi geçti |
| Denetim hata enjeksiyonları | **44/44 yakalandı (v0.8.0 temel proje)** | Genel 30/30, eşitleme 14/14. Yeni v0.9 profil testleri ayrıca 18 yazılım grubu ve 29 tarayıcı senaryosunda. |
| APK doğrulama | **Geçti** | CRC, zipalign, v2/v3 imzası, Android manifest v0.9.0, SDK 26–35, 6/6 asset aynı |
| OLED animasyonu | **Sahte kartta geçti** | 12/12 farklı kare; yükleme, iptal, uyanış ve zaman aşımı. |
| Gerçek Android/ESP32-C3, servo, OLED, mikrofon ve gerçek BLE | **Yapılmadı** | Bağlı cihaz yok; API 35 emülatörü ADB offline olarak zaman aşımına uğradı. |
| AGP/Gradle, lint | **Tamamlanmadı** | AGP ağ bağımlılığı nedeniyle resmi SDK araçlarıyla APK doğrudan derlendi. |

## ESP32 firmware derleme sonuçları

**4/4 gerçek Arduino CLI derlemesi geçti** (flash sınırı %85, RAM sınırı %60).

| Yapı | Flash | RAM | Taslak uyarısı |
|---|---:|---:|---:|
| ag_boyun1 | 1.654.722 bayt (%52) | 106.156 bayt (%32) | 0 |
| ag_boyun2_titresim | 1.655.048 bayt (%52) | 106.156 bayt (%32) | 0 |
| varsayilan | 1.646.582 bayt (%52) | 106.140 bayt (%32) | 0 |
| ssd1306 | 1.645.994 bayt (%52) | 106.124 bayt (%32) | 0 |

## Yeni eşitleme testleri

- Sanal Mino'nun otomatik açılışı, yemek ve ayar değişimi, yerel kaydın kapatıp açınca korunması, sanal ses modelinin birebir geri yüklenmesi.
- Bluetooth köprüsü taklidinde kullanıcı seçmeden profil yazılmıyor. Evet ile telefondan bağımsız robot firmware'ine birebir profil; geri okuma ile doğrulama.
- Hayır ile robottan telefona profil; robotta sync yazma komutu yok. Gerçek robot modu kapatılınca sanal Mino aynı profille devam ediyor.
- Yazım başarısız olursa doğrulanmış başarı gösterilmez. Eşitleme iptali veya bağlantı kopmasında sanal Mino'ya dönüş. Yapılan başarılı yön seçiminden sonra ilerleme yerel kayda yansıyor.
- Sahte kart C++ birim testi: 104 karakter kodlama, NVS kaydı/yeniden yükleme, hatalı veri, HTTP üzerinden yazma yasağı, yerel mikrofon örneklerinin korunması, OLED ve uyanış.

**Sınırlama:** %100 canlı tutarlılık iddia edilmez: 8 anlık tutarlılık ve 6 hat/uzun çalışma uyuşmazlığı ham JSON'da kayıtlıdır. Testler simülasyon; fiziksel Android WebView, gerçek radyo, gerçek NVS güç kaybı ve gerçek mekanik hareket doğrulanmadı.

[Profil testleri JSON](tarayici-profil.json) · [Ek UI senaryoları JSON](tarayici-ek.json) · [Tam tutarlılık JSON](hepsi.json) · [Tam bağlantı JSON](baglanti.json) · [Ham günlükler](ham-loglar/)

OLED simülatöründen 12 farklı kare (sahte ekran yazı karakterlerini kutu şeklinde çizer; gerçek OLED font görünümü değildir):

![Sanal firmware OLED yükleme efekti](../gorseller/08_oled_yukleme.gif)

Gerçek cihazda izlenecek adımlar için [fiziksel kabul kontrol listesi](../FIZIKSEL_TEST_LISTESI.md).

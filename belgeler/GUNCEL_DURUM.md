# Mino — Güncel denetim ve analiz sonuçları

[← Proje ana sayfası](../README.md) · [Sistem mimarisi](MIMARI.md)

## Güncel kaynak — v0.9.6 OTA (01.01.2027)

- [OTA yayın öncesi GitHub Actions](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/53054106376): Android APK, emülatör, yazılım/Java denetimi ve ESP32-C3 firmware işleri başarılı. Yayın işi bilinçli olarak atlandı (test çalışması).
- [Ana dal denetimi](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/53054812560): yazılım/belgeler, mekanik, Android ve ESP32-C3 işleri 4/4 başarılı.
- 28/28 yazılım grubu, 23/23 Android emülatör senaryosu, altı donanım profili. BLE eşitleme %99,95 (v0.9.5 ile aynı iki ekran örneği farkı), Wi-Fi %100; yaşam protokolleri iki benzetimde %100.
- 3 saniye karar sınırı, yanlış imza/donanım, geri sürüm, bağlantı kesintisi, ret kilidi, yeniden bağlantı ve yeni sürüm doğrulaması denetlendi.
- Kalıcı imzalı Releases varlıkları henüz yok; ilk USB geçişi, gerçek OTA aktarımı ve güç kesintisi kabulü bekleniyor. Telefon GitHub'dan indirip yetkili BLE bağlantısıyla robota aktarır.
- [OTA ve bir defalık imza kurulum kılavuzu](OTA.md) · [Duyurular](../README.md#güncelleme-duyuruları).

## Geçmiş: v0.9.5 fiziksel eşleştirme

[Kullanım, protokol ve kabul denemesi](AG_VE_ANDROID.md) · [Bluetooth/Wi-Fi mimarisi, ayrı grafikler ve yayın denetimi](BAGLANTI_V095.md).

- [İlk eşleştirme denetimi](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/52966459389): 4/4 iş başarılı.
- [Wi-Fi güvenlik ve servis denetimi](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/52968221754): Android ve yazılım/belgeler başarılı; altı ESP32 profilinin tamamı derlendi, ancak ArduinoJson geçici dizi referansı uyarısı nedeniyle denetim kaldı. Uyarı düzeltilmiştir; ana daldaki son denetim ve imza doğrulaması beklenir.
- Fiziksel 5/8 sn dokunma, 30/120 sn sınırları, kimlik/anahtar ve yeniden eşleştirme, yetkisiz komut, tekrar oynatma, şifreli STA kaydı, eski telefon iptali, gerçek app.cpp benzetimi yerel testte geçti.
- Gerçek cihaz kabulü, CA/broker kurulumu ve aynı v0.9.4 özel APK anahtarı ile imzalı yayın henüz yapılmamıştır. Önceki APK bağlantısı yalnız yeni imzalı yayın başarılı olduğunda değişir.

## Önceki doğrulanan durum (v0.9.4 / boyun-uyku-titreşim yaması)

| | Durum |
| --- | --- |
| Son yayımlanan Android APK / firmware paketi | **v0.9.4 ön sürüm** — [APK ve yayın notları](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.4). |
| Güncel robot ve uygulama kaynak kodu | **31.12.2026 kaynak yaması**: geniş boyun, saatli uyku ve MX1508 çift titreşim. [Yama kılavuzu](YAMA_BOYUN_UYKU_TITRESIM.md). |
| Doğrulanan yazılım/donanım tasarım tabanı | [Kaynak commit `1836a8e`](https://github.com/umit-akin/Sevimli-Robot-Mino/commit/1836a8ecc3ebc46f3491a527f4fbd9b494c4f680) |
| GitHub Actions | [26. ana dal denetim çalışması](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/52952504357) — 4/4 iş başarılı. |

**Önemli fark:** Güncel kaynak yaması derleme ve bilgisayar denetimlerinden geçti. Yeni APK GitHub Actions içinde derlendi, fakat ayrı Releases paketi olarak yayımlanmadı. Ana sayfadaki APK ve kare kodu hâlâ son yayımlanmış v0.9.4 test paketini indirir. Fiziksel robot ve gerçek Android telefonla kabul denemesi yapılmış olarak gösterilmez.

## 1. Doğrulanmış test sonuçları

| Denetim | Sonuç | İncelenen kapsam |
| --- | --- | --- |
| Yazılım (C++ / Node.js) | **26/26 grup geçti** | Açılış, kapanış, öğrenme, profil, dans, servo sınırları, PIN, uyku, saat, titreşim süre sınırı, OLED aktarımı. |
| Android arayüzü | **9/9 grup geçti** | Sanal mikrofon, gerçek OLED görüntüsü, bağlantı, saat komutu ve ön plana dönme. |
| ESP32-C3 | **5/5 derleme geçti, 0 kaynak uyarısı** | Varsayılan, pan, iki servo + titreşim, geniş boyun + titreşim + özel kapanış, alternatif SSD1306 ekran. |
| Android / WebAssembly | **Geçti** | Debug APK derleme; sanal motor gerçek firmware kaynağıyla derlenip yaşam/profil denetiminden geçti. |
| Mekanik | **Geçti** | Stok montaj, takma yolları, ağ bütünlüğü, pan/tilt, aksesuarlar, geniş boyun iki arka kabuk seçeneği ve titreşim montajı. |
| Elektronik ve güç | **Geçti** | GPIO/soket tutarlılığı, güç bütçesi, koruma, tel açıklığı ve malzeme listesi. Hesap ve belge denetimidir. |
| Belge denetimi | **Geçti** | Kılavuzlar, bağlantılar, parça adları, görseller, ayarlar, lisanslar. |
| Gerçek robot/telefon | **Bekliyor** | Sürtünme, kablo esnekliği, motor kalkış akımı, sıcaklık, devrilme, gürültü, telefon/robot kabulü. |

[Denetim kayıtları](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/52952504357) · [Gerçek robot kabul test planı](TEST_PLANI.md).

## 2. ESP32-C3 kaynak kullanımı

Derleme raporu: ESP32-C3 **4 MB flash / Huge APP** ayrımı. Yüzdeler Arduino derleyicisinin ilgili program alanı ve statik RAM kullanımına aittir; çalışma anındaki toplam/tepe bellek kullanımı değildir.

| Profil | Flash (bayt) | Statik RAM (bayt) |
| --- | ---: | ---: |
| Varsayılan | 1.657.000 | 107.340 |
| Ağ + pan | 1.665.134 | 107.364 |
| Ağ + iki servo + titreşim | 1.665.758 | 107.364 |
| Geniş boyun + titreşim + özel kapanış | 1.665.822 | 107.364 |
| SSD1306 ekran | 1.656.412 | 107.324 |

Bütün profiller yaklaşık **%52 flash, %32 statik RAM** kullanır; proje kaynak kodu uyarısı yoktur.

## 3. Mekanik analiz

| Analiz | Stok takım | Geniş boyun takımı |
| --- | ---: | ---: |
| Pan yazılım sınırı | ±25° | ±25° |
| Tilt yazılım sınırı | ±10° | ±15° |
| CAD tilt taraması | ±12° / 9 poz | ±17° / 35 poz |
| Her tilt pozunda incelenen parça çifti | 77 | 77 |
| Birleşik pan/tilt | 25 poz × 6 çift | 25 poz × 6 çift |
| Aksesuar çarpışma denetimi | 230 durum | 230 durum |
| Mekanik durdurucu denemesi | ±14,5° | ±18,5° |

Geniş boyun denetiminde ızgaralı ve ızgarasız arka kabuk seçenekleri geçti. STL ağları denetlendi. Tabanın iki yanındaki motor yuvaları ve MX1508 kart zarfı için CAD girişim bulunmadı.

**Analiz kararı:** ±22° aday hareketinde OLED/adapter ve flex ile temas bulundu; bu nedenle ±15° yazılım sınırı seçildi. Durdurucular korunarak ±17° CAD taraması yapıldı. İsteğe bağlı bileşenler fiziksel kalibrasyon yapılana kadar yazılımda kapalıdır.

[Baskı dosyaları ve fiziksel montaj adımları](YAMA_BOYUN_UYKU_TITRESIM.md) · [Montaj](MONTAJ.md).

## 4. Elektronik ve güç analizi

Aşağıdaki değerler kaynak tablodaki **stok tasarım için hesaplanan bütçedir**, gerçek robot üzerinde ölçüm değildir.

| Kalem | Sonuç |
| --- | ---: |
| Adaptör kapasitesi | 5 V / 3.000 mA |
| Hesaplanan tipik akım | 457 mA |
| Hesaplanan eşzamanlı tepe | 2.483 mA |
| Elektronik dalı tepe / sigorta tutma akımı | 1.083 / 1.100 mA |
| C3 3,3 V regülatörüne hesaplanan yük | 383 mA |
| Boyun kablo açıklığı doluluk oranı | %22 |

Elektronik dalındaki pay dardır. **Çift titreşim motoru mevcut stok güç hesabına dahil değildir.** Yeni 3 V motor beslemesi için toplam kalkış akımı ölçülmeli, uygun regülatör ve koruma seçilmeli; aynı adaptör kullanılacaksa bütçe yeniden hesaplanmalıdır. GPIO21 açılış UART darbesi ve fiziksel motor besleme ayrımı [yama kılavuzunda](YAMA_BOYUN_UYKU_TITRESIM.md) açıklanmıştır.

[Kablolama ve güç](KABLOLAMA.md) · [Malzeme listesi](../elektronik/malzemeler.csv) · [Güç bütçesi](../elektronik/guc_butcesi.csv).

## 5. Kullanıma geçmeden önce

- Gerçek SG90 ölçüsü, kupon, servo kalibrasyonu ve fiziksel açıklıklar doğrulanmalı.
- Yeni kafada kablo çekişi/sürtünme olmamalı; titreşim motorları kısa darbelerle kayma ve devrilmeye karşı sınanmalı.
- Motor beslemesi, akım ve sıcaklık ölçülmeli. Uyku modu servo PWM'ini kapatır; enerji hattını fiziksel olarak kesmez.
- Güncel uyku saati ve telefon eşitlemesi uyumlu kaynak derlemelerini gerektirir. Saatin doğruluğu telefonla eşitlemeye bağlıdır.
- APK'lar arasında Debug imza uyumsuzluğu olabilir. Kullanıcının verisini koruyacak kalıcı imzalama ve fiziksel kabul tamamlanmadan yeni APK mevcut kurulumun üzerine zorlanmamalıdır.

## Teknik geçmiş

Eski teknik raporlar tanı ve izlenebilirlik için korunur; güncel çalışma sonucu olarak sunulmaz. [Kök neden ve 34 bulgu](RAPOR.md) · [Tarihî denetim raporu](DENETIM.md) · [Geliştirici rehberi](GELISTIRICI_REHBERI.md).

[← Proje ana sayfası](../README.md)

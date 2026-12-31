# Sevimli Robot Mino v0.9.4 (OLED eşitleme ve grafik akışı test sürümü)

> **31.12.2026 — Mekanik, uyku saati ve çift titreşim motoru kaynak yaması:** isteğe bağlı geniş boyun, taban motor yuvaları, MX1508 bağlantısı, uyku/uyanma ve telefon saat eşitlemesi. [Güncelleme ayrıntıları, baskı dosyaları ve testler](belgeler/YAMA_BOYUN_UYKU_TITRESIM.md). Aşağıdaki v0.9.4 APK, QR ve görseller önceki yayımlanmış sürüme aittir.


**📱 [Mino Android uygulamasını indir — v0.9.4 (APK)](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/download/v0.9.4/Mino-Apk-Android-v0.9.4.apk)**

Android 8 ve üzeri · Test sürümü · [Sürüm notları](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.4) · [Tüm sürümler](https://github.com/umit-akin/Sevimli-Robot-Mino/releases)

<a href="https://github.com/umit-akin/Sevimli-Robot-Mino/releases/download/v0.9.4/Mino-Apk-Android-v0.9.4.apk"><img src="belgeler/resimler/mino_android_v0.9.4_qr.png" width="228" alt="Mino Android v0.9.4 APK indirme QR kodu"></a>

Telefonunun kamerasıyla QR kodunu okut veya indirme bağlantısına dokun. [QR kodunu ayrı aç](belgeler/resimler/mino_android_v0.9.4_qr.png). Eski bir Mino kurulumu varsa [Android kurulum ve imzalama açıklamalarını](android/README.md) oku.


**Önemli:** v0.9.4 test APK'sı önceki v0.9.3'ten farklı Android Debug imzasıyla üretildi. Yayımlanmış v0.9.3 APK kurulumunun üzerine kurulamaz; verilerini korumak için eski kurulumu kaldırma. Kalıcı imza anahtarıyla yükseltme desteği henüz hazır değil. Fiziksel robot/telefon kabul testi bekleniyor.

[ESP32-C3 firmware ve kaynak paketleri](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.4) · [v0.9.3 arşiv sürümü](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.3) · [v0.9.3 QR kodu](belgeler/resimler/mino_android_v0.9.3_qr.png)

**Uygulama görselleri — v0.9.4**

Güncel APK'nın Android emülatörü ve sanal robot ile yapılan kabul testinden alınan gerçek ekran görüntüleri. Emülatör internete bağlanamadığı için bazı ekranlarda GitHub kontrol uyarısı görülebilir.

| Sanal Mino | Yaşam ve eğitim | Aksesuarlar | Wi-Fi ekran eşitleme | Dans ve hareket |
| --- | --- | --- | --- | --- |
| [<img src="android/yayin/v0.9.4/gorseller/00_bebek.png" width="150" alt="Sanal Mino">](android/yayin/v0.9.4/gorseller/00_bebek.png) | [<img src="android/yayin/v0.9.4/gorseller/00b_yasam.png" width="150" alt="Yaşam ve eğitim">](android/yayin/v0.9.4/gorseller/00b_yasam.png) | [<img src="android/yayin/v0.9.4/gorseller/01_aksesuar.png" width="150" alt="Aksesuarlar">](android/yayin/v0.9.4/gorseller/01_aksesuar.png) | [<img src="android/yayin/v0.9.4/gorseller/03_wifi.png" width="150" alt="Wi-Fi ekran eşitleme">](android/yayin/v0.9.4/gorseller/03_wifi.png) | [<img src="android/yayin/v0.9.4/gorseller/04_wifi_dans.png" width="150" alt="Dans ve hareket">](android/yayin/v0.9.4/gorseller/04_wifi_dans.png) |

<details>
<summary>Önceki sürümlerin uygulama görselleri</summary>

Önceki test sürümlerine ait örnek ekranlar (v0.9.0 ve v0.9.2); v0.9.4'te arayüz ve özellikler farklılık gösterebilir.

| Sanal Mino (v0.9.0) | Eğitim (v0.9.0) | Aksesuarlar (v0.9.2) | Güncelleme (v0.9.2) |
| --- | --- | --- | --- |
| [<img src="android/yayin/v0.9.0/gorseller/01_sanal_mino.png" width="180" alt="Sanal Mino (v0.9.0)">](android/yayin/v0.9.0/gorseller/01_sanal_mino.png) | [<img src="android/yayin/v0.9.0/gorseller/03_egitim.png" width="180" alt="Eğitim (v0.9.0)">](android/yayin/v0.9.0/gorseller/03_egitim.png) | [<img src="belgeler/resimler/mino-v0.9.2-aksesuar.png" width="180" alt="Aksesuarlar (v0.9.2)">](belgeler/resimler/mino-v0.9.2-aksesuar.png) | [<img src="belgeler/resimler/mino-v0.9.2-guncelleme.png" width="180" alt="Güncelleme (v0.9.2)">](belgeler/resimler/mino-v0.9.2-guncelleme.png) |

</details>

**v0.9.4 — OLED eşitleme ve grafik akışı:** Bluetooth ve Wi-Fi ekran kareleri birbirini engellemez; eksik/bozuk kareler son doğrulanmış görüntüyü bozmaz. Gerçek robot bağlıyken telefon yerel kutlama yüzü yerine gerçek OLED görüntüsünü korur. Yeni Android ve ESP32-C3 kaynakları ve test paketi [Releases](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.4) bölümündedir. [Değişiklikler ve denetimler](belgeler/ESITLEME.md).

**v0.9.3:** Sekiz yaşam evresi, 2.160 etkin saat ve günde en çok 6 saat gelişim, deneyime göre kişilik ve anılar. Android ve robot firmware birlikte güncellenir. [Yaşam döngüsü ve özellikler](belgeler/YASAM_V093.md).

**v0.9.2 Android test yaması:** Android aksesuar kütüphanesi, GitHub sürüm kontrolü, onaylı APK indirme/kurulumu ve Mino sevinç animasyonu. APK derlendi; fiziksel cihaz kabul testi bekleniyor. v0.9.2 döneminde robot firmware’i v0.9.1 düzeyinde değişmeden kalmıştı. [Android açıklaması](android/README.md).

**v0.9.1 test yaması:** doğrulanmış profil verisi, ESP32 çift yuvalı CRC32 kayıt günlüğü, Bluetooth zaman aşımı ve eski yanıt koruması, kısıtlı ağ erişimi. Sanal yaşam ve iki yönlü eşitleme v0.9 özelliklerini korur. Yeni kalıcılık korumaları için APK ve robot firmware birlikte güncellenmelidir. Fiziksel telefon/robot testi bekleniyor. Orijinal mekanik tasarım korunmuştur.

ESP32-C3 Super Mini ile çalışan, Türkçe konuşan, internet gerektirmeyen ve senin sesinle eğitilen masaüstü robotu. 26 yüz ifadesi ve sekiz dansı var; ekranda ders verdiriyor, sınav oluyor, neyi sevdiğini öğreniyor. Başını çeviriyor, eğiyor, dokunmaya tepki veriyor. Kulağı, kolu, kurdelesi mıknatısla takılıp çıkıyor.

![Mino ve aksesuarları](belgeler/resimler/mino_kapak.png)

| Dans | Baş, flex boynun üstünde kayıyor |
|---|---|
| ![Dans hareketi](belgeler/resimler/hareket_dans.gif) | ![Eğilme hareketi](belgeler/resimler/hareket_egilme.gif) |

> **Durum:** bilgisayardaki bütün denetimlerden geçti, **henüz basılmadı ve kurulmadı**. Robotun görselleri 3B modelden, ekran görüntüleri robottaki kodla bilgisayarda çizilmiştir; fotoğraf veya video değildir. İlk iş üç küçük kuponu basıp kendi servonla denemek.

## v0.8.0 ile gelenler

- **Telefondaki Mino gerçek Mino ile aynı anda oynuyor.** Uygulamanın üstündeki baş, robotun kendi ekranını ve başının açısını canlı gösterir ([nasıl](belgeler/ESITLEME.md)).
- **Ekrandan dokunma.** Telefondaki Mino'ya vurunca veya okşayınca gerçek robot tepki verir.
- **Sesli komutlar yazıyla.** Mino'nun ne duyduğu, ne kadar emin olduğu ve ne yanıtladığı uygulamada görünür.
- **Bağlanınca sevinir, çıkınca bekler.** Bağlantı simgesi çıkar, yıldız gözlerle sevinir. Uygulamadan çıkınca uyku efektiyle beklemeye geçer; başına dokununca uygulamasız devam eder.
- **Sanal Mino.** Robotun yokken uygulamayı robotun gerçek yazılımıyla dene.

## v0.7.0 ile gelenler

| Açılış: uyanır, göz kırpar | Kapanış: üzülür, el sallar |
|---|---|
| ![Açılış](belgeler/resimler/acilis.gif) | ![Kapanış](belgeler/resimler/kapanis.gif) |

- **26 yüz ifadesi.** Kızgın, ağlayan, kahkaha atan, sersem, havalı, hayran, korkmuş... Aralarında yumuşak geçiş var ([hepsi](belgeler/YAZILIM.md)).
- **Sekiz dans.** Sallan, robot, disko, vals, halay, horon, yılan ve her seferinde değişen serbest dans. Her birinin kendi melodisi var; Mino okşadığın dansı daha sık yapar.
- **Ders ve sınav.** Mino'ya 3 kez dokun, DERS'i seç: ne söyleyeceğini ekranda yazar, öğrenir, sınav olur ve sonraki derste zayıf olduğu kelimeleri seçer. Bilgisayar gerekmez ([eğitim](belgeler/EGITIM.md)).
- **"Bunu mu dedin?"** Emin olamadığı sesi sorar; onaylarsan ondan da öğrenir.
- **Vedalı kapanış.** 4 saniye dokununca önce kaydeder, sonra vedalaşıp uyur. Tek dokunuşla açılır. Adaptör çekilirse veda oynamaz, çünkü enerji o anda kesilir.
- Eski sürümde öğrettiklerin korunur. Parçalar ve kablolama v0.6.0 ile aynı.

## v0.6.0 ile gelenler

![Aksesuarlar](belgeler/resimler/aksesuarlar.png)

- **Bombeli flex boyun.** Baş ile gövde arasındaki boşluğu siyah, yumuşak bir parça kapatıyor. Başın altı yuvarlatıldı; baş eğilirken flexe değmeden, hep aynı yakınlıkta üstünden geçiyor.
- **Mıknatıslı aksesuarlar.** Kedi kulağı, kurdele, anten, sivri arkalık, dino sırtı, logo rozeti, penguen kanadı ve robot kolu. STL'leri ayrı klasörde: [aksesuarlar](aksesuarlar/README.md).
- **Görünmeyen yuvalar.** Yedi mıknatısın hepsi baş ve gövde kabuğunun içinde. Aksesuar çıkınca dışarıda delik, çıkıntı veya iz kalmıyor; bunu otomatik denetim de ölçüyor.
- **Kapanan açıklık.** Başın altında, yan taraftaki küçük kare delik kapatıldı.
- **Lisans.** Yazılım MIT, çizimler CC BY 4.0.
- **Araştırma.** Mino takılan aksesuarı nasıl tanır? RF'li ve RF'siz yöntemlerin karşılaştırması: [araştırma](belgeler/AKSESUAR_ALGILAMA.md).

## Nereden başlamalı

1. [Malzeme listesi](elektronik/malzemeler.csv): önce servoları al, ölçmeden büyük parça basma.
2. [Montaj](belgeler/MONTAJ.md): ölçü, kupon, baskı ayarları, sırayla kurulum.
3. [Kablolama](belgeler/KABLOLAMA.md): şema, güç kartı, pinler.
4. [Yazılım](belgeler/YAZILIM.md): kurulum, ayarlar, komutlar.
5. [Eğitim](belgeler/EGITIM.md): kendi kelimelerini öğretme.
6. [Aksesuarlar](aksesuarlar/README.md): baskı, mıknatıs yapıştırma, takma.
7. [Test planı](belgeler/TEST_PLANI.md): gerçek robotta doldurulacak kontrol listesi.

Diğerleri: [Bluetooth, Wi-Fi ve telefon](belgeler/AG_VE_ANDROID.md) · [öneriler](belgeler/ONERILER.md) · [değişiklikler](DEGISIKLIKLER.md)

## v0.4.1'de bulunan ve v0.5.0'da çözülen sorunlar

34 bulgunun tamamı [analiz raporunda](belgeler/RAPOR.md), denetimlerin sonuçları [denetim raporunda](belgeler/DENETIM.md).

| Sorun | Neden | Çözüm (v0.5.0) |
|---|---|---|
| SG90 servolar yerine takılamıyordu | Kulak vidası yarıkları 33,4 mm aralıklı çizilmişti; servonun toplam boyu bile 32,2 mm. Servo mili de gövdenin ortasında sanılmıştı, oysa yaklaşık 5,4 mm kaçık | Servo gerçek ölçüleriyle modellendi; bütün parçalar tek ölçü dosyasından besleniyor; önce basılacak kupon var |
| Boyun mekanizmasını gövdeye bağlayan parça yoktu | Parçalar tek tek çizilmiş, yükün nereden geçtiği denetlenmemişti | Taban, dikme, şasi ve servo tablası dört uzun vidayla birleşiyor |
| Bazı vidalara tornavida ulaşmıyordu | Çarpışma testi yalnız bitmiş duruşa bakıyordu; vidalar ve takma yolu testte yoktu | Her vidanın tornavida yolu ve her parçanın takılma yolu otomatik denetleniyor |
| Baş hareketi boşluklu ve titrek olurdu | 7 konik dişlide yaklaşık 7° boşluk birikiyordu, darbe çözünürlüğü yaklaşık 0,9°'ydi, eğilme ekseni başın 45 mm altındaydı | Dişli ve rulmanlar kalktı. Bir servo çeviriyor, biri eğiyor; eksen başın içinde, darbe 14 bit |
| "Servolar kapalı" yazdığı halde yazılım servolara darbe veriyordu | Belge değişmiş, varsayılan derleme ayarı eski kalmıştı | Tek ayar, üç aşama; varsayılanda darbe çıkmadığı test ediliyor |
| Yazılım Windows'ta derlenmiyordu | Taslaktaki `network.h`, büyük-küçük harf ayrımı olmayan Windows'ta ESP32'nin `Network.h` dosyasının yerine geçiyordu. Eski denetimler yalnız Linux'ta çalışıyordu | Dosya yeniden adlandırıldı, dört yapı Windows'ta derlendi |
| Robot sessizliği fark edemeyip hiç dinlemeyebilirdi | Mikrofonun sabit kayması atılmıyordu ve ses eşiği sabitti | Kayma süzgeci ve ortama göre ayarlanan eşik |
| 32 örnekten sonra öğrenme duruyordu | Tam sayı bölmesi küçük farkları sıfıra yuvarlıyordu | Yansız yuvarlama |
| Pil düzeni gereken akımı veremezdi | 1000 mAh pilden yaklaşık 4C çekiliyordu; sigorta ve koruma tanımsızdı | 5 V 3 A adaptör, iki ayrı sigorta, USB ile adaptörü ayıran atlama |

**Bu sorunlar neden fark edilmemişti?** Eski testlerin hepsi geçiyordu, çünkü testler tasarımla aynı yanlış ölçüleri kullanıyordu. Yeni denetimlerde servo modeli yayımlanmış ölçülerle karşılaştırıldı; vidalar, kartlar, hareket ve takma yolu da denetime girdi. Denetimlere bilerek hata yerleştirilip yakaladıkları ayrıca sınandı.

## Klasörler

| Klasör | İçerik |
|---|---|
| `yazilim/MINO_C3` | Arduino taslağı |
| `mekanik/STL` | Basılacak parçalar (baskı yönünde) |
| `mekanik/kaynak` | OpenSCAD kaynakları, bütün ölçüler `olculer.scad` içinde |
| `aksesuarlar/STL` | Mıknatıslı aksesuarlar (baskı yönünde) |
| `elektronik` | Bağlantı, güç bütçesi ve malzeme tabloları |
| `belgeler` | Kılavuzlar ve raporlar |
| `testler`, `araclar` | Otomatik denetimler; STL, görsel, ses ve eğitim araçları |
| `android` | Telefon uygulaması ([kurulum](android/README.md)) |

## Denetimleri kendin çalıştır

```powershell
python testler/run_tests.py
python testler/esitleme/denetim_sinamasi.py
python testler/elektronik_denetim.py
python testler/belge_denetimi.py
python testler/derleme_denetimi.py
python araclar/stl_uret.py --referans gecici/ref
python testler/mekanik_denetim.py gecici/ref
python testler/denetim_sinama.py gecici/ref
```

Gerekenler: Python 3, g++, Node.js (Arduino IDE 2 kuruluysa gerekmez), arduino-cli, OpenSCAD 2021.01; mekanik denetim için `pip install numpy vtk`, ekran resimleri için `pip install pillow`.

## Sınırlar

- Servo klonları farklıdır. İki kulak deliği arasını (27,8 mm) yazan resmî bir çizim bulunamadı; kumpasla ölç.
- Robot serbest konuşmayı anlamaz, öğrettiğin kısa kelimeleri ayırt eder. Gerçek insan sesiyle başarısı henüz ölçülmedi.
- Mino'nun el sallaması ekrandadır; kolların motoru yok.
- Android uygulaması gerçek telefon ve robotla denenmedi; bilgisayarda robotun gerçek yazılımına bağlanarak denetlendi.
- Mıknatısların çekme gücü hesaplandı, ölçülmedi. Önce bir yuva ve bir aksesuarla dene.
- Neodim mıknatıs yutulursa tehlikelidir. Aksesuarları küçük çocuğa verme.

## Lisans

- Yazılım, betikler ve belgeler: [MIT](LICENSE)
- 3B modeller, STL'ler, şema ve görseller: [CC BY 4.0](LISANS-CIZIMLER.md)

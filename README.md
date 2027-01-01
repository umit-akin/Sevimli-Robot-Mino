# Sevimli Robot Mino

**Güncel kaynaklar main dalında.** [Kurulum ve güncelleme rehberi](belgeler/OTA.md) · [Güncelleme duyuruları](#güncelleme-duyuruları)

## Android uygulamasını indir

<!-- MINO:APK:START -->
<!-- MINO:APK-VERSION:v0.9.7 -->
**[Mino Android v0.9.7 — APK indir](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/download/v0.9.7/Mino-Apk-Android-v0.9.7.apk)**

Android 8 ve üzeri · Kalıcı imzalı ön sürüm · [Sürüm notları ve robot .mino dosyaları](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.7) · [Tüm sürümler](https://github.com/umit-akin/Sevimli-Robot-Mino/releases)

> **Kurulum:** İlk kalıcı imzalı sürüm ve OTA uyumlu robot geçişi bir defalıktır. Sonraki aynı imzalı, uyumlu sürümler uygulama üzerinden kullanıcı onayıyla güncellenir. Eski test imzası farklıysa verilerini yedeklemeden uygulamayı kaldırma. [OTA rehberi](belgeler/OTA.md). Fiziksel robot kabulü henüz tamamlanmadı.
<!-- MINO:APK:END -->

**Güncel kurulum için karekod (değişmeyen bağlantı)**

[<img src="belgeler/resimler/mino_guncel_indirme_qr.png" width="200" alt="Güncel Mino indirme sayfası karekodu">](https://github.com/umit-akin/Sevimli-Robot-Mino#android-uygulamas%C4%B1n%C4%B1-indir)

[Karekodu görsel olarak kaydet](belgeler/resimler/mino_guncel_indirme_qr.png).

Bu karekod her zaman ana sayfadaki en son doğrulanmış indirme alanını açar; sürüm değiştiğinde yeniden basılması gerekmez. APK'ya dokunarak Android'in kurulum onayını verin. Uyumlu gerçek robot için aynı sürümün .mino dosyasını uygulamadan onaylayın; ilk USB/OTA geçişi ayrıca gereklidir.


<details>
<summary>Arşiv: v0.9.4 test APK kare kodu</summary>

[<img src="belgeler/resimler/mino_android_v0.9.4_qr.png" width="190" alt="Arşiv test APK QR">](belgeler/resimler/mino_android_v0.9.4_qr.png)

Bu kare kod eski test imzasına aittir. [Arşiv test APK v0.9.4](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/download/v0.9.4/Mino-Apk-Android-v0.9.4.apk).

</details>

---

## Güvenli eşleştirme — v0.9.5 kaynak güncellemesi

Başına 5 saniye basıp bırak → kimlik ve 6 haneli kodu uygulamaya gir. Kod 30 saniyede bir değişir, toplam süre 2 dakikadır. Son eşleşen telefon yetkili kalır; 8 saniye tutma veya KAPAT menüsüyle kapanır. [Kullanım ve güvenlik kılavuzu](belgeler/AG_VE_ANDROID.md). Yeni eşleştirme için robot ve APK birlikte güncellenmelidir. Eski şifresiz Wi-Fi kumandası kapalıdır; robotun ev ağı üzerinden MQTT, GitHub ve AI için dışa dönük TLS bağlantısı korunur.

## Mino nedir?

Mino; ESP32-C3 Super Mini ile çalışan, Türkçe sesli komutlar öğrenen, 3B yazıcıyla üretilebilen sevimli bir masaüstü arkadaş robotudur. Başını hareket ettirir, OLED ekranındaki mimikleriyle tepki verir, dokunmayla etkileşir ve seninle oyun oynayarak zaman içinde gelişir. Temel işlevleri için internet gerekmez.

[<img src="belgeler/resimler/mino_kapak.png" width="700" alt="Mino robotu ve mıknatıslı aksesuarları — 3B tasarım">](belgeler/resimler/mino_kapak.png)

*Robotun 3B tasarım görseli.*

### Gerçek robot neler yapar?

- **Duygular ve hareket:** 26 yüz ifadesi, göz kırpma, sekiz dans, iki SG90 servo ile sağa-sola dönme ve başını eğme.
- **Ses ve dokunma:** Kendi sesinle kısa komutlar öğretebilir, OLED'de ders ve sınav yapabilir, başına dokunarak Mino ile etkileşebilirsin.
- **Yaşam ve kişilik:** Besleme, ilgi, deneyim ve etkin etkileşimle sekiz yaşam evresinde gelişir; öğrenilmiş kelimeleri ve anıları saklar.
- **Kişiselleştirme:** Kedi kulakları, anten, kurdele, dino sırtı ve diğer sökülebilir mıknatıslı aksesuarlar.
- **Yeni kaynak yaması:** İsteğe bağlı geniş boyun, iki 3 V titreşim motoru ve dijital saatli uyku. Yeni mekanik sınırlar ve motor işlevleri, fiziksel kabulden önce etkinleştirilmemelidir.

| Dans | Baş hareketi |
| --- | --- |
| [<img src="belgeler/resimler/hareket_dans.gif" width="300" alt="Mino dans hareketi">](belgeler/resimler/hareket_dans.gif) | [<img src="belgeler/resimler/hareket_egilme.gif" width="300" alt="Mino baş eğme hareketi">](belgeler/resimler/hareket_egilme.gif) |

## Mino Android uygulaması

Mino'yu telefonundan yönetebilir veya gerçek robotun henüz yoksa aynı firmware mantığıyla çalışan **Sanal Mino** ile oynayabilirsin.

| Gerçek Mino | Sanal Mino |
| --- | --- |
| Güncel kaynakta kimliği doğrulanan şifreli Bluetooth ile bağlan. Gerçek robotun OLED ekranını ve baş hareketini canlı izle, dansları başlat, dokunma ve komutlarla etkileş. | Robot olmadan çevrimdışı kullan. Mino'nun yaşamını, eğitimini, oyunlarını ve dijital aksesuarlarını keşfet. Profil telefonda saklanır. |

- Yaşam evresini ve öğrenme ilerlemesini görüntüle.
- Gerçek robotla bağlantı durumunu ve ekranını takip et; uygun bağlantıda profil eşitle.
- Mino'nun aksesuarlarını seç, oyun oynat, sesli etkileşim ve eğitim özelliklerini kullan.
- Kaynak yamasındaki saat eşitlemesi ve saatli uyku için uyumlu robot yazılımı ve uygulama derlemesi gerekir.

| Sanal Mino | Yaşam ve eğitim | Gerçek robot ekranı |
| --- | --- | --- |
| [<img src="android/yayin/v0.9.4/gorseller/00_bebek.png" width="180" alt="Sanal Mino uygulaması">](android/yayin/v0.9.4/gorseller/00_bebek.png) | [<img src="android/yayin/v0.9.4/gorseller/00b_yasam.png" width="180" alt="Yaşam ve eğitim ekranı">](android/yayin/v0.9.4/gorseller/00b_yasam.png) | [<img src="android/yayin/v0.9.4/gorseller/03_wifi.png" width="180" alt="Wi-Fi üzerinden robot ekran eşitlemesi">](android/yayin/v0.9.4/gorseller/03_wifi.png) |

*v0.9.4 test APK'sından, Android emülatöründe alınmış ekran görüntüleri.* [Tüm uygulama ve robot görselleri](belgeler/GORSELLER.md).

## Sistem mimarisi

```mermaid
flowchart TB
  subgraph ROBOT["Gerçek Mino"]
    INPUT["Mikrofon ve dokunma"] --> C3["ESP32-C3 · davranış ve öğrenme"]
    C3 --> HW["OLED / ses / baş hareketi"]
    C3 -.-> HAPTIC["İsteğe bağlı çift titreşim"]
  end
  subgraph PHONE["Android uygulaması"]
    APP["Gerçek robot modu"]
    VIRTUAL["Sanal Mino · çevrimdışı WASM"]
  end
  C3 <-->|"Doğrulanmış BLE"| APP
```

[Donanım, yazılım ve bağlantı mimarisinin ayrıntılı grafikleri](belgeler/MIMARI.md).

## Güncel denetim durumu

| Denetim | Doğrulanan sonuç |
| --- | --- |
| Yazılım davranışı ve OTA | **28/28** test grubu (yerel + GitHub Actions) |
| ESP32-C3 derlemesi | **6/6** OTA profili; en büyük imaj 1.745.330 bayt (%88 slot) |
| Mekanik / CAD | Stok ve geniş boyun, titreşim montajı başarılı |
| Android | APK/WASM derlemesi ve **23/23** emülatör senaryosu |
| BLE / Wi-Fi benzetimi | %99,95 / %100 eşitleme; yaşam protokolü ikisinde %100 |
| Gerçek cihaz kabulü | Henüz tamamlanmadı |

[Güncel denetim özeti](belgeler/GUNCEL_DURUM.md) · [OTA testleri](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/53054106376) · [Ana dal denetimi](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/53054812560)

BLE simülasyonunda önceki v0.9.5 ile aynı iki OLED örneği farkı mevcut; bu bir yeni regresyon değildir. Fiziksel OTA, güç kesintisi ve gerçek telefon/robot kabulü henüz yapılmadı.

> Robot animasyonları 3B modelden üretilmiştir. Gerçek cihazda servo kalibrasyonu, güç, montaj ve titreşim denetimleri tamamlanmadan yeni donanım seçeneklerini açma.

---

## Proje rehberi

### Güncellemeler

| Bağlantı | İçerik |
| --- | --- |
| **[v0.9.6 OTA güncelleme rehberi](belgeler/OTA.md)** | İlk geçiş, ayrı Android ve robot güncellemesi, kullanıcı onayı, kalıcı imza. |
| **[31.12.2026 kaynak yaması](belgeler/YAMA_BOYUN_UYKU_TITRESIM.md)** | Geniş boyun, kapanış hareketi, uyku saati, MX1508 ile çift titreşim ve CAD/test sonuçları. |
| [v0.9.4 yayın paketi](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.4) | Android APK, ESP32-C3 firmware ve sürüm notları. |
| [Değişiklik kaydı](DEGISIKLIKLER.md) | Yapılan düzeltmelerin teknik geçmişi. |

### 3B baskı ve montaj

| Bağlantı | İçerik |
| --- | --- |
| **[Montaj kılavuzu](belgeler/MONTAJ.md)** | Ölçü alma, deneme kuponları, baskı ayarları ve adım adım montaj. |
| [Mekanik tasarım](mekanik/README.md) · [Standart STL dosyaları](mekanik/STL) | Robot gövdesi, kafa, boyun ve OpenSCAD kaynakları. |
| [Geniş boyun STL dosyaları](mekanik/STL_genis_boyun) · [Titreşim yuvaları STL](mekanik/STL_titresim) | İsteğe bağlı yeni parçalar (yama kılavuzuyla birlikte). |
| [Aksesuar baskıları](aksesuarlar/README.md) | Mıknatıslar, aksesuar seçimi ve STL listesi. |

### Parça tedariki ve elektronik

| Bağlantı | İçerik |
| --- | --- |
| **[Malzeme listesi (CSV)](elektronik/malzemeler.csv)** | Elektronik, mekanik parçalar, vida, kablo ve alışveriş özellikleri/adetleri. |
| [Çift titreşim motoru parça listesi (CSV)](elektronik/titresim_mx1508.csv) | MX1508, iki coin motor ve isteğe bağlı montaj/besleme elemanları. |
| [Kablolama kılavuzu](belgeler/KABLOLAMA.md) · [Bağlantı listesi (CSV)](elektronik/baglanti.csv) · [Güç bütçesi (CSV)](elektronik/guc_butcesi.csv) | ESP32 pinleri, kablolar, soketler, güç kartı ve akım hesabı. |

İlk alışverişte 180° SG90 servo seç; büyük parçaları basmadan önce gerçek servo ölçülerini ve kuponları kontrol et.

### Görseller ve özellikler

| Bağlantı | İçerik |
| --- | --- |
| **[Robot ve uygulama galerisi](belgeler/GORSELLER.md)** | 3B tasarım, montaj çizimleri, yüz ifadeleri, hareket animasyonları ve uygulama ekran görüntüleri. |
| [Yaşam evreleri ve kişilik](belgeler/YASAM_V093.md) | Sekiz yaşam evresi, gelişim, deneyim ve anılar. |
| [Ekran ve hareket eşitlemesi](belgeler/ESITLEME.md) | Telefon ile gerçek robotun canlı grafik ve davranış akışı. |
| [Aksesuar algılama araştırması](belgeler/AKSESUAR_ALGILAMA.md) | Aksesuar tanıma yöntemlerinin karşılaştırması. |

### Kullanım kılavuzları

| Bağlantı | İçerik |
| --- | --- |
| **[Android uygulama kılavuzu](android/README.md)** | APK kurulumu, bağlantı, uygulama kullanımı ve imzalama uyarıları. |
| [Robot yazılımı ve komutlar](belgeler/YAZILIM.md) | Arduino IDE kurulumu, ayarlar, servo güvenliği ve robot komutları. |
| [Mino'ya kelime öğretme](belgeler/EGITIM.md) | Ders, sınav, kişisel komutlar ve öğrenme. |
| [Güvenli eşleştirme ve telefon](belgeler/AG_VE_ANDROID.md) | Fiziksel onay, kod, robot kimliği, yeniden bağlantı ve güvenlik. |

### Testler ve geliştirici belgeleri

| Bağlantı | İçerik |
| --- | --- |
| [Gerçek robot test planı](belgeler/TEST_PLANI.md) | Fiziksel kurulum ve kabul kontrol listesi. |
| **[Güncel denetim ve analiz sonuçları](belgeler/GUNCEL_DURUM.md)** | Ana dalın doğrulanmış derlemeleri, mekanik ve elektronik analizleri, fiziksel kabul sınırları. |
| [Sistem mimarisi](belgeler/MIMARI.md) · [Geliştirici rehberi](belgeler/GELISTIRICI_REHBERI.md) | Mimari grafikler, kaynak klasörleri, test komutları ve geçmişteki 34 bulgunun tamamı. |
| [Öneriler](belgeler/ONERILER.md) | Gelecekteki geliştirmeler. |

**Lisans:** Yazılım, betikler ve belgeler [MIT](LICENSE); 3B modeller, STL'ler, şema ve görseller [CC BY 4.0](LISANS-CIZIMLER.md).

## v0.9.5 — Bağlantı ve güvenli güncelleme

| Konu | Kılavuz |
| --- | --- |
| Bluetooth | [Fiziksel kod, kimlik, tek yetkili telefon ve oturum grafiği](belgeler/BAGLANTI_V095.md#1-bluetooth--fiziksel-onay) |
| Wi-Fi | [Ev ağı, TLS, Home Assistant MQTT, GitHub sürüm denetimi ve AI grafiği](belgeler/BAGLANTI_V095.md#2-wi-fi--dışa-dönük-servisler) |
| Güncelleme | [APK imzası, sürüm kontrolü ve güvenli firmware yükleme sınırı](belgeler/BAGLANTI_V095.md#3-yayın-ve-güncelleme) |
| Denetim | [Güvenlik ve gerçek cihaz kabul planı](belgeler/AG_VE_ANDROID.md) |

---

## Güncelleme duyuruları

Yeni duyurular burada, sayfanın sonunda en son eklenen kayıt üstte olacak şekilde tutulur. Kaynak güncellemesi ile indirilebilir imzalı yayın ayrı belirtilir; test yapısı yayımlanmış sürüm olarak duyurulmaz. [Tam değişiklik kaydı](DEGISIKLIKLER.md) · [GitHub Releases](https://github.com/umit-akin/Sevimli-Robot-Mino/releases)

<!-- MINO:DUYURU:START -->
<!-- MINO:RELEASE:v0.9.7 -->
### 01.01.2027 — Mino v0.9.7: imzalı güncelleme yayımlandı

**[APK ve robot güncellemeleri](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.7)** · Ön sürüm (gerçek cihaz kabulü bekleniyor).

- İlk kurulum v0.9.6, ilk güvenlik güncellemesi v0.9.7: önceki tam imzalı yayın, artan sürüm ve kalıcı imza eşleşmesi zorunlu.
- Taslak yayın varlıkları test edilen APK ve altı .mino ile ad, boyut, SHA-256 ve yükleme durumu açısından eşleşmeden yayın görünür olmaz.
- Robot yeni OTA imajını başlatmadan önce kalıcı açılış niyetini doğrular; açılış sağlık denetimi bitene kadar hareket ve bağlantı kapalıdır. Başarısız denetimde hafıza korunarak güvenli durur; bootloader desteği varsa kendi geçerli bölümüne döner.
- Düzeltme: Arduino çekirdeği yeni OTA imajını `setup()` öncesinde kendiliğinden onaylıyordu; `verifyRollbackLater()` eklendi, onay artık açılış sağlık denetiminden sonra verilir ve bootloader geri dönüşü çalışabilir. Masaüstü testi çekirdeğin bu davranışını taklit eder. Fiziksel robotta doğrulanmadı.
- Düzeltme: NVS açılamazsa robot v0.9.6 gibi kalıcı kayıt olmadan çalışır. Kurulum hatasıyla durduğunda USB seri `stats`, `restart` ve `reset YES` bakım komutları çalışır.
- Düzeltme: eşleştirme kodu değiştikten sonra eski kod 10 saniye daha geçerli; deneme sınırı aynı. Eşleşmemiş Bluetooth bağlantısı eşleştirme dışında 10 saniyede kesilir. Wi-Fi koptuğunda önce 60 saniye otomatik yeniden bağlanma beklenir. 127 bayttan uzun Bluetooth komutu sessizce atılmak yerine reddedilir. Kullanılmayan OTA ret çizimi kaldırıldı.
- Android OTA son komut öncesi kimliğe bağlı kalıcı durum saklar; bağlantı kaybında yanlış başarı göstermez.
- Sanal Mino taşınabilir profilinin parola korumalı, doğrulanabilir harici dosya yedeği ve onaylı geri yüklemesi. Ağ sırları/ses modeli dışarı aktarılmaz.
- [Güvenlik, yedekleme, kurtarma ve fiziksel kabul](belgeler/GUVENLIK_V097.md).

### 01.01.2027 — v0.9.7 güvenlik ve güvenilirlik güncellemesi (hazırlık)

- v0.9.6 ilk kalıcı imzalı kurulum olarak korunur; v0.9.7 ilk güvenlik güncellemesi olarak aynı anahtarlarla ve yalnız kullanıcı onayıyla çıkar.
- Yayın ön koşulu: önce eksiksiz imzalı v0.9.6, artan sürüm ve önceki imza parmak izleri; APK ve altı profil taslakta yükleme/boyut/SHA-256 doğrulaması tamamlanmadan yayına açılmaz.
- Güncelleme ve profil güvenliği geliştirmeleri test dalında hazırlanıyor; bu duyuru henüz imzalı dağıtım veya fiziksel kabul duyurusu değildir.
- [Güvenlik ve kurtarma rehberi](belgeler/GUVENLIK_V097.md).

<!-- MINO:RELEASE:v0.9.6 -->
### 01.01.2027 — Mino v0.9.6: imzalı güncelleme yayımlandı

**[APK ve robot güncellemeleri](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.6)** · Ön sürüm (gerçek cihaz kabulü bekleniyor).

- Gerçek robot için ayrı, GitHub tabanlı donanım eşleşmeli OTA; imza ve SHA-256 doğrulaması, eski sürümü yazmama.
- OLED menüsünde bir dokunuş HAYIR (3 saniye bekleme), iki dokunuş EVET. Reddetme, bir sonraki fiziksel yeniden başlatmaya kadar sürer.
- Android için kalıcı APK imza parmak izi; robot için sabit P-256 doğrulama anahtarı; yayın iş akışı sırlar eksikse durur.
- Yayın varlıkları yalnız APK ve donanım profiline ait .mino güncelleme dosyaları. Kaynaklar ana dalda tutulur.
- OTA kurulumu sırasında servo, titreşim ve ses durur, gelişim kaydedilir; imzalı cihaz imajı ayrı uygulama bölümünde doğrulanır.
- Ana sayfa sonunda tarihli kaynak/yayın duyuruları; doğrulanmış kalıcı imzalı yayın sonrası sürüm notları ve indirme bağlantıları otomatik güncellenir.
- Değişmeyen güncel indirme karekodu; sadece doğrulanmış kalıcı imzalı APK ve aynı sürüm robot dosyaları ana kurulum alanında gösterilir. Eski test karekodları arşivde tutulur; ilk USB kurulumu aynı yayın etiketiyle yapılır. Yer tutucu imza ayarını kurtaran tek seferlik betik, mevcut güven çıpası veya OTA yayını bulursa anahtar değişikliğini engeller. Yayın iş akışı her önceki OTA yayınının public APK/robot imza parmak izleriyle de eşleşme ister.
- [OTA rehberi](belgeler/OTA.md).

### 01.01.2027 — Kalıcı güncel kurulum karekodu

- Ana indirme alanı sabit karekod üzerinden açılır; yalnız doğrulanmış aynı sürüm APK ve robot dosyaları yayın sonrasında gösterilir. Eski test karekodları arşivde kaldı. Kalıcı imza kurulumu bekleniyor. Yeni yayınlar önceki imzalı OTA yayınlarıyla aynı APK ve robot anahtar parmak izlerini kullanmak zorunda.

### 01.01.2027 — v0.9.6: imzalı OTA altyapısı ana dalda

- Gerçek robot ve Android uygulaması için ayrı güncelleme kontrolü, kullanıcı onayı ve güvenli aktarım.
- Robotun başında veya uygulamada 3 saniyelik tek/çift dokunuş kararı; reddetme kilidi, ilerleme, kurulum ve yeniden uyanış.
- 28/28 yazılım grubu, 23/23 Android senaryosu, 6/6 ESP32 profili; üç bağımsız inceleme; BLE/Wi-Fi simülasyonları geçti.
- İmzalı yayın için bir defalık kalıcı anahtar kurulumu ve robot OTA bölümüne USB geçişi bekleniyor. Sonraki uyumlu güncellemelerde yeniden temiz kurulum gerekmez. Telefon, gerçek robot için internet/Bluetooth köprüsüdür.
- Güncel yayın düzeni: sadece imzalı APK ve donanıma uygun .mino dosyaları; yeni sürüm notları ve doğrulanmış yayın otomatik duyurulacak.

[OTA rehberi](belgeler/OTA.md) · [Test raporları](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/53054106376) · [Ana dal denetimi](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/53054812560)

### 31.12.2026 — v0.9.5: güvenli bağlantı kaynak güncellemesi

Fiziksel eşleştirme, tek yetkili telefon, HMAC ile kimlik doğrulama, ev ağına güvenli bağlantı ve erişim sınırları. [Bağlantı kılavuzu](belgeler/BAGLANTI_V095.md).

### v0.9.4 — önceki test yayını

OLED eşitleme ve grafik akışı. [Arşiv yayın notları](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.4).
<!-- MINO:DUYURU:END -->

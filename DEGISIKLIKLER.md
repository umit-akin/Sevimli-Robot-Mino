# Değişiklikler

## v0.9.7 — Güvenlik ve güvenilirlik
- İlk kurulum v0.9.6, ilk güvenlik güncellemesi v0.9.7: önceki tam imzalı yayın, artan sürüm ve kalıcı imza eşleşmesi zorunlu.
- Taslak yayın varlıkları test edilen APK ve altı .mino ile ad, boyut, SHA-256 ve yükleme durumu açısından eşleşmeden yayın görünür olmaz.
- Robot yeni OTA imajını başlatmadan önce kalıcı açılış niyetini doğrular; açılış sağlık denetimi bitene kadar hareket ve bağlantı kapalıdır. Başarısız denetimde hafıza korunarak güvenli durur; bootloader desteği varsa kendi geçerli bölümüne döner.
- Düzeltme: Arduino çekirdeği yeni OTA imajını `setup()` öncesinde kendiliğinden onaylıyordu; `verifyRollbackLater()` eklendi, onay artık açılış sağlık denetiminden sonra verilir ve bootloader geri dönüşü çalışabilir. Masaüstü testi çekirdeğin bu davranışını taklit eder. Fiziksel robotta doğrulanmadı.
- Düzeltme: NVS açılamazsa robot v0.9.6 gibi kalıcı kayıt olmadan çalışır. Kurulum hatasıyla durduğunda USB seri `stats`, `restart` ve `reset YES` bakım komutları çalışır.
- Düzeltme: eşleştirme kodu değiştikten sonra eski kod 10 saniye daha geçerli; deneme sınırı aynı. Eşleşmemiş Bluetooth bağlantısı eşleştirme dışında 10 saniyede kesilir. Wi-Fi koptuğunda önce 60 saniye otomatik yeniden bağlanma beklenir. 127 bayttan uzun Bluetooth komutu sessizce atılmak yerine reddedilir. Kullanılmayan OTA ret çizimi kaldırıldı.
- Android OTA son komut öncesi kimliğe bağlı kalıcı durum saklar; bağlantı kaybında yanlış başarı göstermez.
- Sanal Mino taşınabilir profilinin parola korumalı, doğrulanabilir harici dosya yedeği ve onaylı geri yüklemesi. Ağ sırları/ses modeli dışarı aktarılmaz.
- [Güvenlik, yedekleme, kurtarma ve fiziksel kabul](belgeler/GUVENLIK_V097.md).

## v0.9.6 — İmzalı OTA güncellemeleri
- Gerçek robot için ayrı, GitHub tabanlı donanım eşleşmeli OTA; imza ve SHA-256 doğrulaması, eski sürümü yazmama.
- OLED menüsünde bir dokunuş HAYIR (3 saniye bekleme), iki dokunuş EVET. Reddetme, bir sonraki fiziksel yeniden başlatmaya kadar sürer.
- Android için kalıcı APK imza parmak izi; robot için sabit P-256 doğrulama anahtarı; yayın iş akışı sırlar eksikse durur.
- Yayın varlıkları yalnız APK ve donanım profiline ait .mino güncelleme dosyaları. Kaynaklar ana dalda tutulur.
- OTA kurulumu sırasında servo, titreşim ve ses durur, gelişim kaydedilir; imzalı cihaz imajı ayrı uygulama bölümünde doğrulanır.
- Ana sayfa sonunda tarihli kaynak/yayın duyuruları; doğrulanmış kalıcı imzalı yayın sonrası sürüm notları ve indirme bağlantıları otomatik güncellenir.
- Değişmeyen güncel indirme karekodu; sadece doğrulanmış kalıcı imzalı APK ve aynı sürüm robot dosyaları ana kurulum alanında gösterilir. Eski test karekodları arşivde tutulur; ilk USB kurulumu aynı yayın etiketiyle yapılır. Yer tutucu imza ayarını kurtaran tek seferlik betik, mevcut güven çıpası veya OTA yayını bulursa anahtar değişikliğini engeller. Yayın iş akışı her önceki OTA yayınının public APK/robot imza parmak izleriyle de eşleşme ister.
- [OTA rehberi](belgeler/OTA.md).

## v0.9.5 — Kimliğe bağlı fiziksel eşleştirme
- 5–8 saniye basıp bırakma, 30 saniyelik rastgele kod, 120 saniyelik pencere; 8 saniye kapanış.
- Tek yetkili telefon, eFuse kimliği, 256 bit anahtar, HMAC-SHA256 karşılıklı doğrulama ve Android Keystore saklama.
- Eski statik PIN ve şifresiz robot HTTP kumandası kapalı; sanal robot, öğrenme, uyku ve OLED eşitlemesi korunur.
- [Kullanım ve güvenlik](belgeler/AG_VE_ANDROID.md). Android versionCode 10; gerçek robot/telefon kabul denemesi gereklidir.

## 31.12.2026 — Boyun, saatli uyku ve çift titreşim kaynak yaması
- Alternatif kafa kabukları, sağ OLED adaptörü ve flex boyun; stok STL ve varsayılan sınırlar korunur.
- Saatli uyku, dokunma ve gerçek bağlantıyla uyanma, telefon yerel saat komutu.
- 10×3 mm 3 V coin motorlar için simetrik taban yuvaları ve MX1508 desenleri; varsayılan kapalı.
- [Montaj, bağlantı, sınırlar ve denetimler](belgeler/YAMA_BOYUN_UYKU_TITRESIM.md).

## v0.9.4 — OLED eşitleme ve grafik akışı (ön sürüm)
- OLED'e gerçekten sunulan son kare ve mimik, çizimden sonra canlı duruma alınır; görüntü zamanlaması fiziksel ekranla uyumlu kalır.
- Bluetooth aktarımı bir kareyi sabit tutup bitirir; kuyruğa birikmek yerine en yeni kareye geçer. Wi-Fi yoklaması Bluetooth'un yarım kalan karesini iptal etmez. MTU değişiminde parçalara baştan başlanır.
- Android paket uzunluğu, parça sayısı, kare kimliği ve sağlama alanlarını sınırlar; yalnız tam ve doğrulanmış görüntüyü gösterir. Olay trafiği duraklayan ekran aktarımının onarımını engellemez.
- Yaşam döngüsü, profil biçimi, motor sınırları, PIN ve mevcut paket biçimleri değiştirilmedi. Gerçek robot ekranı yerel kutlamayla değişmez; zayıf hatta son ekran ve baş açısı korunur.
- OLED animasyon adımı geçen zamana bağlıdır; uzun Türkçe başlık/alt yazı ve bağlantı simgesi için ayrı alan ayrılır. Telefon ekranındaki piksel ölçekleme ve aşırı poz dayanıklılığı iyileştirildi.
- [Eşitleme testleri ve sınırlar](belgeler/ESITLEME.md). Android 0.9.4 (versionCode 9), güncellenmiş WASM ve ESP32-C3 firmware ön sürüm olarak yayımlanmıştır. Önceki v0.9.3 korunmuştur; farklı Android Debug imzası nedeniyle yerinde APK yükseltmesi mümkün değildir. [Yayın notları](belgeler/v0.9.4-YAYIN_NOTLARI.md).

## v0.9.3 — Yaşam döngüsü ve kişilik simülasyonu
- Bebek, Çocuk, Ergen, Genç, Olgun, Usta, Yaşlı, Ölümsüz Arkadaş: farklı yaş davranışları ve deneyim gereksinimleri.
- Son evre için 2.160 etkin saat; günde 6 saat kota, 360 ayrı etkin günün altına normal kullanımda inilmez. Uyku ve boş bekleme yaş kazandırmaz.
- Öğrenme, bakım, oyun, dans, bağ ve anılar kişilik simülasyonunu besler; yaşlılık hiçbir gerçek kaydı silmez.
- Android yaşam göstergesi, deneyim ve hikâyeler; Usta evresinde açık izinle isteğe bağlı yapılandırılmış AI servisi.
- Robot ve sanal firmware güncellemesi: kalıcı yaş ve günlük kota, v1 eski profil göçü ve yeni v2 BLE profil biçimi.
- Önceki aksesuar kütüphanesi ve GitHub güncelleme davranışları korunur.
- Ayrıntılar: [YAŞAM v0.9.3](belgeler/YASAM_V093.md).

## v0.9.2 — Android kaynak test yaması
- Aksesuar kütüphanesi: kedi kulakları, anten, şapka (sanal), kurdele, sivri arkalık/dino sırtı ve renk; cihazda kalıcı seçim.
- Açılış/ön plan ve elle GitHub Releases kontrolü, yeni sürüm uyarısı, test sürümü ve APK varlığı ayrımı.
- Elle indirilen APK için HTTPS/GitHub yönlendirme sınırı, boyut, varsa SHA-256, paket, sürüm ve imza denetimi; Android kurulum onayı.
- İndirme sırasında titreşim, doğrulamada ve kurulumdan sonraki açılışta sevinç dönüşü; gerçek robot profili/firmware değişmez.
- GitHub Actions: yeni kontroller ve isteğe bağlı kalıcı özel imza.

## v0.9.1 — 30.12.2026 (ayrı test yaması)

- UTF-8, tamsayı sınırları, profil ve yerel IP/port doğrulamaları sıkılaştırıldı.
- ESP32 profil, pet ve öğrenme kayıtlarını iki dönüşümlü CRC32 yuvasında tek bir nesil olarak yazar. NVS yazımı doğrulanmadan aktarım başarılı sayılmaz. İlk açılışta eski kayıt biçiminden okuma sürer; eski firmware’e dönüş güncel kayıtları kaybettirebilir.
- Android profil istek kimliği, GATT işlem/kuyruk sınırları, ağ isteği ve yanıt boyutu sınırı, HTTPS erişim anahtarı, yönlendirme yasağı ve yaşam döngüsü korumaları.
- Bozuk kayıt, kesilen yazma, gecikmiş yanıt, düşük MTU ve arka plan dönüşü senaryoları eklendi.
- Sanal OLED’in kutu harfleri yerine gerçek Adafruit GFX klasik bitmap fontu eklendi (BSD lisansı kaynakta ve APK içinde).
- Fiziksel kabul testleri yapılmadı; v0.9.1 henüz GitHub’da yayımlanmadı.

## v0.9.0 — 30.12.2026 (test/ön sürüm)

- Sanal Mino otomatik başlar, deneyim ve ayarları ile ayrı sanal ses modelini cihazda saklar.
- Şifreli BLE profil aktarımı: Evet → telefon-robot, Hayır → robot-telefon; aktarım doğrulaması, iptal ve kopmada sanala dönüş.
- Android ve OLED yükleme animasyonu; başarıdan sonra güvenli eksende uyanış/silkeleme.
- PIN, Wi-Fi parolası, gerçek ses örnekleri ve kalibrasyon aktarılmaz.
- Oyun tahmini 1200 ms kabul beklemesi. Fiziksel telefon ve robot kabul testi henüz yapılmadı.

## v0.8.0 — 29.12.2026

Bilgisayardaki denetimlerden geçti; gerçek robot ve gerçek telefon testi yapılmadı.

**Yeni**
- Robot ile uygulama eşzamanlı: robotun ekran görüntüsü, baş açısı, durumu ve olayları canlı gider ([ESITLEME.md](belgeler/ESITLEME.md)). Neden yüz uygulamada yeniden çizilmiyor: iki ayrı çizim zamanla birbirinden ayrılırdı.
- Android uygulaması baştan yazıldı: üstte yalnız Mino'nun başı, dokunma ve okşama, sesli komutların yazısı, konuşma dökümü, ders sayfası, kendiliğinden yeniden bağlanma.
- Uygulama bağlanınca simge ve sevinme; çıkınca veya kopunca uyku efektiyle bekleme; başına dokununca uygulamasız devam.
- Sanal Mino: uygulamayı robotsuz, robotun gerçek yazılımıyla deneme (`testler/sanal_mino.cpp`, `araclar/sanal_sunucu.py`).
- Eşitlik denetimleri (`testler/esitleme`): tutarlılık, bağlantı, çalışma süresi.

**Değişen**
- Bluetooth'ta canlı yayın özelliği (`2204`), Wi-Fi'de `/live`. Eski v0.3 uygulaması çalışmaya devam eder.
- Android: eski tarama zamanlayıcısının yeni taramayı durdurması ve Android 15'te üst satırın saatle çakışması düzeltildi.

**Uyumluluk**
- Öğretilmiş sesler, profil ve kayıtlar değişmedi. Parçalar ve kablolama v0.6.0 ile aynı.

**Denetimler**
- Yazılım 17/17 grup; dört yapılı ESP32-C3 derlemesi uyarısız; tutarlılık %99,90, bağlantı %99,89, kopma ve çalışma süresi %100 (en zayıf gruplar). Bilerek konan 30 + 14 hatanın hepsi yakalandı.

## v0.7.0 — 29.12.2026

Bilgisayardaki denetimlerden geçti; gerçek donanım testi yapılmadı.

**Yeni**
- Açılış sahnesi: gözler aralanır, etrafa bakar, göz kırpar, merhaba der. Kapanış sahnesi: üzgün yüz, gözyaşı, ekranda sallanan el, veda melodisi. Neden: istenen açılış ve kapanış.
- Vedalı kapanış ("yumuşak kapanış"): 4 saniye dokunma, menü, `off` veya Wi-Fi sayfası. Bilgiler sahneden önce kaydedilir. Neden derin uyku değil: adaptörlü robotta kazanç az, USB ve telefon bağlantısı koparıyor.
- 26 yüz ifadesi (önce 11), aralarında yumuşak geçiş, Türkçe harfli ekran yazıları.
- Sekiz dans, her biri kendi melodisiyle. Mino beğenilen dansı daha sık seçer.
- Ders, sınav, "Bunu mu dedin?" sorusu, son örneği geri alma ve seviye. Neden: öğretmek için bilgisayar ve seri komut gerekiyordu.
- Dokunmayla menü (3 dokunuş).
- Komutlar: `lesson`, `quiz`, `undo`, `ask`, `dance`, `face`, `menu`, `off`, `on`; telefondan `dance1`–`dance8`, `faces`, `off`.

**Değişen**
- Uzun dokunma artık parmak kalkınca uyutur; tutmaya devam edersen kapanır.
- Boyun, ekran çizimi yüzünden kaçan adımları telafi eder. Eski yazılımda baş, müziğin gerisinde kalırdı.
- Ders, dans ve menüden hemen sonra kendiliğinden kıpırdamaz. Neden: baş oynarken mikrofon kapalı, ilk söz kaçıyordu.
- `forget` de `undo` ile geri alınabilir.

**Uyumluluk**
- Öğretilmiş sesler, profil ve evcil hayvan durumu korunur; yeni bilgiler ayrı bir kayıttadır. Boyut değişirse derleme durur.
- 20 baytlık durum metni değişmedi; eski telefon uygulaması çalışır.

**Denetimler**
- Yeni gruplar: yüz, dans, öğrenme ve programın tamamı (sahte kart, sanal saat, 900 rastgele işlem; 24,8 ve 49,7 günlük saat taşmasında da). Denetim sınamasına altı yeni hata eklendi.
- `araclar/yuz_gorsel.py` ekran resimlerini robottaki kodla çizer.

Parçalar, kablolama ve Android uygulaması v0.6.0 ile aynı.

## v0.6.0 — 29.12.2026

Bilgisayardaki denetimlerden geçti; baskı ve gerçek donanım testi yapılmadı.

**Yeni**
- `boyun_flex`: siyah flexten bombeli boyun parçası. Neden: baş ile gövde arasında boşluk ve düz yaka görünüyordu.
- Aksesuarlar (`aksesuarlar/STL`): kedi kulağı, kurdele, anten, sivri arkalık, dino sırtı, logo rozeti, penguen kanadı, robot kolu. 10 x 1 mm neodim mıknatısla tutunur.
- Yedi gizli mıknatıs yuvası: başın iki üst yanı, başın arkasında iki, göğüs ve iki kol yeri. Hepsi kabuğun iç yüzünde; dış yüzey değişmedi.
- [Aksesuar algılama araştırması](belgeler/AKSESUAR_ALGILAMA.md).
- Lisans: yazılım ve belgeler MIT, çizimler CC BY 4.0.

**Değişen parçalar** (v0.5.x baskısı varsa yalnız bunları yeniden bas)
- `bas_on`, `bas_arka`, `bas_arka_izgarasiz`: başın altı, eğilme ekseni çevresinde yuvarlatıldı. Yandaki küçük kare açıklık kapandı.
- `govde_on`: içeride üç mıknatıs yuvası.
- `donen_tabla`: üstteki yaka kalktı, flex boyun oturuyor.
- `tilt_diregi`: 2 mm uzadı; baş 2 mm yükseldi.

**Denetimler**
- Mekanik denetime "aksesuar" bölümü eklendi: flex ile baş arasındaki boşluk, yuvaların dışarıdan görünmemesi, aksesuar çarpışmaları, kolların dönmesi, ağırlık.
- Belge denetimi aksesuar tablosunu ve lisansları da karşılaştırıyor. Denetim sınamasına dört yeni hata eklendi.

Yazılım, Android uygulaması ve kablolama v0.5.1 ile aynı.

## v0.5.1 — 29.12.2026

- GitHub'daki otomatik Android derlemesi düzeltildi. Neden: `sdkmanager` o makinede komut yolunda değildi; hata v0.4.1'den beri vardı ve v0.5.0 yüklenince görüldü.
- Yazılım, parçalar ve elektronik v0.5.0 ile aynı.

## v0.5.0 — 28.12.2026

Bilgisayardaki denetimlerden geçti; baskı ve gerçek donanım testi yapılmadı. Bulunan sorunlar, nedenleri ve çözümleri: [belgeler/RAPOR.md](belgeler/RAPOR.md). Denetim sonuçları: [belgeler/DENETIM.md](belgeler/DENETIM.md).

**Mekanik**
- Konik dişli diferansiyel boyun kaldırıldı; yerine iki SG90 ile doğrudan dönme ve eğme geldi. Neden: eski boyun gerçek SG90'a uymuyordu, dişli boşluğu harekete yakındı.
- Yeni parçalar: şasi, servo tablası, döner tabla, tilt direği, tilt braketi, 3 kupon. Dış görünüş aynı.
- Hoparlör tabana, mikrofon başın tepesine alındı. USB-C deliği doğru yüksekliğe taşındı, güç kablosu deliği eklendi.
- Bütün ölçüler tek dosyada: `mekanik/kaynak/olculer.scad`.

**Yazılım**
- `network.h` → `mino_net.h`. Eski ad Windows'ta ESP32 çekirdeğinin `Network.h` dosyasıyla çakışıyor, derleme bozuluyordu.
- `MINO_V04` seçeneği kalktı, yerine üç aşamalı `MINO_NECK_ARMED` geldi (varsayılan 0: servo kapalı). Varsayılan ekran SH1106 oldu.
- Mikrofon kayma süzgeci, ortama uyan ses eşiği, mikrofonu yeniden deneme, `mic` tanı komutu.
- Öğrenmenin 32 örnekten sonra durması düzeltildi. Ses özelliği iki çerçeveyi tek FFT'de hesaplıyor, sonuç aynı.
- 14 bit servo darbesi, ivme sınırlı ve sıralı hareket, uzun uykuda ekran kapatma, Wi-Fi sayfasında PIN bekletmesi, USB takılı ama seri pencere kapalıyken takılmayan döngü.

**Elektronik**
- Pil, şarj ve yükseltici kart çıktı; 5 V 3 A adaptör, iki sigorta, Schottky diyot ve JP1 atlaması geldi.
- Bağlantı, güç bütçesi ve malzeme tabloları yeniden yazıldı.

**Belgeler ve testler**
- Klasörler tek sürüme indirildi. Eski klasör adları: `MINO_C3` → `yazilim/MINO_C3`, `mechanical` → `mekanik`, `docs` → `belgeler`, `tests` → `testler`, `tools` → `araclar`, `voices` → `sesler`, `examples` → `ornekler`.
- Yeni denetimler: elektronik, mekanik (hareket, takma yolu, tornavida erişimi), belge tutarlılığı, dört profilli gerçek ESP32-C3 derlemesi.

**Uyumluluk**
- Öğretilmiş sesler ve profil korunur; mikrofon süzgeci değiştiği için sesleri yeniden öğretmek daha iyi sonuç verir.
- v0.4.1 baskı parçaları v0.5.0 iç parçalarıyla kullanılamaz.

## v0.4.1 ve öncesi

[GitHub'daki v0.4.1 hali](https://github.com/umit-akin/Sevimli-Robot-Mino/tree/a22f2be) ve oradaki `CHANGELOG.md`.

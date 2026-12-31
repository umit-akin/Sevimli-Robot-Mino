# Mino Android uygulaması v0.9.4 (OLED eşitleme ve grafik akışı test sürümü)

**📱 [Mino Android uygulamasını indir — v0.9.4 (APK)](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/download/v0.9.4/Mino-Apk-Android-v0.9.4.apk)**

Android 8 ve üzeri · Test sürümü · [Sürüm notları](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.4) · [Tüm sürümler](https://github.com/umit-akin/Sevimli-Robot-Mino/releases)

<a href="https://github.com/umit-akin/Sevimli-Robot-Mino/releases/download/v0.9.4/Mino-Apk-Android-v0.9.4.apk"><img src="../belgeler/resimler/mino_android_v0.9.4_qr.png" width="228" alt="Mino Android v0.9.4 APK indirme QR kodu"></a>

Telefonunun kamerasıyla QR kodunu okut veya indirme bağlantısına dokun. [QR kodunu ayrı aç](../belgeler/resimler/mino_android_v0.9.4_qr.png). Eski bir Mino kurulumu varsa aşağıdaki imzalama uyarısını oku.


**Önemli:** v0.9.4 test APK'sı önceki v0.9.3'ten farklı Android Debug imzasıyla üretildi. Yayımlanmış v0.9.3 APK kurulumunun üzerine kurulamaz; verilerini korumak için eski kurulumu kaldırma. Kalıcı imza anahtarıyla yükseltme desteği henüz hazır değil. Fiziksel robot/telefon kabul testi bekleniyor.

[ESP32-C3 firmware ve kaynak paketleri](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.4) · [v0.9.3 arşiv sürümü](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.3) · [v0.9.3 QR kodu](../belgeler/resimler/mino_android_v0.9.3_qr.png)

**Uygulama görselleri — v0.9.4**

Güncel APK'nın Android emülatörü ve sanal robot ile yapılan kabul testinden alınan gerçek ekran görüntüleri. Emülatör internete bağlanamadığı için bazı ekranlarda GitHub kontrol uyarısı görülebilir.

| Sanal Mino | Yaşam ve eğitim | Aksesuarlar | Wi-Fi ekran eşitleme | Dans ve hareket |
| --- | --- | --- | --- | --- |
| [<img src="yayin/v0.9.4/gorseller/00_bebek.png" width="150" alt="Sanal Mino">](yayin/v0.9.4/gorseller/00_bebek.png) | [<img src="yayin/v0.9.4/gorseller/00b_yasam.png" width="150" alt="Yaşam ve eğitim">](yayin/v0.9.4/gorseller/00b_yasam.png) | [<img src="yayin/v0.9.4/gorseller/01_aksesuar.png" width="150" alt="Aksesuarlar">](yayin/v0.9.4/gorseller/01_aksesuar.png) | [<img src="yayin/v0.9.4/gorseller/03_wifi.png" width="150" alt="Wi-Fi ekran eşitleme">](yayin/v0.9.4/gorseller/03_wifi.png) | [<img src="yayin/v0.9.4/gorseller/04_wifi_dans.png" width="150" alt="Dans ve hareket">](yayin/v0.9.4/gorseller/04_wifi_dans.png) |

<details>
<summary>Önceki sürümlerin uygulama görselleri</summary>

Önceki test sürümlerine ait örnek ekranlar (v0.9.0 ve v0.9.2); v0.9.4'te arayüz ve özellikler farklılık gösterebilir.

| Sanal Mino (v0.9.0) | Eğitim (v0.9.0) | Aksesuarlar (v0.9.2) | Güncelleme (v0.9.2) |
| --- | --- | --- | --- |
| [<img src="yayin/v0.9.0/gorseller/01_sanal_mino.png" width="180" alt="Sanal Mino (v0.9.0)">](yayin/v0.9.0/gorseller/01_sanal_mino.png) | [<img src="yayin/v0.9.0/gorseller/03_egitim.png" width="180" alt="Eğitim (v0.9.0)">](yayin/v0.9.0/gorseller/03_egitim.png) | [<img src="../belgeler/resimler/mino-v0.9.2-aksesuar.png" width="180" alt="Aksesuarlar (v0.9.2)">](../belgeler/resimler/mino-v0.9.2-aksesuar.png) | [<img src="../belgeler/resimler/mino-v0.9.2-guncelleme.png" width="180" alt="Güncelleme (v0.9.2)">](../belgeler/resimler/mino-v0.9.2-guncelleme.png) |

</details>

**v0.9.4:** Gerçek robotun eksiksiz OLED karesi önceliklidir; bağlantı zayıfladığında son doğrulanmış kare karartılarak korunur. Yerel APK kutlama animasyonu fiziksel robotun yüzünü değiştirmez. Güncel firmware ile birlikte kullanılması önerilir. [Eşitleme denetimleri](../belgeler/ESITLEME.md).

## v0.9.6
Uygulama ve bağlı robot için ayrı imzalı güncelleme denetimi: [OTA rehberi](../belgeler/OTA.md).

Mino'nun başı telefonda: robotun ekranını, hareketini ve duyduğu sesli komutları canlı gösterir; ekrandaki Mino'ya yaptığın dokunuşlar robota geçer. Nasıl eşitlendiği: [ESITLEME.md](../belgeler/ESITLEME.md).

**v0.9.3 yaşam döngüsü:** robot firmware’i en az v0.9.3 olmalıdır; ekran yaması için v0.9.4 önerilir. Eski v1 profil biçimi okunur, yeni yaş ve günlük kota için v2 profil ve uygun BLE MTU gerekir. v0.8 yalnızca önceki canlı kontrolü sunabilir. Eski v0.3 APK bu kaynak paketinde yoktur. [Yaşam döngüsü](../belgeler/YASAM_V093.md).

> Gerçek telefon ve gerçek robotla henüz denenmedi. Robotun gerçek yazılımı ile uygulamanın gerçek kodu bilgisayarda karşılıklı denendi.


## v0.9.0 — otomatik sanal yaşam ve profil eşitleme

Sanal Mino ilk açılışta kendiliğinden başlar. Bakım, oyun, eğitim kayıtları ve ayarlar telefonda kalıcı saklanır. Eski sürümlerdeki sabit PIN yöntemi v0.9.5'te fiziksel eşleştirmeyle değiştirilmiştir. Evet sanal profili robota yazar, Hayır robot profilini telefona alır, Vazgeç sanala döner. İki yönlü kalıcı profil için v0.9.0 firmware gerekir; v0.8 canlı kontrolü destekler, profil aktarımı yapamaz. Yükleme sırasında iki ekranda animasyon, doğrulanınca uyanış/silkeleme. V0.3 APK arşivden çıkarılmıştır. PIN, ağ bilgileri ve robotun gerçek ses örnekleri aktarılmaz.

## v0.9.2 — Aksesuarlar ve GitHub güncellemesi

- **Aksesuar** sekmesinde kedi kulakları, antenler, sanal şapka, kurdele, sivri arkalık ve dino sırtı seçilebilir. Renk de değişir. Çizimler mevcut başın dönüş/eğimine bağlıdır; seçimler cihazda kaydedilir. Kulak/anten/kurdele aynı yuvaları paylaştığı için aynı anda seçilmez. Şapka için fiziksel STL veya algılama eklenmemiştir. Otomatik mıknatıs algılaması mevcut değildir.
- **Ayarlar → Uygulama güncellemesi → Kontrol et.** Android uygulaması her açılışta ve ön plana dönüşte GitHub'daki son 10 yayımlanmış sürümü kontrol eder. Sayısal `vX.Y.Z` (veya `X.Y.Z`) etiketleri karşılaştırılır; taslaklar atlanır, ön sürümler test etiketiyle gösterilir. Android gerçek yüklü paket sürümünü okur; JavaScript önizleme sabiti Android yayın sürümünü belirlemez. Sürüm notları gösterilir. Ağ yoksa uygulama ve Sanal Mino çalışmaya devam eder.
- Yeni sürüm bulunduğunda üstte uyarı çıkar. **Güncelle** düğmesi ile yalnız doğrulanabilir Android APK indirilir; Mino heyecanla titrer ve paketin doğrulanması üzerine kendi etrafında döner. **Kurulumu aç** ile Android'in kendi onay ekranı açılır. Kurulumun tamamlanması ancak yeni uygulama sürümü açıldığında kutlanır. Ayarlarda animasyon azaltma tercihi etkinse hareket uygulanmaz.
- APK boyutu, varsa GitHub SHA-256 özeti, paket adı, sürüm etiketi, daha büyük Android versionCode ve mevcut imza karşılaştırılır. HTTPS ve GitHub varlık sunucuları ile sınırlı. Dosya geçici uygulama önbelleğine iner. Kullanıcı onayı olmadan APK kurulmaz. Robot firmware'i ve BLE profil biçimi değiştirilmez.
- GitHub'da `umit-akin/Sevimli-Robot-Mino` deposundaki Releases bölümüne örneğin `v0.9.4` etiketiyle yayımla. `versionName '0.9.4'` ve önceki sürümden büyük versionCode kullan (`0.9.4 = 9`). Sürümün Assets bölümüne `Mino-Apk-Android-v0.9.4.apk` dosyasını ekle. Firmware `.bin` veya kaynak ZIP otomatik kurulmaz. APK yoksa uygulama yeni sürümü bildirir, sürüm sayfasını açma seçeneği verir.

### İmzalama — yerinde güncelleme için zorunlu

Tüm dağıtılan APK'ları aynı imza anahtarıyla imzala. Eski Mino'nun imza anahtarı yoksa yeni APK, Android tarafından eski APK'nın üstüne kurulamaz. Mevcut test APK'sından özel anahtar çıkarılamaz. Veriyi yedeklemeden eski kurulumu kaldırma.

Yerel Gradle için `MINO_KEYSTORE` (mutlak yol), `MINO_STORE_PASSWORD`, `MINO_KEY_ALIAS`, `MINO_KEY_PASSWORD` ortam değişkenlerini güvenli olarak ayarla. GitHub Actions için repository secrets'da `MINO_KEYSTORE_BASE64`, `MINO_STORE_PASSWORD`, `MINO_KEY_ALIAS`, `MINO_KEY_PASSWORD` kullan. Kalıcı imza verilmezse workflow yalnızca test amaçlı debug imzası üretir. Anahtarı veya şifreleri GitHub dosyalarına, Drive'a veya rapora koyma.

## İlk bağlantı ve yeniden eşleştirme (v0.9.5 kaynak)

Robot ve APK birlikte v0.9.5 olmalıdır. [Güvenli eşleştirme kılavuzu](../belgeler/AG_VE_ANDROID.md).

1. Mino'nun başına 5 saniye basıp bırak. Ekranda kimlik, 6 haneli kod ve süre görünür.
2. Ayarlar → Bağlantı'da kimliği ve güncel kodu gir, **Eşleştir / kodu yenile** seç.
3. Android sorarsa aynı kodu sistem penceresine gir; 30 saniyede bir yeni kod oluşur. Toplam süre 2 dakika.
4. Son eşleşen telefon kalıcı olarak yetkilidir; başka telefonla başarılı fiziksel eşleşme eskisini iptal eder.
5. Bir sonraki bağlantıda **Kayıtlı Mino’ya bağlan**; geçici kod saklanmaz. Eski Wi-Fi/HTTP kumandası kapalı; robotun ev ağı güvenli Bluetooth üzerinden kaydedilebilir. [Wi-Fi servisleri](../belgeler/BAGLANTI_V095.md).

## Sayfalar

| Sayfa | İçerik |
|---|---|
| Mino | Tokluk, bağ, enerji; besle, sev, aferin, uyut; sekiz dans; tahmin oyunu; kapat |
| Konuşma | Sesli komutların, yanıtların ve olayların dökümü; bütün komutların düğmesi |
| Eğitim | Ders, sınav, tek kelime öğretme, kelime başına örnek sayısı |
| Aksesuar | Baş aksesuarları, kurdele, arkalık, renk |
| Ayarlar | GitHub güncellemesi, bağlantı, robot adı, ses, güvenli eşleştirme, hava durumu, yapay zekâ sunucusu |

Öğretme ve ayarlar yalnız doğrulanmış şifreli Bluetooth ile çalışır.

## Yapı

| Dosya | İşlev |
|---|---|
| `assets/mino.js` | Paket çözme, oturum, yeniden bağlanma, dokunuşlar, yazılar. Ekrandan bağımsız; testler aynı dosyayı kullanır |
| `assets/bas.js`, `assets/aksesuar.js` | Baş ve mıknatıslı aksesuar çizimleri |
| `assets/guncelleme.js`, `UpdateDownload.java`, `UpdatePolicy.java`, `UpdateProvider.java` | Sürüm karşılaştırması, güvenli indirme ve Android kurulum köprüsü |
| `assets/app.js`, `index.html` | Ekran |
| `assets/sanal.js` | Sanal Mino. `sanal_mino.js` (WebAssembly) GitHub'da derlenirken eklenir |
| `BleLink.java`, `PairStore.java` | Kimliğe özel Bluetooth, HMAC doğrulama ve Android Keystore ile anahtar saklama |
| `MainActivity.java` | WebView, izinler, ağ, uygulamadan çıkış |

Sayfa yalnız APK'nin içinden açılır; WebView'ın ağ erişimi kapalıdır. Ağ istekleri yalnız HTTPS'e veya yerel IP'ye gider, yönlendirme izlenmez.

## Derleme

JDK 17, Android SDK 35, Gradle 8.9:

```powershell
gradle -p android assembleDebug
```

APK, kalıcı imza ayarlanmadığında deneme anahtarıyla imzalanır. Farklı bilgisayarda derlenen sürüm aynı imza anahtarı kullanılmadıkça eskisinin üzerine kurulamaz.

## Hava durumu ve yapay zekâ

İkisi de kapalı gelir; Ayarlar'dan izin ver ve kaydet. Hava için [Open-Meteo](https://open-meteo.com/en/docs) kullanılır, isteği telefon yapar. Yapay zekâ için kendi sunucunun adresini yazarsın; istek `{"message":"..."}`, yanıt `{"reply":"...","action":"happy"}`. Robota yalnız izinli kısa tepki gider. Erişim anahtarı saklanmaz.

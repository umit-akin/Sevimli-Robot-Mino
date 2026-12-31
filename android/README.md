# Mino Android uygulaması v0.9.3 (yaşam döngüsü test sürümü)

**📱 [Mino Android uygulamasını indir — v0.9.3 (APK)](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/download/v0.9.3/Mino-Apk-Android-v0.9.3.apk)**

Android 8 ve üzeri · Test sürümü · [Sürüm notları](https://github.com/umit-akin/Sevimli-Robot-Mino/releases/tag/v0.9.3) · [Tüm sürümler](https://github.com/umit-akin/Sevimli-Robot-Mino/releases)

<a href="https://github.com/umit-akin/Sevimli-Robot-Mino/releases/download/v0.9.3/Mino-Apk-Android-v0.9.3.apk"><img src="../belgeler/resimler/mino_android_v0.9.3_qr.png" width="228" alt="Mino Android v0.9.3 APK indirme QR kodu"></a>

Telefonunun kamerasıyla QR kodunu okut veya indirme bağlantısına dokun. [QR kodunu ayrı aç](../belgeler/resimler/mino_android_v0.9.3_qr.png). Eski bir Mino kurulumu varsa aşağıdaki imzalama uyarısını oku.

**Uygulama görselleri**

Önceki test sürümlerine ait örnek ekranlar (v0.9.0 ve v0.9.2); v0.9.3'te arayüz ve özellikler farklılık gösterebilir.

| Sanal Mino (v0.9.0) | Eğitim (v0.9.0) | Aksesuarlar (v0.9.2) | Güncelleme (v0.9.2) |
| --- | --- | --- | --- |
| [<img src="yayin/v0.9.0/gorseller/01_sanal_mino.png" width="180" alt="Sanal Mino (v0.9.0)">](yayin/v0.9.0/gorseller/01_sanal_mino.png) | [<img src="yayin/v0.9.0/gorseller/03_egitim.png" width="180" alt="Eğitim (v0.9.0)">](yayin/v0.9.0/gorseller/03_egitim.png) | [<img src="../belgeler/resimler/mino-v0.9.2-aksesuar.png" width="180" alt="Aksesuarlar (v0.9.2)">](../belgeler/resimler/mino-v0.9.2-aksesuar.png) | [<img src="../belgeler/resimler/mino-v0.9.2-guncelleme.png" width="180" alt="Güncelleme (v0.9.2)">](../belgeler/resimler/mino-v0.9.2-guncelleme.png) |

**v0.9.3 sonrası kaynak yaması:** Gerçek robotun eksiksiz OLED karesi önceliklidir; bağlantı zayıfladığında son doğrulanmış kare karartılarak korunur. Yerel APK kutlama animasyonu fiziksel robotun yüzünü değiştirmez; güncelleme durumu yazı ve ilerleme göstergesiyle gösterilir. Yukarıdaki v0.9.3 APK eski yayımdır; yama için yeni kaynaklardan WASM ve APK yeniden derlenir. [Eşitleme denetimleri](../belgeler/ESITLEME.md).

Mino'nun başı telefonda: robotun ekranını, hareketini ve duyduğu sesli komutları canlı gösterir; ekrandaki Mino'ya yaptığın dokunuşlar robota geçer. Nasıl eşitlendiği: [ESITLEME.md](../belgeler/ESITLEME.md).

**v0.9.3 yaşam döngüsü:** robot firmware’i de v0.9.3 olmalıdır. Eski v1 profil biçimi okunur, yeni yaş ve günlük kota için v2 profil ve uygun BLE MTU gerekir. v0.8 yalnızca önceki canlı kontrolü sunabilir. Eski v0.3 APK bu kaynak paketinde yoktur. [Yaşam döngüsü](../belgeler/YASAM_V093.md).

> Gerçek telefon ve gerçek robotla henüz denenmedi. Robotun gerçek yazılımı ile uygulamanın gerçek kodu bilgisayarda karşılıklı denendi.


## v0.9.0 — otomatik sanal yaşam ve profil eşitleme

Sanal Mino ilk açılışta kendiliğinden başlar. Bakım, oyun, eğitim kayıtları ve ayarlar telefonda kalıcı saklanır. Ayarlar bölümünde robot PIN'ini girip Bluetooth ile bağlan. Evet sanal profili robota yazar, Hayır robot profilini telefona alır, Vazgeç sanala döner. İki yönlü kalıcı profil için v0.9.0 firmware gerekir; v0.8 canlı kontrolü destekler, profil aktarımı yapamaz. Yükleme sırasında iki ekranda animasyon, doğrulanınca uyanış/silkeleme. V0.3 APK arşivden çıkarılmıştır. PIN, ağ bilgileri ve robotun gerçek ses örnekleri aktarılmaz.

## v0.9.2 — Aksesuarlar ve GitHub güncellemesi

- **Aksesuar** sekmesinde kedi kulakları, antenler, sanal şapka, kurdele, sivri arkalık ve dino sırtı seçilebilir. Renk de değişir. Çizimler mevcut başın dönüş/eğimine bağlıdır; seçimler cihazda kaydedilir. Kulak/anten/kurdele aynı yuvaları paylaştığı için aynı anda seçilmez. Şapka için fiziksel STL veya algılama eklenmemiştir. Otomatik mıknatıs algılaması mevcut değildir.
- **Ayarlar → Uygulama güncellemesi → Kontrol et.** Android uygulaması her açılışta ve ön plana dönüşte GitHub'daki son 10 yayımlanmış sürümü kontrol eder. Sayısal `vX.Y.Z` (veya `X.Y.Z`) etiketleri karşılaştırılır; taslaklar atlanır, ön sürümler test etiketiyle gösterilir. Android gerçek yüklü paket sürümünü okur; JavaScript önizleme sabiti Android yayın sürümünü belirlemez. Sürüm notları gösterilir. Ağ yoksa uygulama ve Sanal Mino çalışmaya devam eder.
- Yeni sürüm bulunduğunda üstte uyarı çıkar. **Güncelle** düğmesi ile yalnız doğrulanabilir Android APK indirilir; Mino heyecanla titrer ve paketin doğrulanması üzerine kendi etrafında döner. **Kurulumu aç** ile Android'in kendi onay ekranı açılır. Kurulumun tamamlanması ancak yeni uygulama sürümü açıldığında kutlanır. Ayarlarda animasyon azaltma tercihi etkinse hareket uygulanmaz.
- APK boyutu, varsa GitHub SHA-256 özeti, paket adı, sürüm etiketi, daha büyük Android versionCode ve mevcut imza karşılaştırılır. HTTPS ve GitHub varlık sunucuları ile sınırlı. Dosya geçici uygulama önbelleğine iner. Kullanıcı onayı olmadan APK kurulmaz. Robot firmware'i ve BLE profil biçimi değiştirilmez.
- GitHub'da `umit-akin/Sevimli-Robot-Mino` deposundaki Releases bölümüne örneğin `v0.9.3` etiketiyle yayımla. `versionName '0.9.3'` ve önceki sürümden büyük versionCode kullan (`0.9.2 = 7`). Sürümün Assets bölümüne `Mino-Apk-Android-v0.9.3.apk` dosyasını ekle. Firmware `.bin` veya kaynak ZIP otomatik kurulmaz. APK yoksa uygulama yeni sürümü bildirir, sürüm sayfasını açma seçeneği verir.

### İmzalama — yerinde güncelleme için zorunlu

Tüm dağıtılan APK'ları aynı imza anahtarıyla imzala. Eski Mino'nun imza anahtarı yoksa yeni APK, Android tarafından eski APK'nın üstüne kurulamaz. Mevcut test APK'sından özel anahtar çıkarılamaz. Veriyi yedeklemeden eski kurulumu kaldırma.

Yerel Gradle için `MINO_KEYSTORE` (mutlak yol), `MINO_STORE_PASSWORD`, `MINO_KEY_ALIAS`, `MINO_KEY_PASSWORD` ortam değişkenlerini güvenli olarak ayarla. GitHub Actions için repository secrets'da `MINO_KEYSTORE_BASE64`, `MINO_STORE_PASSWORD`, `MINO_KEY_ALIAS`, `MINO_KEY_PASSWORD` kullan. Kalıcı imza verilmezse workflow yalnızca test amaçlı debug imzası üretir. Anahtarı veya şifreleri GitHub dosyalarına, Drive'a veya rapora koyma.

## İlk bağlantı

1. Robotta `net_secrets.example.h` dosyasını `net_secrets.h` adıyla kopyala, kendi 6 rakamlı PIN'ini ve AP parolanı yaz, yazılımı yükle. PIN yoksa Bluetooth açılmaz.
2. Telefonda Bluetooth'u aç, Mino'yu aç, Ayarlar bölümünde PIN'i gir, **Bluetooth ile bağlan**. Android 12 ve sonrası "Yakındaki cihazlar", Android 8–11 konum izni ister; konumun okunmaz.
3. Telefon eşleştirme sorarsa aynı PIN'i gir. Eski bir eşleştirme varsa önce Bluetooth ayarlarından "unut".
4. Robotun yoksa Sanal Mino otomatik devreye girer.

PIN yalnız "Bu telefonda hatırla" işaretliyse saklanır ve yedeklere girmez.

## Sayfalar

| Sayfa | İçerik |
|---|---|
| Mino | Tokluk, bağ, enerji; besle, sev, aferin, uyut; sekiz dans; tahmin oyunu; kapat |
| Konuşma | Sesli komutların, yanıtların ve olayların dökümü; bütün komutların düğmesi |
| Eğitim | Ders, sınav, tek kelime öğretme, kelime başına örnek sayısı |
| Aksesuar | Baş aksesuarları, kurdele, arkalık, renk |
| Ayarlar | GitHub güncellemesi, bağlantı, robot adı, ses, ev Wi-Fi'si, hava durumu, yapay zekâ sunucusu |

Öğretme, ayarlar ve Wi-Fi parolası yalnız şifreli Bluetooth ile çalışır.

## Yapı

| Dosya | İşlev |
|---|---|
| `assets/mino.js` | Paket çözme, oturum, yeniden bağlanma, dokunuşlar, yazılar. Ekrandan bağımsız; testler aynı dosyayı kullanır |
| `assets/bas.js`, `assets/aksesuar.js` | Baş ve mıknatıslı aksesuar çizimleri |
| `assets/guncelleme.js`, `UpdateDownload.java`, `UpdatePolicy.java`, `UpdateProvider.java` | Sürüm karşılaştırması, güvenli indirme ve Android kurulum köprüsü |
| `assets/app.js`, `index.html` | Ekran |
| `assets/sanal.js` | Sanal Mino. `sanal_mino.js` (WebAssembly) GitHub'da derlenirken eklenir |
| `BleLink.java` | Bluetooth: arama, eşleştirme, sıralı yazma |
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

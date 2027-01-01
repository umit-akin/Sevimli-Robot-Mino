# Mino v0.9.7 — Güvenlik, güvenilirlik ve kurtarma

Bu sürüm bir güvenlik güncellemesidir; yeni kişilik evresi veya donanım özelliği eklemekten önce kullanıcı verisi ve güvenli güncellemeyi korur. v0.9.6 kalıcı imzalı ilk kurulum, v0.9.7 onu izleyen güncellemedir. Güncel durum: kaynak/test dalı, imzalı yayın ve gerçek cihaz kabulü henüz doğrulanmadı.

## Yayın güvencesi

- APK ve robot firmware sürümleri eşleşir; v0.9.7 Android versionCode 12, firmware 9007.
- Önce v0.9.6 eksiksiz 1 APK ve 6 robot .mino varlığı, aynı iki public imza parmak izi. Geri sürüm veya tekrar yayın yok.
- Yayımlanmamış taslağın 7 varlığı test edilen yerel dosyalarla ad, yükleme durumu, boyut ve SHA-256 bakımından eşleşmeden yayın yapılmaz. İmzalar değişmez; test imzaları kullanıcılara dağıtılmaz.
- CI flash bütçesi en fazla %92 (statik RAM sınırı %60); gerçek çalışma RAM'i ayrıca cihazda gözlenir.
- Kalıcı anahtarlar sahip tarafından şifreli çevrimdışı yedeklenir; gerçek anahtar oluşturulduktan sonra yer tutucu modu tekrar kullanılmaz.

## Robot ve kalıcı hafıza güvenliği

- OTA: yeni imaj tamamlanıp doğrulandıktan sonra açılış niyeti kalıcı belleğe yazılır, geri okunur; ancak bundan sonra yeni bölüm seçilir. Yazma hatası veya iptal yeni bölümün seçilmesini engeller.
- İlk açılışta OTA niyeti, NVS, profil günlüğü, ekran ve etkin mikrofon denetlenir; doğrulama tamamlanmadan motorlar, titreşim, radyo ve normal komutlar başlatılmaz.
- Bootloader geri dönüşü destekliyorsa ve deneme imajı başarısızsa, bootloader kendi geçerli bölümüne dönebilir. Destek yoksa güvenli duruş ve USB servis gerekir; imza kontrolü veya düşürme koruması atlanmaz. NVS açılamıyorsa veya iki kalıcı kayıt da okunamıyorsa yeni boş hafıza ile ilerlemek yerine hizmet durur.
- v0.9.6 eski alıcısında bölüm seçimi ile açılış niyeti yazımı arasındaki dar güç kesintisi aralığı yeni koddan önce gerçekleşir; v0.9.7 bu aralığı sonraki OTA'lar için kapatır. Gerçek ilk geçişte sabit güç ve fiziksel kabul gereklidir.

## Telefon ve kullanıcı profili

- Android'de güncelleme son komutu gönderilmeden önce hedef robot kimliği, donanım profili ve sürüm kalıcı biçimde kaydedilir. Bağlantı kesilirse otomatik tekrar kurmaz ve başarı uydurmaz; aynı robot aynı sürümle geri döndüğünde doğrulanmış boşta/hatasız durumu bekler.
- Sanal Mino taşınabilir kişilik profilini Android belge seçicisiyle isteğe bağlı şifreli dosyaya kaydetme ve kullanıcı onayıyla geri yükleme. PBKDF2-HMAC-SHA256 (210.000 tur), rastgele salt ve AES-256-GCM. Parola en az 12 karakter; dosyayı ve parolayı ayrı güvenli yerlerde saklayın. Bozuk dosya veya yanlış parola mevcut profili değiştirmez.
- Taşınabilir profil tam cihaz yedeği değildir: bağlantı anahtarları, Wi-Fi/AI sırları, gerçek ses örnekleri ve ses modeli dahil değildir. Gerçek cihazın profilini geri yükleme öncesi mevcut yetkili eşitleme adımları kullanılır; fiziksel cihazda otomatik üzerine yazılmaz.

## Fiziksel kabul

[Gerçek robot testi](TEST_PLANI.md) ve [OTA ilk kurulum](OTA.md). Güç, servo, titreşim, ısı, RAM/bağlantı ve 24–72 saat dayanıklılık testi gerçek cihaz gerektirir. Simülasyon fiziksel OTA ve bootloader konfigürasyonunu kanıtlamaz. USB kurtarma yolu korunmalıdır.


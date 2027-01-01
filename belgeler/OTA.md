# Mino v0.9.6 — ayrı ve imzalı internet güncellemeleri

## Güncelleme şekli
- **Android:** açılışta, ön plana dönünce ve Kontrol et düğmesinde GitHub Releases kontrolü. Yalnız Mino'ya ait daha yeni APK; HTTPS + dosya doğrulaması + paket adı + sürüm ve mevcut sertifika eşitliği. APK indirme ve Android paket kurulum onayı ayrı. Kalıcı imza olmadan yayın yapılamaz.
- **Gerçek robot:** v0.9.5’teki fiziksel eşleştirme ve HMAC ile doğrulanmış şifreli BLE bağlantısında robot sürümü, gerçek OTA alanı ve donanım parmak izi okunur. Uygun yeni GitHub .mino dosyası teklif edilir. Uygulama önce indirme için izin ister, dosyayı HTTPS ile alır ve GitHub SHA-256 ile bütünlüğünü doğrular. Kurulum için ayrı uygulama onayı ve robot ekranındaki dokunuş veya eşleşmiş uygulamadaki açık menü onayı gerekir.
- **Robot kararı:** ekranda "Güncelleme Yükle" ve "(1) HAYIR - (2) EVET" yazar. İlk dokunma tek başına karar vermez; 3 saniyelik pencere başlar. İkinci ayrı fiziksel dokunma süre içinde gelirse EVET. Gelmezse HAYIR: üzgün ifade ve bir sonraki fiziksel yeniden başlatmaya kadar yeni OTA teklifi reddedilir. Basılı tutmak çift dokunma değildir; Uygulama da aynı menüyü gösterir; açık HAYIR/EVET düğmeleri veya animasyonlu başa aynı üç saniyelik dokunuş dizisi kullanılabilir. Sıradan Wi-Fi komutları ve sanal robot bu onayı üretemez. Hiç dokunulmazsa teklif 45 saniyede zaman aşımına uğrar; bağlantı kesilirse eski yazılım devam eder.
- **Aktarım:** EVET sonrasında indirme/aktarım ilerlemesi gösterilir. Kayıt önce kaydedilir; motor ve titresim devre dışı, ses ve öğrenme durur. Uygulama paketi küçük, sıralı BLE bloklarıyla gönderir; cihaz her bloğun ofsetini doğrular. Son SHA-256 ve ESP imajı doğrulanır; "Lütfen bekleyiniz / Kurulum / Yeniden başlayacak" gösterilir. Başarılı commit sonrası robot yeniden başlar, uyanma animasyonunu ve mutlu yüzü gösterir. Uygulama yeni robot sürümünü yeniden bağlanınca doğrular. Başarılı commit öncesi iptal/bağlantı kaybı eski uygulama bölümünü değiştirmez.
- **Güven:** cihaz P-256 imzalı sürüm/donanım/boyut/imaj SHA-256 başlığını kendi sabit yayın public key'iyle doğrular; iki menüden birinde onay alınmadan flash silmez. Bilinmeyen veya daha eski sürüm, uyumsuz kalibrasyon/ekran/pin parmak izi, imza veya veri hatası reddedilir. Ayrıca özel Android imza sertifikası korunur. GitHub yayın varlıkları sadece imzalı APK ve .mino dosyalarıdır; GitHub'ın otomatik kaynak arşivleri ayrı. Kaynak kod GitHub ana dalında kalır.
- Veri: geçiş için profili ve fiziksel robotun NVS/kişisel ayarlarını yedekleyin. OTA uygulama bölümüne yazar, NVS'yi silmez; Eşleştirme anahtarı ve Wi-Fi ayarları mevcut NVS içinde korunur. Flash şifrelemesi varsayılan olarak garanti edilmez.

**Bağlantı sınırı:** Bu sürümde OTA indirmesini internet üzerinden Android yapar; doğrulanmış robot bağlantısına BLE üzerinden aktarır. Robot başından veya uygulamadan aynı onay verilir. Telefon olmadan doğrudan GitHub'dan kurulum henüz desteklenmez. Özel derleme sırasında gömülen MQTT/AI/GitHub CA yapılandırmaları taşınmadığı için stok OTA bu özel derlemelerde bilerek kapalıdır; özel imzalı yapı veya USB gerekir.

## Güncel kurulum karekodu
Ana sayfadaki sabit karekod güncel indirme bölümünü açar; sürüm değiştiğinde değişmez. APK ancak kalıcı imzalı yayın doğrulandıktan sonra burada görünür. Robotun uyumlu .mino dosyaları aynı etiketli Releases sayfasındadır. Eski test karekodları arşivdir. Yeni robotun ilk USB kurulumu aşağıdaki adımlarla aynı imzalı yayının Git etiketindeki kaynaktan (ör. v0.9.6) yapılır; main dalı daha yeni, henüz yayımlanmamış değişiklikler içerebilir.

## Bir defa: yayın anahtarlarını oluştur
Kendi bilgisayarında Git, GitHub CLI (gh), Python 3, OpenSSL ve Java keytool kurulu olmalı. GitHub hesabına `gh auth login` ile giriş yap. GitHub deposunun güncel main dalını klonla, depo dizininde:
```bash
bash araclar/imza_kurulum.sh
```
Betik GitHub Actions'a kalıcı APK keystore sırrını, şifresini, alias bilgisini ve ayrı robot P-256 özel anahtarını şifreli Actions secrets olarak yazar. Public keys ve sabit parmak izleri Actions variables olarak yazılır. Mevcut anahtarları değiştirmez. Özel anahtarları GitHub dosyalarına, sohbete veya rapora eklemez. Anahtar klasörünü şifreli çevrimdışı yedekle; anahtar kaybolursa aynı imza ile güncelleme yayınlanamaz. İlk kurulumun ortasında kesilirse yeniden anahtar oluşturma, aynı klasördeki anahtarlarla eksik sırları tamamla.

**Yalnız yanlışlıkla eklenmiş bir APK imza yer tutucusu varsa:** Gerçek bir keystore hiç oluşturulmadıysa, kalıcı imzalı APK hiç dağıtılmadıysa ve yalnız `MINO_KEYSTORE_BASE64` gibi bir yer tutucu tanımlandıysa aşağıdaki komutla aynı ilk kurulum yapılabilir. Betik diğer gerekli imza sırları, doğrulama değişkenleri veya .mino yayını varsa durur; diğer sır adlarını değiştirmez.
```bash
bash araclar/imza_kurulum.sh --replace-placeholder
```
İstendiğinde yalnız bu koşulları doğruladıysan `YER-TUTUCU`, ardından `IMZA` yaz. Anahtar klasörünü şifreli çevrimdışı yedekle. Özel anahtarları veya şifreleri sohbetle paylaşma.

İlk ve sonraki yayın:
```bash
gh workflow run mino-release.yml -R umit-akin/Sevimli-Robot-Mino --ref main -f publish=true
```
Önce sürüm kodunu, sürüm adını ve firmware kodunu tutarlı artır. Workflow altı donanım profili, Android emülatörü, iki taşıyıcı, imza ve paket denetimlerinden geçmeden yayın oluşturmaz. APK sertifikası ya da robot public key değişirse yayın reddedilir. Her imzalı OTA yayını önceki .mino yayınlarının iki public parmak izini de kontrol eder ve aynı parmak izlerini yeni sürüm notlarında saklar; uyumsuz veya okunamayan imza geçmişinde dağıtım durur. Fiziksel donanım kabulü tamamlanıncaya kadar yayın ön sürüm olarak işaretlenir. Test dalı geçici anahtarla derlenebilir ama Releases'e yayınlanamaz.

Her sürümden önce aynı sürüm numarasıyla DEGISIKLIKLER.md dosyasına dolu bir bölüm ve README.md sonundaki tarihli kaynak duyurusu eklenir. Doğrulanan imzalı yayından sonra GitHub Actions, Releases notlarını sürüme özel değişikliklerden üretir ve ana sayfanın altına gerçek yayın duyurusunu otomatik ekler; Android indirme bağlantısını yeniler. Duyuru işi başarısız olursa başarılı yayın işini tekrar çalıştırmak yerine yalnız başarısız duyuru işini yeniden çalıştır. Yayımlanmamış veya test anahtarıyla oluşturulmuş dosyalar indirme bağlantısına alınmaz.

## İlk güvenlik güncellemesi v0.9.7
İlk kalıcı imzalı v0.9.6 yayınını oluştur ve doğrulanmış APK/USB kaynaklarıyla başlangıç kurulumunu yap; v0.9.7 bunun üzerine ilk kullanıcı onaylı güvenlik güncellemesidir. v0.9.7 ve sonraki imzalı yayınlar, eksiksiz v0.9.6 ve daha düşük sürüm geçmişini, aynı kalıcı imza parmak izlerini ve tüm önceki .mino yayın varlıklarını doğrulamak zorundadır. Eksik veya taslak yayın, ön koşulu sağlamaz. Yedi dosya taslağa yüklenip GitHub SHA-256 ve boyutları test edilen yerel dosyalarla eşleştirilmeden görünür yayın olmaz. Başarısız taslak güvenli şekilde incelenir; otomatik olarak ikinci bir yayın oluşturulmaz. [Güvenlik rehberi](GUVENLIK_V097.md).

## Bir defa: gerçek robotu OTA'ya geçir
Eski Huge APP, OTA için ikinci uygulama bölümü içermez. ESP32-C3 Super Mini 4MB için Arduino IDE'de **Minimal SPIFFS** (iki OTA bölümü), USB CDC On Boot Enabled ve doğru OLED/servo ayarları seçilir. Eski fiziksel robotun kişisel net_secrets.h dosyasını sakla; kartın NVS yedeğini ve telefon profilini al. "Erase All Flash Before Sketch Upload" kapalı olmalı. Eski bölüm düzeninden geçişte NVS'nin korunması ayrıca denetlenmeli; USB üzerinden yanlış bölümler yazılırsa yeniden kurulum gerekebilir. OTA bölüm düzenini değiştirme yeteneği OTA'dan beklenmemeli.

Kalıcı imza kurulumunda oluşan **public** robot anahtarı ile:
```bash
python3 araclar/ota_paket.py header ~/.mino-release-keys/mino-ota-public.pem yazilim/MINO_C3/ota_public.h
```
Karekoddan doğrulanmış APK sürümünü belirle ve aynı Git etiketini ayrı çalışma dizininde aç; yukarıdaki public key başlığını o dizinde oluştur. Arduino IDE'den MINO_C3 taslağını, gerçek servo kalibrasyonlarınla USB üzerinden bir kez yükle. Public key yoksa veya ikinci OTA bölümü yoksa uzaktan kurulum kapalıdır. Standart altı donanım profili yayımlanır; özel kalibrasyon varsa o profile özel imzalı bir dosya derlenmeli, stok firmware zorlanmamalı. İlk imzalı Android v0.9.6 eski debug imzalı APK ile aynı sertifikayı taşımayabilir; verileri yedeklemeden eski uygulamayı kaldırma.

## Test kapsamı ve sınırlar
Doğrulanacaklar: fiziksel dokunma menüsü zamanlaması (3 sn, gürültü, uzun basma ve sayaç taşması), yeniden başlatılana kadar ret kilidi, imza/metadata ve imaj doğrulaması, aktarım kesintisi/iptal, bozuk blok, donanım yanlış eşleşmesi, Android GitHub seçimi, BLE/Wi-Fi regresyonu, gerçek ESP32 ve Android derlemesi. Masaüstü OTA alıcı testinde ESP flash ve kripto çağrıları taklit edilir; Python tarafında gerçek OpenSSL P-256 imzası ve bozuk veri testleri kullanılır. Fiziksel robotta ilk USB kurulumu, güç kesintisi, BLE hızı ve gerçek OTA aktarımı ayrıca kabul testine tabi. Başarısız yeni imajdan otomatik bootloader rollback, cihazın bootloader yapılandırmasına bağlıdır; garanti edilmez. USB kurtarma yolu saklanmalıdır.

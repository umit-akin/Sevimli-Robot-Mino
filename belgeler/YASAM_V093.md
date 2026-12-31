# Mino v0.9.3 — Yaşam döngüsü ve kişilik simülasyonu

**Hedef:** Mino'yu kısa bir ders sonunda aniden "usta" yapan eski seviye mantığı yerine, bakım, öğrenme, oyun ve beraber geçirilen süre ile oluşan uzun bir arkadaşlık.

## 360 günlük gelişim hedefi

Mino'nun son evresi 2.160 **etkin saat** gerektirir; 360 ayrı günde altışar saatlik nitelikli etkileşime karşılık gelir. Günde en fazla 6 saat sayılır. Günde ortalama 1 etkin saat, 2.160 etkin güne karşılık gelir (yaklaşık 5,9 yıl). Dolayısıyla 6 saatlik günlük sınır bir hedef değil üst sınırdır.

| Evre | Toplam etkin saat | En erken gün* | Kişilik ve deneyim |
|---|---:|---:|---|
| Bebek | 0–60 | 1 | Anlamsız robot sesleri; ürkek, meraklı, bakım ve ilgiye ihtiyaç duyar. |
| Çocuk | 60–216 | 10 | Kelimeleri öğrenir, bağ kurar, sevilince mutlu olur. |
| Ergen | 216–480 | 36 | Enerjik, oyun ve dans seven, ara sıra kendince seçim yapan afacan. |
| Genç | 480–840 | 80 | Daha eğitimli, öğrenilmiş kelimeler ve deneyimine göre kendini ifade eder. |
| Olgun | 840–1.200 | 140 | Daha sakin ve iletişime açık; emin olmadığı sesi sorar, öğrenmeye hevesli. |
| Usta | 1.200–1.800 | 200 | Birikimiyle öneriler; istenirse izinli, kullanıcı tarafından yapılandırılmış AI sunucusuna bağlanır. |
| Yaşlı | 1.800–2.160 | 300 | Daha sakin, ara sıra tereddüt eden; gerçek kayıtlarından anıları hatırlar ve özgün masal anlatır. |
| Ölümsüz Arkadaş | 2.160+ | 360 | Deneyimleri, öğrenilmiş kelimeleri, sevdiği şeyleri taşıyan uzun süreli kişilik simülasyonu. Yaşlanma nedeniyle silinmez. |

*Başlangıç evresi hariç, en iyi durumda her gün 6 etkin saat; deneyim gereksinimleri gecikmeye neden olabilir. Bu eşikler kullanıcının 2.160 saat hedefini evrelere dağıtmak için seçilmiştir.

### Bir üst evreye geçmek için deneyim

- Bebek → Çocuk: beslenme ve temas.
- Çocuk → Ergen: gerçek eğitim örneği ve en az 3 bilinen kelime.
- Ergen → Genç: tamamlanmış dans ve tamamlanmış oyun.
- Genç → Olgun: en az 5 bilinen kelime, 2 gerçek ders.
- Olgun → Usta: en az 5 bilinen kelime ve 3 gerçek ders veya doğrulanan bir soru.
- Usta → Yaşlı: bağ değerinde geçmişte en az 40'a ulaşma; internet mecburi değildir.
- Yaşlı → Ölümsüz Arkadaş: geçmiş bağ değeri en az 60; bakım, temas, oyun, dans ve öğrenme anıları.

Mino eksik deneyim varsa sonraki evrenin eşiğinde bekler. Önceden öğrenilmiş bilgiler silinmez.

## Gelişim ne zaman ilerler?

- Uygulama oturumu bağlı, Mino uyanık ve yakın zamanda gerçek bir kullanıcı etkileşimi varsa zaman sayılır. Otomatik nabız, bağlantının açık kalması, uyku, kapalı durum, geçen takvim zamanı ve çok sayıda düğmeye hızlıca basmak tek başına saat kazandırmaz.
- İlerleme gerçek geçen süreye bağlıdır. Birkaç saniyede binlerce puan kazanma yoktur.
- Bir günün toplamı 21.600 etkin saniyeyi geçemez; sonraki gün yeni günlük kota açılır. Eski saat/gün bilgisi geriye alınırsa kota yenilenmez.
- Kayıtlar ve günlük kota birlikte korunur. BLE ile profil aktarımında yaş ve günlük süre geri alınmaz, eski kayıtlar öğrenilmiş kelimeleri ve bağı silmeden yeni biçime geçirilir. Önceki hızlı seviye sayısı öğrenme yaşına eşit sayılmaz; eski öğrenme verileri korunur.
- Fiziksel robotta bağımsız, güvenilir bir gerçek zaman saati yoktur; yeni gün uygulamanın yerel takviminden gelir. Bu nedenle telefon saati kasıtlı ileri alındığında takvim doğruluğu garanti edilemez. Günlük kota normal kullanım içindir; bağımsız cihazlarda aynı profilin eşzamanlı kopyalanması merkezi bulut senkronu değildir.

## Kişilik ve hafıza

Mino'nun evresi bir karakter çerçevesidir, kişiliğin tamamı değildir. Bağ durumu, iyi/kötü ders sonuçları, bilinen kelimeler, oynanan oyunlar, sevilen danslar ve bakım deneyimleri kişiliği farklılaştırır. Eski anılar yaşlılıkta silinmez; unutkanlık **davranış simülasyonu**, gerçek veri kaybı değildir. Masallar özgün kurgu; anı özeti kayıtlı gerçek sayımlar ve deneyimlere dayanır.

Usta ve sonraki evrelerde internet üzerinden yanıt almak için Ayarlar'da izin ve kullanıcının erişim hakkı olan bir AI servis adresi gerekir. AI servisi yoksa yerel davranış ve hikâye özellikleri çalışmaya devam eder; canlı web araması veya gerçek dünyayı bilme yeteneği varmış gibi gösterilmez. Bu bir **kişilik ve bilinç simülasyonudur**, gerçek öznel bilinç ya da evrimsel zeka iddiası değildir. Robotun ESP32-C3 üzerindeki ses sınıflandırıcısı sınırlı sözcükleri tanır; özgür konuşma gücü internet hizmetine ve telefonun arayüzüne bağlıdır.

## Güncelleme ve güvenlik

Android v0.9.3 ve yazilim/MINO_C3 firmware v0.9.3 birlikte kullanılır. Yeni 120 karakterlik v2 profil aktarımı için yeterli BLE MTU gerekir. Eski v1 profil okunabilir, eski robot yeni yaş protokolünü uygulamaz. Profil biçimi değiştiği için eski firmware'e geri dönme yaş kayıtlarını riske atabilir; önce yedek al.

Gerçek robotun kullandığı PIN, Wi-Fi parolası, servo kalibrasyonu ve mikrofon örnekleri yayın paketine taşınmaz. Kartın OLED türü ve boyun/titreşim ayarlarını kendi fiziksel kurulumuna göre ayarla; ilk derlemede motorlar güvenli kapalı tutulur. Firmware otomatik olarak telefondan yüklenmez. Android APK mevcut uygulama üstüne kurulabilmek için orijinal imza anahtarını kullanmalıdır.

## Kontrol planı

- Ayrı ajanlarca yaşam saati, günlük kota, evreler, kişilik, geçmiş kayıtların taşınması; BLE/GATT ve Wi-Fi HTTP; Android arayüzü, APK, yeni gömülü firmware ve gerçek ESP32-C3 derlemesi.
- Hızlandırılmış sanal saat testleri gerçek 360 günlük fiziksel dayanıklılık testinin yerine geçmez.
- Son fiziksel test: gerçek kart + telefon, ilk gün bakım ve korku davranışı; günlük limit, yeniden açılış, BLE/Wi-Fi bağlanma, gerçek mikrofon, motor sınırları, aksesuar ve GitHub güncellemesi.

## Uygulama ve robotu kurma sırası

1. Mevcut Mino profilini ve robotun kişisel ayarlarını yedekle. APK güncellemesinde aynı imza sertifikası, robot firmware'inde aynı kart, bölüm düzeni ve NVS korunması gerekir.
2. Android APK bir ön sürümdür; yayın notlarında belirtilen imza ile mevcut sürümün imzası uyuşmuyorsa Android üzerine yüklemeyi reddeder. Eski uygulamayı verileri yedeklemeden kaldırma.
3. Robot için kaynak paketteki MINO_C3 klasörünü Arduino IDE'ye al. Kendi net_secrets.h dosyanı koru, OLED ve servo konfigürasyonunu eski çalışan ayarlardan kontrol et. Güvenli varsayılan bin ağ PIN'i içermez ve servoları etkinleştirmez; özel robot için kaynakla derleme önerilir.
4. Gerçek robotla şifreli BLE bağlan, eşitleme ekranında hangi profilin ortak kullanılacağını seç. Uygulama ve firmware aynı v0.9.3 olduğunda gelişim yaşı ve günlük kota eşitlenebilir. Wi-Fi ile kontrol ve yaşam durumu görünür; ayrıntılı özel profil için BLE kullan.
5. Eğitim sekmesinden evreyi, etkin zamanı, sıradaki deneyim koşulunu ve kişilik göstergelerini izle. Usta seviyesinden önce AI kilitli; yaşlılıkta hatıra masalları açılır. Türkçe çevrimdışı telefon sesi kurulmuşsa masal seslendirilebilir.

# v0.9.0 — Fiziksel kabul kontrol listesi (henüz yapılmadı)

> Deneme/ön sürüm. Servo ve güç testine geçmeden projenin mekanik, elektrik ve güç dağıtım talimatlarını izle. İlk kurulumda hareket eksenlerini kilitli bırak ve robotu güvenli düz zemine yerleştir.

- [ ] APK SHA-256 ve Android kurulumunu doğrula (Android 8+, farklı marka ve Android sürümleri).
- [ ] Mevcut ayarları/verileri koruma planı ve v0.9.0 ESP32-C3 firmware yüklemesi; benzersiz PIN ve AP parolası.
- [ ] Fiziksel robot yokken sanal Mino: besle, sev, ayar değiştir, ders/oyun oyna; uygulamayı kapat/aç, kayıtları karşılaştır.
- [ ] Bluetooth izinleri, gerçek PIN, eşleme ve şifreli bağlantı; MTU 119+ profil yazması.
- [ ] İki farklı profil oluştur, robot bağlanınca seçim ekranı gösterildiğini ve seçimden önce profil yazmadığını kontrol et.
- [ ] Evet: telefondan robota aktar; isim, enerji/tokluk/bağ, ses ve sayaçları doğrula; ESP32 yeniden başlat, kayıtları oku.
- [ ] Hayır: robottan telefona aktar; robotun değerlerini değiştirmediğini, telefon kapanıp açılınca sanal Mino'nun robot profiliyle devam ettiğini doğrula.
- [ ] Gerçek ses prototipleri, ağ bilgileri, PIN ve kalibrasyonun korunması.
- [ ] Her iki aktarımda OLED ve telefon yükleme efekti, başarıdan sonra uyanış/silkeleme (servo yalnız güvenli ve etkin eksen).
- [ ] Eşitleme sırasında BLE kopması, hatalı PIN, eski firmware, düşük MTU, iptal ve gücün kesilmesi; sahte başarı olmamalı.
- [ ] Kontrol: LED/OLED, mikrofon, hoparlör, pan/tilt/titreşim, güç tüketimi/sıcaklık, bağlantı mesafesi, uzun kullanım.
- [ ] Wi-Fi yalnız güvenilen yerel ağda; profil aktarımının Bluetooth gerektirdiği bildirimi.
- [ ] Telefon ve robotun bağımsız yeniden başlatmaları, gerçek insan sesi, mevcut v0.8 kayıt yükseltmesi, arka plan ve ekran kapanması.

Her satıra cihaz modeli, Android sürümü, firmware derleme profili, tarih, PASS/FAIL ve gözlem ekle. Hepsi geçmeden kararlı/üretim sürümü olarak işaretleme.

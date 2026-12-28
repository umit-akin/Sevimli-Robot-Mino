# Gerçek prototip kabul kontrolü
Bu liste henüz fiziksel olarak uygulanmadı. Her adımda güç kapalıyken yeni kablo bağla.

- [ ] 3.3 V hattı, GND ve 5 V hattını multimetreyle ölç. Genişletme kartındaki
  servo VCC hatlarının 5 V/3.3 V seçicisini doğrula; yanlışlıkla 5 V'u GPIO'ya verme.
- [ ] OLED I2C adresi 0x3C veya 0x3D, ekran doğru yön ve mimikler doğru.
- [ ] TTP223 tek/çift/uzun dokunma ve güç açılışından sonra kararlı.
- [ ] Mikrofon: rms raporu sessizlikte düşük, konuşmada yükseliyor; L/R seçimi doğru.
- [ ] Hoparlör kısa test sesi çalıyor, sonra RX geri geliyor; SPK uçlarından hiçbiri GND değil.
- [ ] Her servo ayrı 90° merkez, önce horn sökülmüş. Sonra takarak mekanik sınırları ölç.
- [ ] İki servo aynı anda + amp çalışırken kaynak gerilimi düşmüyor, C3 reset olmuyor.
- [ ] Haptik MOSFET doğru çalışıyor, ısınmıyor; motor anma gerilimi doğru.
  GPIO21 UART boot riski: sürücüyü fiziksel olarak kapalı tutarak boot et.
- [ ] Seri stats: heap/minheap'e bak, uzun testte düşüş/yeniden başlatma yok.
- [ ] 3+ unknown, 3+ komut örneği öğret. Yeniden başlat ve örnek sayısını kontrol et.
- [ ] 10 bağımsız örnek/sınıf ile doğru komut ve red sayılarını tut.
  Bilinmeyen konuşma ve 5 dk normal ortamda yanlış tetikleme sayısını ayrı kaydet.
- [ ] Kişilik ayarı ve bağ puanı save sonrası güç kesilip geri gelince korunuyor.
- [ ] Ses dosyası eklenirse volume 20–35 ile başla, bozulma ve amp sıcaklığını kontrol et.
- [ ] 3B baskı parçalarına önce kuru prova; servo/kablo/kafa hareketinde sürtünme yok.
- [ ] Uzun süreli kullanımda akım, sıcaklık, konuşma/motor kaynaklı yanlış algı kontrolü.
- [ ] M2 delik kuponuyla 1,7 mm kılavuz ve 2,4 mm geçişi kontrol et; plastik
  genleşmesi, yazıcı/filament farkı ve vida türüne göre delik boyutlarını düzelt.
- [ ] 1 mm/temas yüzü boşluğu doğrula; ters yöndeki iki temas arasında toplam 2 mm.
  Zorlayarak takma; 11 montaj STL türünden kafa bağlantısı (head_joiner) 2 adet.
- [ ] Telefonu BLE ile eşleştir; kendi PIN'ini kullan, hatalı PIN/izinsiz komut reddediliyor; boş net_secrets.h ile radyo başlamıyor.
- [ ] İsim, bağ, kişilik ve ses ayarlarını değiştir; yeniden başlatınca korunuyor.
- [ ] Hey MINO ve unknown öğret; 10 yeni örnek ile dene. Ad değişince eski HEY
  örnekleri silindiğini ve yeni adı öğretmeden sesli uyanmadığını doğrula.
- [ ] BLE besle/okşa/oyna, durum okumaları; bağlantıyı kes/bağlan.
- [ ] Wi-Fi STA/AP, BLE açıkken serbest/min heap, ses yakalama ve PWM testi.
- [ ] Çevrim içi izin kapalıyken hava/AI işlemleri yapılmıyor; açıkken telefon
  üzerinden hava verisi ve izinli AI tepkisi. Ağ kesilince yerel işleyiş sürüyor.

- [ ] APK debug imza doğrulanmış olsa da gerçek telefonda kurulum/Android 12+ BLE izinleri, Android 8–11 taraması, MTU 128, eşleşme ve zaman aşımını test et.
- [ ] Önce 1,6–2,4 mm delik ve geçme kuponunu ölç.

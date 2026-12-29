# Gerçek robotta kabul listesi

Bu listenin hiçbir maddesi henüz yapılmadı. Yeni kabloyu yalnız güç kapalıyken bağla. Her bölüm geçmeden sonrakine başlama.

## A. Ölçü ve baskı

- [ ] Servo ölçüleri [MONTAJ.md](MONTAJ.md) tablosundaki kabul aralığında (iki servo için ayrı ayrı).
- [ ] Üç kupon basıldı; servo, boynuz, vida ve plaket uydu.
- [ ] Şasi, servo tablası ve döner tabla vidasız kuru provada zorlanmadan oturdu.

## B. Güç (modüller takılı değilken)

- [ ] Artı ile eksi arasında kısa devre yok; D1 ve C1 yönü doğru.
- [ ] Adaptör takılıyken 5V_SERVO ve 5V_AMP 4,9–5,2 V, 5V_C3 yaklaşık 0,3 V daha düşük.
- [ ] JP1 çıkıkken 5V_C3 hattında gerilim yok.

## C. Masada elektronik (servosuz)

- [ ] C3 yalnız USB ile açılıyor, `help` ve `stats` çalışıyor.
- [ ] OLED net, doğru yönde; gözler ve mimikler doğru.
- [ ] `mic` sol yuvada ses gösteriyor. `rms` sessizlikte düşük, konuşunca eşiği geçiyor.
- [ ] Vantilatör açıkken de birkaç saniye içinde yeniden dinlemeye dönüyor.
- [ ] Tek, çift ve uzun dokunma algılanıyor; baş fişi çıkıkken sahte dokunma yok.
- [ ] Hoparlör temiz çalıyor, sonra dinleme geri geliyor.
- [ ] Üç `unknown`, üç komut örneği öğretildi; yeniden başlatınca sayılar korundu.

## D. Boyun

- [ ] Aşama 0'da servolara güç verilince kendiliğinden hareket yok.
- [ ] Kalibrasyon yapıldı; 25° komutunda ölçülen açı 23–27°.
- [ ] Aşama 1 ve 2'de yön doğru, durdurucuya çarpma ve sürtme yok.
- [ ] Baş elle ±30° ve ±13°'ye getirildiğinde tel gerilmiyor.
- [ ] 100 `cmd dans` sonunda vida gevşemedi, servo elle tutulabilecek sıcaklıkta.
- [ ] Ses ve iki servo birlikte çalışırken `stats` yeniden başlama göstermiyor.

- [ ] Baş ±10° eğilirken flex boyna değmiyor; aralık önden ve arkadan eşit görünüyor.
- [ ] `boyun_flex` dönerken gövdeye sürtmüyor, direğin altından çıkmıyor.

## E. Ses tanıma

- [ ] Her komut için, eğitimde kullanılmayan 10 örnekle doğru, yanlış ve tepkisiz sayıları yazıldı.
- [ ] 5 dakika normal konuşma sırasında yanlış tetiklenme sayısı yazıldı.

## F. Telefon ve ağ (isteğe bağlı)

- [ ] `net_secrets.h` yokken radyo açılmıyor.
- [ ] BLE yanlış PIN'i reddediyor; besle, okşa, oyna çalışıyor; bağlantı kopunca yeniden bağlanıyor.
- [ ] Wi-Fi sayfasında art arda yanlış PIN bekleme süresini uzatıyor.
- [ ] Ayarlar güç kesilip gelince korunuyor.

## G. Kapalı gövde

- [ ] 2 saat açık kaldı; C3 ve sigortalar dokunulabilecek sıcaklıkta, yeniden başlama yok.
- [ ] Dört yapışkan ayak takılı, robot dans ederken devrilmiyor.

## H. Aksesuarlar

- [ ] Mıknatıslar yapıştırıldı, 24 saat bekledi; tırnakla itince yerinden oynamıyor.
- [ ] Işık altında kabuğun dışında mıknatısın yeri belli olmuyor.
- [ ] Her aksesuar çekiliyor (itmiyor) ve `cmd dans` sırasında düşmüyor.
- [ ] Kollar verilen açıda kalıyor, kendiliğinden dönmüyor.
- [ ] Aksesuarlar takılıyken dokunma ve mikrofon çalışıyor.

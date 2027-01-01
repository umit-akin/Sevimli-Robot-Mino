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
- [ ] Tek, çift, üç ve uzun dokunma algılanıyor; baş fişi çıkıkken sahte dokunma yok.
- [ ] Hoparlör temiz çalıyor, sonra dinleme geri geliyor.
- [ ] Üç `unknown`, üç komut örneği öğretildi; yeniden başlatınca sayılar korundu.
- [ ] Açılışta gözler aralanıyor, Mino göz kırpıyor ve merhaba diyor.
- [ ] `face tour`: 26 ifade ekranda düzgün; yazılar okunuyor, Türkçe harfler doğru.
- [ ] 8 saniye dokununca üzgün yüz ve sallanan el görünüyor, melodi kesilmeden bitiyor, ekran kapanıyor; tek dokunuş açıyor.
- [ ] Kapalıyken çekilen akım ölçüldü (beklenen: yalnız C3 ve ekranın bekleme akımı).

## D. Boyun

- [ ] Aşama 0'da servolara güç verilince kendiliğinden hareket yok.
- [ ] Kalibrasyon yapıldı; 25° komutunda ölçülen açı 23–27°.
- [ ] Aşama 1 ve 2'de yön doğru, durdurucuya çarpma ve sürtme yok.
- [ ] Baş elle ±30° ve ±13°'ye getirildiğinde tel gerilmiyor.
- [ ] 100 `cmd dans` sonunda vida gevşemedi, servo elle tutulabilecek sıcaklıkta.
- [ ] Sekiz dansın hepsinde (`dance list`) baş müziğe yetişiyor, müzik kesilmiyor; dokununca dans duruyor.
- [ ] Ses ve iki servo birlikte çalışırken `stats` yeniden başlama göstermiyor.

- [ ] Baş ±10° eğilirken flex boyna değmiyor; aralık önden ve arkadan eşit görünüyor.
- [ ] `boyun_flex` dönerken gövdeye sürtmüyor, direğin altından çıkmıyor.

## E. Ses tanıma

- [ ] Her komut için, eğitimde kullanılmayan 10 örnekle doğru, yanlış ve tepkisiz sayıları yazıldı.
- [ ] 5 dakika normal konuşma sırasında yanlış tetiklenme sayısı yazıldı.

- [ ] Bir ders baştan sona yapıldı; ekrandaki yazılar yetişecek kadar kalıyor, sınav sonucu yazıldı.
- [ ] "Bunu mu dedin?" sorusu günlük kullanımda rahatsız etmiyor; sık geliyorsa `ask off` ile karşılaştırıldı.
- [ ] Beş dersten sonra 10'ar denemelik doğruluk, ilk dersten sonrakinden iyi.

## F. Telefon ve ağ (isteğe bağlı)

- [ ] `net_secrets.h` yokken radyo açılmıyor.
- [ ] BLE yanlış kodu reddediyor; besle, okşa, oyna çalışıyor; bağlantı kopunca yeniden bağlanıyor.
- [ ] Eski yerel Wi-Fi/HTTP kumandası kapalı; Wi-Fi dışa dönük servisler içindir. 5–8 saniye eşleştirme penceresinde yanlış kod ve eski telefon reddediliyor.
- [ ] Ayarlar güç kesilip gelince korunuyor.
- [ ] Uygulama 3 kez kapatılıp açıldı; her seferinde kendisi bağlandı, robotta simge çıktı ve Mino sevindi.
- [ ] Dans ederken telefondaki baş robotla aynı yöne, gözle fark edilmeyecek gecikmeyle dönüyor.
- [ ] Ekrandaki Mino'ya bir, iki, üç dokunuş, okşama ve basılı tutma robotta doğru tepkiyi veriyor.
- [ ] Söylenen her öğretilmiş kelime uygulamada yazıyla göründü.
- [ ] Uygulamadan çıkınca robot 2 saniye içinde uyudu; başına dokununca uygulamasız uyandı.
- [ ] Telefon odadan çıkarılınca (sinyal kopunca) robot uyudu, dönünce uygulama kendisi bağlandı.
- [ ] 1 saat bağlı kaldı: kopma sayısı, telefonun pil harcaması ve `stats` belleği yazıldı.

## G. Kapalı gövde

- [ ] 2 saat açık kaldı; C3 ve sigortalar dokunulabilecek sıcaklıkta, yeniden başlama yok.
- [ ] Dört yapışkan ayak takılı, robot dans ederken devrilmiyor.

## H. Aksesuarlar

- [ ] Mıknatıslar yapıştırıldı, 24 saat bekledi; tırnakla itince yerinden oynamıyor.
- [ ] Işık altında kabuğun dışında mıknatısın yeri belli olmuyor.
- [ ] Her aksesuar çekiliyor (itmiyor) ve `cmd dans` sırasında düşmüyor.
- [ ] Kollar verilen açıda kalıyor, kendiliğinden dönmüyor.
- [ ] Aksesuarlar takılıyken dokunma ve mikrofon çalışıyor.

## I. v0.9.7 OTA güvenlik ve kalıcılık (ayrı test cihazı)

- [ ] Kalıcı imzalı v0.9.6 temiz başlangıç ve USB OTA geçişi; profil/NVS yedeği alınmış, doğru donanım profili.
- [ ] Aynı imzalı v0.9.7 yalnız açık kullanıcı onayıyla; yanlış imza, yanlış donanım, düşük/eski sürüm ve bozuk paket reddediliyor.
- [ ] İndirme, aktarım, aktif olmayan OTA bölümüne yazma, son doğrulama, yeniden başlatma ve yeni açılış kabulü aşamalarında ayrı ayrı bağlantı/güç kesintisi denemesi; yalnız yedekli test kartında. Eski veya yeni sağlam imaj ile güvenli kurtarma doğrulanır; USB kurtarma yolu hazır tutulur.
- [ ] OTA sonrası açılış sağlık kontrolü başarısızsa hareketler güvenli kalır; bootloader rollback varsa bilinen önceki imaj, yoksa güvenli bakım/USB kurtarma doğrulanır.
- [ ] Telefon/robot profilinin etkin saati, günlük kota, öğrenme ve anıları güncelleme, yeniden başlatma ve yedek geri yükleme sonrası doğrulanır.
- [ ] Yanlış/bozuk yedek ve bağlantı kaybında veri değişmez; geri yükleme öncesinde açık kullanıcı onayı vardır.
- [ ] Gerçek Android cihazlarda arka plan, ekran kapanması, izin reddi, bağlantı kopması ve yeniden bağlanma sınanır.
- [ ] 24–72 saat dayanıklılık izlemi; yeniden başlatma, serbest/en düşük RAM, bağlantı kayıpları, güç ve sıcaklık gözlenir. Çift titreşim ve servo yükleri ayrıca fiziksel olarak değerlendirilir.

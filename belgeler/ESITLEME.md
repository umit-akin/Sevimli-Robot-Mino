# Robot ve uygulama nasıl aynı anda oynuyor?

Uygulama Mino'nun yüzünü taklit etmez. Robot, **kendi ekranının görüntüsünü** ve başının o anki açısını yollar; uygulamadaki baş bunları gösterir. Yeni bir ifade eklendiğinde uygulamayı değiştirmek gerekmez.

## Kim ne yapar

| Olay | Robotta | Uygulamada |
|---|---|---|
| Uygulama bağlanır | Bağlantı simgesi çıkar, yıldız gözlerle sevinir, başını sallar | Baş uyanır, robotun yüzünü gösterir |
| Robot kıpırdar, dans eder, konuşur | – | Baş aynı açıda döner, yüz aynı anda değişir |
| Sesli komut verirsin | Yapar | Ne duyduğu yazıyla çıkar: “Merhaba” dedin, %82 benziyor |
| Ekrandaki Mino'ya dokunursun veya okşarsın | Gerçek başına dokunulmuş gibi tepki verir | Tepkisini gösterir |
| Uyut dersin | Uyur, ekranında uyku efekti | Işık kısılır, baş uyur |
| Uygulamadan çıkarsın, telefonun ekranı kapanır | Beklemeye geçer: esner ve uyur | – |
| Bağlantı kopar | 4 saniye bekler, dönmezse beklemeye geçer | Kendisi yeniden bağlanır |
| Beklerken başına dokunursun | Uyanır, uygulamasız yaşamaya devam eder | Tekrar açınca yine bağlanır |

Uzun uykuda ekran 10 dakika sonra kapanır (OLED pikselleri yıpranmasın); dokununca açılır.

## Hat

Bluetooth: `EA2C2204` canlı yayın özelliği (bildirim). Wi-Fi: `POST /live` (`pin`, `e` son olay numarası, `p` son görüntü numarası). İkisi de aynı paketleri taşır ([live.h](../yazilim/MINO_C3/live.h)).

| Paket | İçerik | Ne zaman |
|---|---|---|
| `S` 20 bayt | İfade, baş açısı (yarım derece), uyku/konuşma/dinleme, etkinlik, tokluk, bağ, enerji | Değişince en geç 100 ms, değişmezse saniyede bir |
| `E` 7 bayt | Numaralı olay: duyulan kelime, dokunma, dans, ders | Hemen; son 16 olay saklanır, kaçan yeniden istenir |
| `I` 20 bayt | Kelime örnek sayıları, seviye | Değişince ve 5 saniyede bir |
| `P` | Ekran görüntüsünün sıkıştırılmış parçası | En çok saniyede 10 kare |

Her pakette sağlama baytı var. Tampon dolarsa paket atılmaz, sonraki turda yeniden denenir. Canlı yayın yalnız PIN'i bilen telefona gider.

## Denetimler

Robotun **gerçek yazılımı** sahte bir kartta, uygulamanın **gerçek kodu** onun karşısında çalıştırıldı. Radyo gecikmesi, paket kaybı, dolu tampon ve kopmalar taklit edildi. Karşılaştırılan “gerçek” değerler canlı yayından değil, robotun kendi içinden okundu: açı servoya giden darbeden, yüz ekrana çizilenden, göstergeler robotun kaydından.

Kural: başarı oranı en zayıf grubun oranıdır ve %96'yı geçmelidir. Bundan daha sıkı iki koşul daha var: saniyede yüzlerce kez ölçülen gruplar (görüntü, yüz, açı) en az %99, davranış denemeleri %100 olmalı. Yoksa bağlanınca hiç sevinmeyen bir robot bile %99 alabiliyordu.

| Denetim | Ne ölçer | Sonuç (en zayıf grup) |
|---|---|---|
| 1. Tutarlılık | Robotun ekranı, yüzü, açısı ve durumu uygulamadakiyle aynı mı? Dokunma, okşama, sesli komut, uyku, çıkış, dönüş (Bluetooth ve Wi-Fi) | %99,90. Davranış denemelerinin hepsi tuttu: Bluetooth 148/148, Wi-Fi 142/142 |
| 2a. Hat koşulları | 10 farklı hat: zayıf sinyal, kayıplı Wi-Fi, küçük paket, dolu tampon | %99,89 (4495/4500 ölçüm, 573/573 olay) |
| 2b. Kopma | Rastgele kopmalar; kısa kopma uyutmaz, uzun kopma uyutur, olay kaybolmaz | %100 |
| 2c. Çalışma süresi | 3 x 1,25 saat sanal kullanım; kart 24,8 ve 49,7 gün açık kalmış gibi (saat sayacının taştığı anlar) | %100 (2129/2129 olay) |

Denetimlerin kendisi de sınandı: robotun ve uygulamanın koduna 14 hata tek tek kondu, hepsi yakalandı. Örneğin: bağlanınca sevinmiyor, simge çizilmiyor, baş açısı ters, görüntünün bir satırı bozuk, kopunca uyumuyor, kaçan olaylar istenmiyor.

```powershell
python testler/run_tests.py canli cekirdek esitleme
python testler/esitleme/denetim_sinamasi.py
```

**Bunlar neyi kanıtlamaz?** Gerçek radyonun menzilini, gerçek telefonun Bluetooth davranışını, servo hızını ve gecikmeyi. Bunlar için [TEST_PLANI.md](TEST_PLANI.md) F bölümü gerçek robotla doldurulmalı.

## Robotsuz denemek

Robotun yazılımını bilgisayarda çalıştırıp uygulamayı tarayıcıda açabilirsin (g++ ve Python gerekir):

```powershell
python testler/run_tests.py esitleme
```

Uygulamanın içindeki **Sanal Mino** düğmesi aynı şeyi telefonda yapar. Sesi ve motoru yoktur.

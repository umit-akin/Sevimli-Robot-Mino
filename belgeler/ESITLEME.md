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

31.12.2026 kaynak yamasında uyku animasyonundan sonra düşük kontrastlı, konumu kayan dijital saat görünür; dokununca veya gerçek uygulama bağlantısı yeniden kurulunca uyanır. Telefonun yerel saati eşitlenir. Önceki v0.9.4 APK bu yamayı içermez. [Yama](YAMA_BOYUN_UYKU_TITRESIM.md).

## Hat

Bluetooth: `EA2C2204` canlı yayın özelliği (bildirim). Wi-Fi: `POST /live` (`pin`, `e` son olay numarası, `p` son görüntü numarası). İkisi de aynı paketleri taşır ([live.h](../yazilim/MINO_C3/live.h)).

| Paket | İçerik | Ne zaman |
|---|---|---|
| `S` 20 bayt | İfade, baş açısı (yarım derece), uyku/konuşma/dinleme, etkinlik, tokluk, bağ, enerji | Değişince en geç 100 ms, değişmezse saniyede bir |
| `E` 7 bayt | Numaralı olay: duyulan kelime, dokunma, dans, ders | Hemen; son 16 olay saklanır, kaçan yeniden istenir |
| `I` 20 bayt | Kelime örnek sayıları, seviye | Değişince ve 5 saniyede bir |
| `P` | Ekran görüntüsünün sıkıştırılmış parçası | En çok saniyede 10 yeni kare yakalanır; hat hızına göre daha seyrek gönderilebilir |

S ve E paketleri sağlama baytı, P parçaları tam karenin ortak sağlama baytını taşır. I bilgi paketi mevcut protokolde ayrı bir sağlama baytı taşımaz. Tampon dolduğunda Bluetooth'un devam eden parçası sonraki turda yeniden denenir. Canlı yayın yalnız PIN'i bilen telefona gider.

## v0.9.4 ekran yaması

- **Kare ile mimik birlikte:** gerçek OLED sürücüsünün gerçekten ekrana sunduğu son mimik kaydedilir; çizim hız sınırı nedeniyle atlanan çağrı yeni mimik sayılmaz. Canlı durum ve OLED tamponu çizimden sonra alınır.
- **En yeni tam kare:** robot en çok 10 Hz yakalar. Bluetooth yavaş olduğunda devam eden PackBits karesi değişmez; tamamlanınca doğrudan en yeni kare aktarılır. Wi-Fi yoklaması kendi tam karesini alır, BLE parça imlecini değiştirmez. Bu, birden çok telefon için ayrı kontrol oturumu desteği anlamına gelmez.
- **MTU ve paket kaybı:** paket boyu değişirse donmuş BLE karesi yeni parça sayısıyla baştan başlatılır. Telefon bozuk başlıkları, tutarsız sağlama baytını, tekrarları ve boyut aşımını denetler. Eksik kare ekrana uygulanmaz; devam eden geçerli bir aktarım gereksiz yere kesilmez, duraklayan kare olay trafiğinden bağımsız olarak yeniden istenir.
- **Görsel akış:** gerçek robot bağlıyken APK güncelleme kutlaması robotun yüzünü değiştirmez; zayıf bağlantıda son alınan ekran karartılır, henüz ekran alınmadıysa boş görünür. Servo açısı son doğrulanmış durumda tutulur. OLED ifadeleri geçen zamana göre ilerler, Türkçe kart yazıları bağlantı simgesine taşmaz.
- **Uyumluluk:** paket boyutları/UUID'ler, kalıcı profil, PIN ve servo hareket limitleri değişmedi. Bir tam sıkıştırılmış kare için yaklaşık 1 KB ek sabit RAM kullanılır. Gerçek donanımda gecikme, bellek ve radyo kabul testi yapılmalıdır.

### Kaynak yamasının denetimleri (31.12.2026)

| Denetim | Sonuç |
|---|---|
| Yazılım regresyon grupları (ses dosyası paketleme dışındaki 24 grup) | 24/24 |
| Robot–uygulama tutarlılığı, iki taşıyıcı | En zayıf ölçüm %99,93; başlangıç kodunda %99,90 |
| 10 hat koşulu, kopma/yeniden bağlanma ve 3 × 75 dakika sanal çalışma; yaşam protokolleri | %100 |
| Uzun çalışmada OLED eşitliği | 67.267/67.267 örnek, 2.100/2.100 olay; %100 |
| Kasıtlı hata yakalama | 14/14 |
| OLED/telefon ek testleri | 4.000 sıkıştırma; 5 paket boyu, eşzamanlı yoklama/MTU, eksik ve bozuk kare, kare kimliği taşması; 7/7 arayüz grubu |
| Grafik kontrolü | 26 ifade, zaman adımı/taşma, 7 aksesuar yerleşimi ve aşırı açı denetimi |
| GitHub Actions yazılım, elektronik ve belge | 25/25 yazılım grubu; elektronik ve belge başarılı |
| ESP32-C3 derleme (SH1106 varsayılan, ağ + boyun 1, ağ + boyun 2 + titreşim, SSD1306) | 4/4; flash %52, sabit RAM %32, kaynak uyarısı 0 |
| Android debug APK ve WebAssembly | Derleme ve WASM yaşam testi başarılı; APK'deki 8 eşitleme/grafik dosyası kaynaklarla birebir aynı |
| Mekanik denetim (değişiklik yok) | Başarılı |

Bunlar sahte kart, Node.js ve Canvas tabanlı denetimlerdir; fiziksel ESP32-C3/OLED, gerçek telefon ve servo üzerinde kabul testi yapıldığı anlamına gelmez. [GitHub Actions doğrulama çalışması](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/52919152841) dört işin tamamını başarıyla bitirdi; indirilebilir Android debug test paketi de bu çalışmanın çıktısıdır. Yeniden üretilen WASM motoru kaynak ağacına eklenmiştir. Derleyicinin bildirdiği sabit RAM yüzdesi, çalışırken serbest bellek/radyo testi değildir. Yayımlanmış v0.9.3 APK ve firmware dosyaları değişmediği için bu yamayı içermez; v0.9.4 ön sürümünün ek derleme ve emülatör denetimleri için [yayın notlarına](v0.9.4-YAYIN_NOTLARI.md) bak.

```bash
python testler/run_tests.py yuz canli uygulama cekirdek ekran ekran_arayuz esitleme
python testler/esitleme/denetim_sinamasi.py
# Android'in yeni kaynakla derlenmesi icin (emsdk ve Android SDK gerekli):
bash testler/esitleme/derle_wasm.sh
gradle -p android assembleDebug
```


## Önceki sürümün denetimleri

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


### v0.9.4 yayın denetimi

[Yayın adayının GitHub Actions çalışması](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/52920657248) APK, iki protokol, 4 ESP32-C3 profili ve Android emülatör kabulünü tamamladı. İlk emülatör denemesindeki ölçüm zaman aşımı, aynı APK üzerinde tekrarda görülmedi; ikinci deneme 30/30 geçti. Wi-Fi'den Sanal Mino'ya dönüş, tekrar açılış/aksesuar kalıcılığı ve Release APK açılışı doğrulandı. Gerçek cihaz üzerinde kabul testi hâlâ gereklidir.

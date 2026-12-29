# Araştırma: Mino takılan aksesuarı nasıl anlar?

29.12.2026. **Sonraki geliştirme; bu sürümde yok.** Devre kurulmadı, ölçüm yapılmadı. "Hesap" ve "çıkarım" yazan yerler kaynaktan değil, bu projenin ölçülerinden gelir.

## Kısa cevap

RF (NFC) şart değil. İki ayrı soru var:

- **"Bir şey takıldı mı?"** Mıknatıslar zaten var; arkalarına konacak bir manyetik alan (Hall) algılayıcısı bunu görür. Aksesuara hiçbir şey eklenmez.
- **"Hangisi takıldı?"** En sağlam yol NFC etiketidir. Etiket pilsizdir ve aksesuarın içinde saklanır.

Önerilen sıra: önce donanımsız seçim, sonra Hall algılayıcısı, en son kafanın arkasına NFC.

## Seçenekler

| Yöntem | Ne anlar | Aksesuara eklenen | Mino'ya eklenen | Görünüş bozulur mu | Karar |
|---|---|---|---|---|---|
| Elle seçim (dokunma veya telefon) | Sen ne seçersen | Yok | Yalnız yazılım | Hayır | **1. adım** |
| Hall algılayıcısı, 3 eksenli | Takıldı/çıktı; mıknatıs düzeni farklıysa hangisi olduğu | Yok ya da farklı mıknatıs | Yuva başına küçük bir I2C kart | Hayır | **2. adım** |
| NFC etiketi, 13,56 MHz | Tam kimlik | 1 küçük etiket | Okuyucu kart (yalnız bulunduğu yeri okur) | Hayır | **3. adım**, yalnız kafanın arkası |
| Reed anahtar | Yalnız takıldı/çıktı | Yok | Yuva başına 1 bacak | Hayır | Boş bacak yok, elendi |
| Direnç ve temas pimi | Kimlik | Direnç ve iki temas | Dışarıdan görünen temaslar | **Evet** | Elendi |

## Bu projeye özel kısıtlar

- **Boş bacak yok.** Kullanılmayan GPIO2, 8 ve 9 açılış bacaklarıdır. Algılayıcı, kafaya zaten giden I2C hattına (SDA GPIO4, SCL GPIO5, 3,3 V, GND) bağlanmalı. Boyundan yeni tel geçmez.
- **Dış yüzey düz kalmalı.** Temas pimi bu yüzden uygun değil.
- **Mıknatısın yönüyle kodlama yapılamaz (çıkarım).** Ters kutup aksesuarı çekmez, iter. Kimlik için mıknatısın sayısı, kalınlığı veya yeri değişmelidir.

## 1. Hall algılayıcısı

Örnek parça: [TI TMAG5273](https://www.ti.com/product/TMAG5273). Üç eksende ölçer, I2C ile konuşur, kesme çıkışı vardır. ±40/±80 veya ±133/±266 mT aralıklı iki türü ve dört ayrı fabrika adresi bulunur.

- Hesap: algılayıcı iç mıknatısın hemen arkasındayken 100 mT dolayında sabit alan görür; aksesuar takılınca bu, onlarca mT değişir. ±133/±266 mT türü gerekir.
- Aynı hatta doğrudan dört algılayıcı çalışır. Robotta yedi yuva var; fazlası için adres yazılımla değiştirilmeli veya iki kol ile göğüs sonraya bırakılmalı.
- Mıknatıs yerinden kimlik çıkarmak denenmiş bir fikirdir: [US10311257](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/10311257) iki mıknatısın konumuyla 24 aksesuarı ayırt eder; [US10720030](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/10720030) mıknatıs desenini kullanır. Bunlar patenttir; ticari ürün yapılacaksa ayrıca incelenmeli.

## 2. NFC etiketi

- Etiket: NTAG213'te 7 baytlık fabrika numarası ve 144 bayt kullanıcı belleği vardır ([NXP](https://www.nxp.com/products/rfid-nfc/nfc-hf/ntag-for-tags-and-labels/ntag-213-tagtamper-nfc-t2t-compliant-ic-with-tagtamper-feature:NT2H1311TTDUF)). 15,6 x 6 mm'lik küçükleri satılıyor, ancak okuyucuya çok yakın durmaları gerekir ([Adafruit 2800](https://www.adafruit.com/product/2800)).
- Okuyucu: [M5Stack RFID2](https://docs.m5stack.com/en/unit/rfid2) (WS1850S), 48 x 24 x 8 mm, I2C adresi 0x28, menzili 20 mm'nin altında. Ekranın adresi (0x3C) ile çakışmaz.
- Oyuncaklarda figür tanımak için kullanılıyor ([NXP](https://www.nxp.com/company/about-nxp/smarter-world-blog/BL-7-PLAYFUL-USES-NFC-GAMING)).
- **Risk: metal.** Antenin yanındaki metal, alanı zayıflatır ve ayarını kaydırır. TI yaklaşık 10 mm uzaklık veya ferrit yaprak önerir ([TI SLOA241](https://www.ti.com/lit/pdf/sloa241), [NXP AN11564](https://www.nxp.com/docs/en/application-note/AN11564.pdf)). Neodim mıknatıslar da metaldir (çıkarım); arka yuvaların merkezleri arasında yaklaşık 20 mm var, yani anten sıkışır. Önce masada denenmeli.
- Her yuvaya okuyucu sığmaz ve pahalı olur. Bu yüzden yalnız kafanın arkası önerilir.

## 3. Direnç ve temas (elendi)

Piller ve elektronik aksesuarlar bu yöntemle tanınıyor ([Analog Devices](https://www.analog.com/en/resources/design-notes/using-the-ds2746-to-identify-a-batterypack-based-on-an-identification-resistor.html), [US5859522](https://patents.google.com/patent/US5859522)). Ucuz ve basit; ama kabukta görünen metal temas ister.

## Geliştirme adımları

| Adım | İş | Bitti sayılması için |
|---|---|---|
| 1 | Seri komut ve telefon için "aksesuar seç" özelliği; kulakta kedi sesi, dinoda kükreme gibi tepkiler | Seçim yeniden açılınca korunuyor |
| 2 | Masada bir TMAG5273, iki mıknatıs ve 1,45 mm basılı duvarla deneme | 100 tak-çıkarın 100'ü doğru |
| 3 | Kafanın arkasına ve iki kulak yuvasına algılayıcı yatağı | Mekanik denetim geçiyor, dış yüzey değişmiyor |
| 4 | Kafanın arkasında NFC okuyucu denemesi, mıknatıslar takılıyken | Okuma 20 denemenin 20'sinde başarılı |

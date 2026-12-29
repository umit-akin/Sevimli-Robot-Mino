# Değişiklikler

## v0.6.0 — 29.12.2026

Bilgisayardaki denetimlerden geçti; baskı ve gerçek donanım testi yapılmadı.

**Yeni**
- `boyun_flex`: siyah flexten bombeli boyun parçası. Neden: baş ile gövde arasında boşluk ve düz yaka görünüyordu.
- Aksesuarlar (`aksesuarlar/STL`): kedi kulağı, kurdele, anten, sivri arkalık, dino sırtı, logo rozeti, penguen kanadı, robot kolu. 10 x 1 mm neodim mıknatısla tutunur.
- Yedi gizli mıknatıs yuvası: başın iki üst yanı, başın arkasında iki, göğüs ve iki kol yeri. Hepsi kabuğun iç yüzünde; dış yüzey değişmedi.
- [Aksesuar algılama araştırması](belgeler/AKSESUAR_ALGILAMA.md).
- Lisans: yazılım ve belgeler MIT, çizimler CC BY 4.0.

**Değişen parçalar** (v0.5.x baskısı varsa yalnız bunları yeniden bas)
- `bas_on`, `bas_arka`, `bas_arka_izgarasiz`: başın altı, eğilme ekseni çevresinde yuvarlatıldı. Yandaki küçük kare açıklık kapandı.
- `govde_on`: içeride üç mıknatıs yuvası.
- `donen_tabla`: üstteki yaka kalktı, flex boyun oturuyor.
- `tilt_diregi`: 2 mm uzadı; baş 2 mm yükseldi.

**Denetimler**
- Mekanik denetime "aksesuar" bölümü eklendi: flex ile baş arasındaki boşluk, yuvaların dışarıdan görünmemesi, aksesuar çarpışmaları, kolların dönmesi, ağırlık.
- Belge denetimi aksesuar tablosunu ve lisansları da karşılaştırıyor. Denetim sınamasına dört yeni hata eklendi.

Yazılım, Android uygulaması ve kablolama v0.5.1 ile aynı.

## v0.5.1 — 29.12.2026

- GitHub'daki otomatik Android derlemesi düzeltildi. Neden: `sdkmanager` o makinede komut yolunda değildi; hata v0.4.1'den beri vardı ve v0.5.0 yüklenince görüldü.
- Yazılım, parçalar ve elektronik v0.5.0 ile aynı.

## v0.5.0 — 28.12.2026

Bilgisayardaki denetimlerden geçti; baskı ve gerçek donanım testi yapılmadı. Bulunan sorunlar, nedenleri ve çözümleri: [belgeler/RAPOR.md](belgeler/RAPOR.md). Denetim sonuçları: [belgeler/DENETIM.md](belgeler/DENETIM.md).

**Mekanik**
- Konik dişli diferansiyel boyun kaldırıldı; yerine iki SG90 ile doğrudan dönme ve eğme geldi. Neden: eski boyun gerçek SG90'a uymuyordu, dişli boşluğu harekete yakındı.
- Yeni parçalar: şasi, servo tablası, döner tabla, tilt direği, tilt braketi, 3 kupon. Dış görünüş aynı.
- Hoparlör tabana, mikrofon başın tepesine alındı. USB-C deliği doğru yüksekliğe taşındı, güç kablosu deliği eklendi.
- Bütün ölçüler tek dosyada: `mekanik/kaynak/olculer.scad`.

**Yazılım**
- `network.h` → `mino_net.h`. Eski ad Windows'ta ESP32 çekirdeğinin `Network.h` dosyasıyla çakışıyor, derleme bozuluyordu.
- `MINO_V04` seçeneği kalktı, yerine üç aşamalı `MINO_NECK_ARMED` geldi (varsayılan 0: servo kapalı). Varsayılan ekran SH1106 oldu.
- Mikrofon kayma süzgeci, ortama uyan ses eşiği, mikrofonu yeniden deneme, `mic` tanı komutu.
- Öğrenmenin 32 örnekten sonra durması düzeltildi. Ses özelliği iki çerçeveyi tek FFT'de hesaplıyor, sonuç aynı.
- 14 bit servo darbesi, ivme sınırlı ve sıralı hareket, uzun uykuda ekran kapatma, Wi-Fi sayfasında PIN bekletmesi, USB takılı ama seri pencere kapalıyken takılmayan döngü.

**Elektronik**
- Pil, şarj ve yükseltici kart çıktı; 5 V 3 A adaptör, iki sigorta, Schottky diyot ve JP1 atlaması geldi.
- Bağlantı, güç bütçesi ve malzeme tabloları yeniden yazıldı.

**Belgeler ve testler**
- Klasörler tek sürüme indirildi. Eski klasör adları: `MINO_C3` → `yazilim/MINO_C3`, `mechanical` → `mekanik`, `docs` → `belgeler`, `tests` → `testler`, `tools` → `araclar`, `voices` → `sesler`, `examples` → `ornekler`.
- Yeni denetimler: elektronik, mekanik (hareket, takma yolu, tornavida erişimi), belge tutarlılığı, dört profilli gerçek ESP32-C3 derlemesi.

**Uyumluluk**
- Öğretilmiş sesler ve profil korunur; mikrofon süzgeci değiştiği için sesleri yeniden öğretmek daha iyi sonuç verir.
- v0.4.1 baskı parçaları v0.5.0 iç parçalarıyla kullanılamaz.

## v0.4.1 ve öncesi

[GitHub'daki v0.4.1 hali](https://github.com/umit-akin/Sevimli-Robot-Mino/tree/a22f2be) ve oradaki `CHANGELOG.md`.

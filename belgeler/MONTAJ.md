# Montaj

Sıra önemli: **ölç → kupon bas → masada dene → boynu kur → gövdeyi kapat**. Kupon uymadan büyük parçaları basma.

![Parçalar](resimler/mino_patlak.png)

> İsteğe bağlı geniş boyun ve çift titreşim yuvalarını kullanacaksan [yeni yama kılavuzunu](YAMA_BOYUN_UYKU_TITRESIM.md) oku; bu belgedeki stok baskılar ve aşamalı servo güvenliği geçerlidir.

## 1. Servoyu ölç

SG90 klonları birbirinden farklıdır. Kumpasla ölç; fark varsa `mekanik/kaynak/olculer.scad` içindeki değeri değiştirip STL'leri yeniden üret ([mekanik/README.md](../mekanik/README.md)).

| Ölçü | Beklenen | Kabul | Dosyadaki ad |
|---|---|---|---|
| Gövde boyu x eni | 22,8 x 12,2 mm | 22,3–23,3 x 11,8–12,7 | `SG_L`, `SG_W` |
| İki kulak deliği arası | 27,8 mm | 27,2–28,4 | `SG_DELIK` |
| Mil ekseninden gövdenin yakın ucuna | 6,0 mm | 5,7–6,3 | `SG_YAKIN` |
| Kulağın üstünden gövde altına | 18,4 mm | 17,5–19,5 | `SG_ALT` |
| Kulağın üstünden dişli kulesinin üstüne | 8,3 mm | 7,8–8,8 | `SG_KULE` |

## 2. Kuponları bas ve dene

| Kupon | Nasıl denenir |
|---|---|
| `KUPON_servo_yuvasi` | Servo zorlamadan girmeli, kulak vidaları deliklere denk gelmeli |
| `KUPON_boynuz` | Tek kollu boynuzu eksenden 15 mm kalacak şekilde kes. 1 noktalı yuva dar, 2 noktalı asıl, 3 noktalı geniş. Boynuz 2 noktalıya boşluksuz ama elle oturmalı |
| `KUPON_vida_ve_kart` | M2 vida 1,7 mm deliğe tutunmalı, 2,4 mm delikten serbest geçmeli; plaket 1,9 mm oluğa kaymalı |

Dar geliyorsa dilimleyicide "yatay genişleme" ayarını 0,05 mm adımlarla azalt.

## 3. Baskı

Katman 0,2 mm, 3 duvar, %20 dolgu. `servo_tablasi`, `sasi`, `tilt_diregi`, `tilt_braketi` için 4 duvar, %40 dolgu ve mümkünse PETG. STL'ler basılacak yönde kayıtlıdır; çevirme.

| STL | Adet | Destek |
|---|---|---|
| `govde_on`, `govde_arka` | 1 + 1 | Yalnız tabladan |
| `taban`, `sasi`, `servo_tablasi`, `donen_tabla`, `tilt_diregi` | 1'er | Yok |
| `tilt_braketi` | 1 | Yok; küçük çıkıntılarda tabladan destek verilebilir |
| `bas_on`, `bas_arka` | 1 + 1 | Yalnız tabladan |
| `oled_adaptor_sol`, `oled_adaptor_sag` | 1 + 1 | Yok |
| `kart_klipsi_x8` | 8 | Yok |
| `boyun_flex` | 1 | Yok; siyah flex (TPU 95A), 3 duvar, %15 dolgu, yavaş |
| `vizor_kalibi`, `vizor_mastari` | 1 + 1 | Yok (yalnız vizörü kendin büküyorsan) |

`bas_arka_izgarasiz`, havalandırma ızgarası olmayan seçenektir; `bas_arka` yerine basılır. Siyah basılırsa boyunla bütün görünenler: `donen_tabla` ve `tilt_diregi`. Aksesuarlar ayrı klasörde: [aksesuarlar/README.md](../aksesuarlar/README.md).

## 4. Masada dene (parçaları takmadan)

1. Yazılımı [YAZILIM.md](YAZILIM.md) ile yükle. `MINO_NECK_ARMED` 0 kalsın.
2. OLED, dokunma, mikrofon, amplifikatör ve hoparlörü [KABLOLAMA.md](KABLOLAMA.md) ile bağla. Servoları henüz bağlama.
3. `stats`, `mic`, `cmd kalp`, dokunma ve ses çalışmalı.

## 5. Servo kalibrasyonu (boynuz ve baş takılı değilken)

1. `config.h` içinde `MINO_NECK_ARMED` değerini 2 yap, yükle. Adaptörü ve servoları bağla, JP1 çıkık olsun.
2. `neck center` yaz. Servolar ortaya gelir.
3. Kesilmiş boynuzu, kol servonun **uzun tarafına** bakacak ve gövdeye en paralel duracak dişe tak. Dişler 17° aralıklıdır; kalan kaçıklığı `PAN_TRIM_US` veya `TILT_TRIM_US` ile kapat. Her derece için yaklaşık 10 µs dene, yükle, `neck center` ile bak.
4. `neck jog 0 25` yaz ve pan servosunun **gerçekte kaç derece döndüğünü** açıölçerle ölç. Yeni değer: `PAN_US10_PER_DEG = 1400 / ölçülen derece`. Örnek: 14° ölçtüysen 100 yaz.
5. `neck jog 10 0` ile tilt servosunu ölç: `TILT_US10_PER_DEG = 560 / ölçülen derece`.
6. Yükle, iki komutu yeniden dene. Açılar komutla ±2° içinde olmalı.
7. Boynuzun orta vidasını sık. `MINO_NECK_ARMED` değerini **0 yap ve yükle**. Bundan sonra servo milini elle zorlayarak çevirme.

## 6. Boyun ve baş

![Boyun](resimler/mino_boyun_on.png)

1. **Pan servosu:** servo tablasına alttan sok, kendi iki vidasıyla kulaklarından bağla. Alttan 1 adet M2x10 pan durdurucu vidasını, ucu üstten yaklaşık 3 mm çıkana kadar sık.
2. **Şasi:** kabloları lehimlenmiş güç kartını **önce** sağ ayakların oluğuna üstten kaydır; servo tablası takılınca bu oluk kapanır. Sonra tablayı dört ayağın üstüne koy, 4 adet M2x10 ile bağla.
3. **Direk:** `tilt_diregi` ayağını döner tabladaki yuvaya oturt, alttan 2 adet M2x8 ile sık. `boyun_flex` parçasını arkadaki kesikten açıp direğin çevresine geçir; direğin ayağı onu tablaya bastırır, yapıştırıcı gerekmez.
4. **Tilt grubu:** direğin başını `tilt_braketi` içine yerleştir. Tilt servosunu boynuzuyla birlikte soldan sok; boynuz kolu direkteki yuvaya girmeli. Servoyu iki kendi vidasıyla, sağdan da 1 adet M2x8 karşı yatak vidasıyla bağla. Bu vidayı sıktıktan sonra çeyrek tur gevşet: direk serbest dönmeli.
5. **Mıknatıslar:** kabukları kapatmadan önce yedi mıknatısı içeriden yapıştır: `bas_arka` 4, `govde_on` 3. Kutup yönü için [aksesuarlar/README.md](../aksesuarlar/README.md) dosyasına bak.
6. **Baş ön:** vizörü ve OLED'i tak (OLED adaptörleri 4 adet M2x6, OLED kartı 4 adet M2x6 + somun). OLED'in arkasındaki bacakları 4 mm'den kısa kes, fiş kullanma. INMP441'i ses deliği tepedeki deliğe gelecek şekilde, aradaki yaklaşık 2 mm boşluğu dolduran ortası delik köpük halkayla yapıştır. TTP223'ü arka kapağın tepesine içten yapıştır.
7. Boyun grubunu baş önün içine arkadan sür, 4 adet M2x8 ile bağla.
8. Telleri baş ağzından ve döner tablanın arka yarığından geçir. Döner tablayı pan boynuzunun üstüne bırak: kol öne bakan yuvaya girmeli. Arka yarığın altındaki servo tablası yarığından telleri aşağı al.
9. Başı elle yavaşça çevir ve eğ. Yaklaşık ±30° ve ±13°'de yumuşakça durmalı, arada sürtme olmamalı, tel gerilmemeli.
10. Baş arka kapağını 4 adet M2x8 ile kapat.

## 7. Gövde

![Kesit](resimler/mino_kesit.png)

1. C3'ü USB ucu arkaya bakacak şekilde rafın arkasına, MAX98357A'yı önüne 3 mm köpük bantla yapıştır; klipslerle kenarlarından tut (8 adet M2x6). Klips yalnız çıplak kart kenarına değmeli.
2. Güç kablosunu arka gövdedeki delikten geçir, içeride kablo bağıyla kilitle, güç kartına bağla.
3. Hoparlörü tabandaki yuvaya, köpük bant çerçeveyle, ızgaraya bakacak şekilde yapıştır.
4. Ön ve arka gövdeyi kapat. Döner tablanın geniş kenarı gövde ağzının altında, flex boyun üstünde kalmalı; flex gövdeye değmemeli.
5. Tabanı kapat: alttan 4 adet M2x20. Bu vidalar taban, gövde dikmeleri, raf ve ayakları birlikte sıkar. Arkadan 2 adet M2x8 ile gövde yarılarını birleştir.
6. Tabana 4 kauçuk ayak yapıştır. Ayaksız kullanma, hoparlörün önü kapanır.

## 8. Boynu aşamalı aç

| Aşama | Yap | Geçme koşulu |
|---|---|---|
| 0 | `MINO_NECK_ARMED 0` | 30 dakika yeniden başlama yok |
| 1 | 1 yap. `neck jog 0 5`, `0 -5`, sonra 15 ve 25 | Dönüş yönü doğru, durdurucuya çarpmıyor, ses ve ısınma normal |
| 2 | 2 yap. `neck jog 3 0`, `-3 0`, sonra ±6 ve ±10 | Aynı; ayrıca `cmd dans` sırasında yeniden başlama yok |

Yön tersse `PAN_REVERSE` veya `TILT_REVERSE` değerini `true` yap. Servo vızıldıyor, zorlanıyor veya ısınıyorsa adaptörü çek ve bir önceki aşamaya dön.

Mino'yu başından tutup kaldırma. Küçük vidalar ve parçalar nedeniyle 3 yaş altı çocuklara verme.

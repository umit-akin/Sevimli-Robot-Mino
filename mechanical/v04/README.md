# MINO v0.4.1 OVAL — deneysel mekanik geliştirme

![MINO v0.4.1 güncel CAD ürün görünümü](MINO_v041_Son_Gorunum.jpg)

CAD renderı güncel STL geometrisinden; OLED, LED ve vida başları temsili. [Blender kaynağı](neck/render_v041.py).

![Güncel teknik görünüm](technical/MINO_V041_Teknik_Onizleme.jpg)

Önceki dış form CAD renderı: [v0.4](MINO_v04_oval_CAD.jpg). Vida ve kapak revizyonları teknik paftalarda gösteriliyor.

Özgün oval baş, yumurta biçimli gövde, siyah kavisli vizör, gizli diferansiyel ve turkuaz alt şerit. Görsel gerçek STL/CAD yüzeylerinden oluşturuldu; OLED ve durum LED'i ışığı temsili. Fiziksel cihaz fotoğrafı değildir.

**Deneysel ön sürüm.** Dijital kontroller gerçek baskı, elektrik, yük ve akustik testleri yerine geçmez. v0.3 klasörleri korunmuştur; eski STL'leri v0.4 ile karıştırmayın.

| Parça | Nominal ölçü |
|---|---:|
| Baş | ~68 × 52 × 48 mm |
| Gövde | 76 × 66 × 66 mm |
| Toplam | ~76 × 66 × 126,2 mm |
| Pleksi düz lazer kesim | 58 × 38 mm, R14 |
| Pleksi | 2,8–3,0 mm; R50 orta yüzey |
| Kalıp temas yarıçapı | R48,5 mm (3 mm levha) |
| Dış yarıçap | R51,5 mm |
| Erkek kalıp | 68 × 48 × 20 mm |
| Alt LED insert / kabuk açıklığı | 24 × 4 mm R2 / 26 × 6 mm |
| Normal kabuk toleransı | 1 mm/yan |
| Anahtar cep boşluğu | 1 mm/yan |
| Kontrollü mandal kuponu boşluğu | 0,6 mm/yan |
| M2 pilot/geçiş | 1,7 / 2,4 mm |

Gövde v0.3'ten genişlemiştir: sağ ve solda dik SG90, iki adet eşit oranlı 90° aktarma ve merkez diferansiyeli gizlemek için. Minimum hacim olduğu iddia edilmez.

## Elektronik yerleşim ve kablolama

[Yeni elektronik raf eklentisi](electronics/README.md) · [Yerleşim görseli](electronics/MINO_Elektronik_Yerlesim.png) · [Montaj PDF](electronics/MINO_Elektronik_Montaj.pdf). Eski tray yerine yeni tray, iki opsiyonel güç rayı, klips ve delme kuponu. Şarj/boost/coin rezervlerinin koordinatları bu eklentide güncellendi; tam güç/kablo/gerçek kart testi açık.

## İlk baskı

[İlk baskı ve manuel test fikstürü](bench/README.md): SG90, yatak/mil, kablo mastarları; yeni test köprüsü ve raylar. Robot içine takılmaz; motorlu yük yok.

## Dosyalar

- [7 teknik pafta: dış görünüş, patlatılmış, kesit, vida, bant, kapak bağlantısı](technical/MINO_V041_Teknik_Resimler.pdf)
- [Görselli ayrıntılı montaj](technical/MINO_V041_Montaj_Kilavuzu.pdf) · [metin](../../docs/MINO_V041_MONTAJ.md)
- [Nötr montaj ve takılma yolları raporu](tests/MONTAJ_V04.txt)
- body_front.stl ve body_rear.stl birlikte; body.stl birleşik referans.

- [Baş CAD](head/Kaynak/MINO_head.scad), [baş STL](head/STL/), [lazer](head/Lazer/), [kavis kalıbı/baş notları](head/OKU_BENI.md).
- [Boyun/gövde CAD](neck/MINO_v04_neck.scad), [oval profil](neck/organic_loft.scad), [STL](STL/).
- [Dijital geometri raporu](tests/DOGRULAMA_V04.txt).
- [Firmware ve elektronik talimatı](../../docs/MINO_V04_OVAL.md).

## Montaj ve test sırası

1. Önce OLED, TTP223, INMP441, hoparlör, SG90 spline/gerçek kulaklar, şarj/boost PCB ve pilin gerçek ölçülerini al. Pleksi ışık geçirgenliğini açık OLED ile dene; opak siyahın arkasından görüntü gelmez.
2. Kupon STL ile 0,6/1 mm fit ve M2 pilot kontrolü yap. SLA ile dişli kuponları mümkün; sıradan kırılgan reçine yük taşıyan dişli/mandal için doğrulanmış değil. Baskı malzemesi, katman, kür ve yük ölçümü gerekli.
3. 7 adet yaklaşık konik dişli geometrisi: 3 merkez + iki çift aktarma. Gear_test ve mesh_fixture ile elle temas, backlash, merkez ve sıkışma kontrolü. Ticari eşlenmiş dişliler veya fiziksel olarak onaylanan geometri seç. STL dişlisi yaklaşık konik ölçekli evolvent; tam dişli üretim hesabı, yük/yorulma yok. 3 mm düz çelik mil, 3×7×3 mm rulman/burç; servo horn/kaplin gerçek parça ölçüsüne göre. Bearing_bridge iki ayrı simetrik parça; coupon ayrı test anahtarı içerir.
4. İki servo dik, çıkışları iki eşit konik aktarmayla yatay girişlere gider. Merkez taşıyıcı ve düşey çıkış pitch/yaw oluşturur. Yataklar servo millerinden bağımsız yük taşır; gerçek tutucu ve kaplin/axial spacer uyumu şart. Her iki giriş aynı normalize yönde eğilme, ters yönde dönme.
5. Head dock: male/female anahtarlı yuva 12×8 ve 14×10; tırnak yalnız tutucu, kuvveti anahtar ve metal şaft taşır. M2 emniyet vidası ve metal mil kaplini zorunlu. Baş altı pilotları eklendi. Tırnak ömrü, dört arka M2 (X=±26,7/Y=±12,5) ve iki alt gövde M2 (X=±35,3/Z=17) vida bağlantısı gerçek baskıda doğrulanmadı. Collar TPU/dekoratif esnek körük, yük taşımaz; base_rim turkuaz kapak.
6. Kavis erkek ana kalıp STL'sini gerçek levha kalınlığına göre kullan. Olağan PLA/PETG ve standart SLA reçinesi sıcak PMMA'ya uygun değildir. Isı/yük için üretici onaylı takım veya baskı ana modelinden alınan uygun ısı dayanımlı kalıp. Önce numunede optik, küçülme, geri yaylanma. Yalnız uygun PMMA, kapalı gözetimli lazer ve egzoz; kimliği bilinmeyen plastik/PVC kesme. Yüz kesimi yeni 58×38; 48×32 değil. Yapıştırıcı bandı yalnız 0,3 mm ayrılmış kavisli dudağa, OLED'e değil.
7. Mikrofon Ø2 mm ön üst merkez deliği, kısa sızdırmaz ses yolu; gerçek modül alt portunu hizala. TTP223 üstte, OLED arkasında, esnek sökülebilir soket. Önce kablo hareketi ve dokunma algısı. Başta hoparlör seçeneği iki yan ızgara; Y kanal STL yalnızca varsayılan Ø20×5 mm örnektir. Gerçek çap/kalınlık bilinmiyor, nihai conta ve akustik kanal uyumu test edilmedi. Hoparlör ve mikrofonu izole et, konuşurken dinlemeyi durdur.
8. Gövde ön ve arka yarıları elektronik ve mekanizma etrafına radial olarak kapanır. İki arka M2 ve dört alt M2. Raf/tabla/köprü bağlantı aksesuarları gerçek ölçüye bağlı. Gövde alt pilotları/raf, servo deck, kablolar, akım ve sıcaklık testi. LED ışık penceresine gerçek şarj kartının ışığı optik kanalla taşınır; şema bilinmeden durum pinini C3'e bağlama. Önce akım sınırlamalı harici 4,8–5 V ve USB. Pilin güvenli boşalma, boost ve şarj devresi doğrulanmadan LiPo'yu bağlama.
9. V04 profili servo kapalı başlar; fiziksel mekanizma, kablo ve yük testinden sonra MINO_NECK_ARMED=1. İlk sınırlar pitch ±8/yaw ±15 ve motor ±20 derece. İki LEDC kanalı da bağlanmazsa hareket başlatılmaz; donanımsal sıkışma algısı yoktur. Mekanizmayı elle, yüksüz ve düşük açıda dene.

**Açık işler:** gerçek mil/horn ve servo kulak ölçüsü, pil/şarj akımı, baştaki hoparlör/mikrofon/kapak bağlantıları, optik ve termal malzeme, bütün boyun mekanizmasının yük/sıkışma/ömür testi. STL sayısal geçerliliği bunları onaylamaz.

Kaynaklar: [SG90](https://towerpro.com.tw/product/sg90-analog/), [INMP441](https://invensense.tdk.com/wp-content/uploads/2015/02/INMP441.pdf), [SH110X](https://github.com/adafruit/Adafruit_SH110x), [PMMA termoform](https://www.acrylite.co/resources/fabrication-manuals/thermoforming-acrylite-acrylic-sheet), [lazer güvenliği](https://www.colorado.edu/ehs/laboratory-research-safety/laser-safety/laser-cutters).

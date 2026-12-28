# MINO C3 v0.3 STACK | katmanlı minimal gövde
**Nominal CAD:** 60 × 56 × 95 mm (baş 48 × 40 × 34; taban 60 × 56 × 47).
v0.1'in 70 × 64 mm tabanına göre nominal alan %25 daha küçük. Yükseklik 12 mm
artar; dış kutu hacmi yaklaşık %14 küçülürken LiPo için alan ayrılır.
Bunlar gerçek montaj ölçüsü değil, geçici geometrik hedeflerdir.

## Ölçüler ve parçalar
Matın 5 mm karelerinden tahmin: C3 23×19, OLED 29×29, LiPo 40×35,
hoparlör Ø20, coin motor Ø10 mm. Servo, mikrofon, sürücü kartları ve
kalınlıklar kumpasla doğrulanmadı. SCAD base_E/head_E zarfları koruyucu
yaklaşık ölçüleri gösterir; yerlesim_zarflari.csv koordinatları listeler.
**Paket üzerinde LiPo'ya baskı yapma; şişmiş/hasarlı pili kullanma.**
Şarj/yükseltici ve pil akım değerleri henüz onaylanmadı. İçerideki 3,7 V pil
yalnız mekanik rezerv; ilk elektrik testi dışarıdan regüle 5 V ile yapılır.

| Katman | Z aralığı (mm) | Parçalar |
|---|---:|---|
| Alt | 2.8–10.8 | 42×37×8 mm LiPo rezervi, kablo boşluğu |
| Raf 1 | 12.8–23.6 | C3, MAX98357A, MOSFET, yatık kondansatör |
| Raf 2 | 26–36.8 | Şarj kartı ve yükseltici (servo iki yanında) |
| Dikey | 22.9–45.9 | Pan SG90, önde hoparlör, arkada coin motor |
| Üst | 61–95 | OLED dik, tilt servo başın içinde, INMP441 ve TTP223 |

## 1 mm serbest geçme + M2
FIT=1.0 mm **bir karşılıklı temas yüzü başına**; karşılıklı iki tarafta
toplam 2 mm nominal boşluk. Baş ön/arka birleşiminde tek eksende 1 mm aralık.
Raf, kapak dudağı, servo gövde açıklığı, yoke ve baş geçmeleri gevşek.
M2 vida geçiş deliği 2.4 mm; plastik diş açma/kılavuz 1.7 mm başlangıç
ölçüsü (vida tipi ve yazıcıya göre 1.6–1.8 mm test et). 1 mm fit boşluğunu
vida pilotuna veya servo spline'ına ekleme. M2 kısa vidalar, rondela ve
gerekiyorsa somun/insert kullan. Vida ucu pile, PCB'ye ve kabloya değmesin.
Başta **head_joiner.stl iki tane** bas: iç sağ ve sol yan duvara yerleştir,
iki delik Y boyunca ±10 mm'ye gelir. Dıştaki ön/arka kabuk 2.4 mm
geçiş deliklerinden M2 ile sabitle. Sıkıştırma veya yapıştırma gerekmemeli.
M2 vida uzunluğunu gerçek duvar/bağlantıya göre seç, deneme baskısında kontrol et.
Servo horn ve karşı pivot için uygun gerçek mekanik mil/horn gereklidir.

## Montaj
1. PETG veya PLA prototip; 0.2 mm katman, 3 çevre, %15–25 dolgu.
   Önce tolerance_coupon.stl dosyasını bas (1.6, 1.7, 1.8, 2.4 mm delikler; 10×6 mm parça / 12×8 mm yuva). Tolerans, yazıcının kalibrasyonuna bağlı.
2. Kapak sökülür; LiPo için 42×37×8 mm zarf bırak. Yalnız ince elektriksel
   izolasyon ve yerinden kaçmayı önleyen gevşek tutucu; hiçbir vida ya da raf
   hücreye basmamalı. Kartları raf 1 ve raf 2'ye izolasyonla sabitle.
3. Hoparlör ızgaraya, coin motor arka duvara; kablo yollarını raf kenarlarından
   geçir. Kartların portları için arka açıklıklar yaklaşık; gerçek port hizasında düzelt.
4. Pan servo sabit kapak altında, horn yoke'a. Tilt servo gövdesi hareketli
   başın içinde, horn sabit yoke'a; karşı tarafta uygun pürüzsüz pivot.
   Tilt_saddle önce servo ve horn ile test edilip iç taşıyıcıya sabitlenmeli.
5. Hornsuz 90° merkezle; config.h'deki pan 65–115 ve tilt 77–103 yazılım
   sınırlamalarını gerçek sürtünme ve kablo dönüşüyle doğrula. Simülasyon
   tahmini ±13° tilt zarfının yoke köprüsünden ~1.28 mm boşluk bıraktığını buldu.
6. OLED, mikrofon ve kapasitif sensörü yalıtımlı ve sökülebilir şekilde
   tak. Baş yarılarını iki iç joiner ve M2 ile birleştir. Akustik/anten boşluğu,
   erişim, kablo bükülmesi ve ağırlık merkezi fiziksel test ister.
7. Geometrik CAD kontrolü gerçek cihaz veya termal/elektrik testi değildir.
   Pil kapasitesi (1000 mAh) tek başına deşarj akımı değildir. Şarj/boost/koruma
   kartlarının tam modeli ve akım ölçümü doğrulanana kadar hücreyi bağlama.

OpenSCAD: part="assembly" / "cutaway" / "exploded" ile model ve zarf görüntüle.
Parça adını seçip F6 > Export STL. İki head_joiner dışında her STL'den bir adet.

12 STL türü: 11 montaj + tolerance_coupon; kupon montaja dahil değil. Geometri testleri 131/131; 1.28 mm tahmini tilt boşluğu. Gerçek baskı ölçülmedi.

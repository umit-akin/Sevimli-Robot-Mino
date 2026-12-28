# MINO v0.4 — baş, pleksi, kalıp ve durum ışığı prototipi

Bu paket mevcut MINO v0.3 projesinin **mekanik geliştirme prototipidir**; komple robot veya nihai seri üretim paketi değildir. Yeni oval tasarım deneysel geliştirme sürümü olarak yayınlanır.

## Ölçüler ve tasarım kararları

| Öğe | Nominal değer |
|---|---:|
| Baş kabuğu (en × yükseklik × derinlik) | 68 × 52 × 48 mm |
| Kabuğun et kalınlığı | 1,8 mm yaklaşık |
| OLED kartı | 32 × 35,5 × 4,1 mm |
| OLED aktif alan | 29,42 × 14,7 mm |
| OLED kartı montaj zarfı | 34 × 37,5 mm |
| OLED arkasında header rezervi | yaklaşık 9 mm, fiziksel kontrol gerekir |
| Pleksi düz kesim | 58 × 38, R14 mm yuvarlak köşe |
| Levha kalınlığı | 2,8–3,0 mm, CAD nominal 3,0 mm |
| Pleksi orta yüzey büküm yarıçapı | R50 mm |
| Erkek ana model temas yüzeyi | R48,5 mm (2,8 mm levha için R48,6) |
| Dış yüzey yarıçapı | R51,5 mm (3 mm levha) |
| Düz kalıp alt taban | 68 × 48 mm, merkez yüksekliği 20 mm |
| Pleksi yuva boşluğu | düz açınımda yaklaşık 1 mm/kenar |
| Yapıştırıcı radial pay | 0,3 mm nominal |
| Pleksi arka yapıştırma dudağı | yaklaşık 3 mm kenar bindirmesi |
| Alt LED pencere (taslak) | 24 × 4 mm, R2 mm |
| Mikrofon öne bakan merkez girişi | Ø2 mm, x=0, y=22 mm (üst yüz çerçevesi) |
| Çift taraflı opsiyonel baş ızgarası | iki yanda 3 × 7,0 × 1,6 mm yarık |
| Boyuna geçiş delik rezervi | Ø5,5 mm, başta x = 0, z = −8,7 mm |

Kavis yalnız yatay eksende; dikeyde düz. 58 mm orta-yüzey yay uzunluğu ~54,80 mm kiriş; dış yüzey genişliği nominal 56,45 mm; dış yüzey merkez yükselmesi ~8,42 mm. Levhanın kalınlığına göre kalıp temas yarıçapı = 50 – t/2. Gerçekte termal küçülme/geri yaylanma ve makine kerf'i numuneyle ölçülür. Aynı SVG ve DXF'nin ikisini birden kesmeyin. Lazer dosyaları 1:1 mm, tek kontur, kerf telafisi yok.

## 1. Optik testi (KESMEDEN önce)

Parlak siyah PMMA mutlaka füme/ışık geçirgen değildir. Yanan OLED önüne arkadan ışığı maskeleyerek aynı kalınlıktaki numuneyi koyun. Kapalıyken panel görünmemeli, açıkken gözler net okunmalı. Şeffaflık yetersizse bu levhayı ekran üzerinde kesintisiz kullanmayın; füme optik akrilik ya da ayrı geçirgen pencere gerekir. Merkezli aktifi örten delik kesim örneği bilinçli olarak verilmedi: panelin kart üzerindeki gerçek ofseti ve şeffaf parçanın ölçüsü bilinmiyor. LED için de geçirgen/difüz malzeme gerekli.

Yazilim/OLED_OPTIK_TEST klasöründe OLED test örneği var. SH1106(G) varsayımıyla Adafruit SH110X, GFX, BusIO gerektirir. Mevcut kart pinleri SDA=4, SCL=5, adres 0x3C/0x3D otomatik denenir. Besleme ve lojik 3,3 V uyumluluğunu modül üzerindeki işaret/üreticiye göre doğrula. Bu örnek bu revizyonda derlenmedi veya gerçek kartta çalıştırılmadı. Ana v0.3 firmware SSD1306 kullanıyordu; sürücü teyidi sonrasında SH1106 uyarlaması ayrı yapılır. Ekranın kendi rengi değiştirilemez.

## 2. Erkek kalıp ve kontrol

- STL/Kalip_erkek_R48_5_ANA_MODEL.stl: düz tabanı tabla üzerine koy. Temas yüzeyi silindirik dışbükey. Ana model 68x48x20.
- STL/Kavis_kontrol_R51_5.stl: soğumuş pleksinin dış kavisini karşılaştırmak için içbükey kontrol mastarı. Basarken geniş yan yüzey üzerine yatır; pres parçası değildir.
- STL/Pleksi_3mm_Formlu_REFERANS.stl: 3 mm bükülmüş pleksi geometrisi, gerçek parça yerine yazdırmak için değil.
- Katman çizgileri parlak yüzeye iz bırakabilir. Yüzeyi düzgün bitir; uygun yüksek sıcaklık kaplamasının kalınlığı ve yarıçapa etkisi hesaba katılmalı.
- **PLA, PETG veya sıradan baskı reçinesi üzerinde sıcak şekillendirme yapma.** STL'nin kendisi ısıya dayanıklılık belgesi değildir. Bunlar oda sıcaklığında kontrol/ana model için; üretici tarafından sıcak PMMA ile temas sıcaklığında ve uygulanan yükte onaylanmış takım malzemesi, profesyonel kuru ısı dayanımlı kalıp ya da uygun sertifikalı yüksek sıcaklık baskısı gerekir. Şekillendirilmiş PMMA üretici reçetesine göre kontrollü ısıtılır, elektronik ve nihai kabuk asla aynı alanda ısıtılmaz. Alevle ısıtmayın. Eldiven ve göz koruması; uygun havalandırma; ısıtma ekipmanı üretici talimatı. Önce artık parçayla kontrol.
- Yalnız PMMA olduğu ve lazer cihazına uygunluğu doğrulanmış levhayı kapalı, egzozlu cihazda kesin; PVC ve kimliği belirsiz malzeme kesilmez; çalışırken gözetimsiz bırakılmaz.

## 3. Baş montajı

1. STL/Bas_on_prototip_MIKROFON.stl kullan. Ön kabuk ve arka kapağı deneyin; arka kapak iç kılavuz dudak 1 mm/yan, dış kozmetik ayrım yaklaşık 0,25 mm. Kapağı arka taraftan düz kaydır. Dört vida ekseni yerel X = ±26,7 ve Y = ±12,5 mm konumlarındadır. Kapakta Ø4,4 mm düz tabanlı baş yuvası ve Ø2,4 mm geçiş bulunur. Ön kabuktaki Ø1,7 mm pilotlara aday M2 × 8 mm plastik vidalarının nominal tutunma boyu 3,75 mm’dir. Gerçek baş çapını ve kupondaki tutuşu kontrol et. Kılavuz dudağı hizalama içindir. Kapağa yapıştırıcı gerekmez. **Bağlantıların yük ve gevşeme testi yapılmadı.** Kapak ve boyun güvenle sabitlenene kadar motorlara güç verme.
2. Ön çerçeve arkasında yaklaşık 3 mm bindirmeli sürekli kavisli destek dudağı var. Tam kürlenmiş, optik malzemeyle uyumlu, ince ekran montaj bandı/uygun ekran yapıştırıcısını yalnız dudağa uygula. CAD 0,3 mm pay içerir. OLED cama yapıştırılmaz; yapıştırıcı görünür alana taşmaz; çözücülü yapıştırıcı PMMA'ya zarar verebilir. Sıkı bastırmadan yerleşimi kontrol et. Levha ve bant gerçek kalınlığının değişmesi yüzün taşmasına/gömülmesine yol açabilir.
3. OLED sol/sağ adaptörlerin M2 geçiş slotları 2,4 mm; gövdede başlangıç pilotları 1,7 mm. Modül delik aralıkları henüz verilmediği için adaptörler delip uydurulacak düz padli. PCB'nin gerçek delik merkezlerini ölç, plastik adaptöre işaretle, kartı uzaklaştırdıktan sonra deliği aç. Yalıtkan aralayıcı kullan; vida OLED camına, taban elektroniklerine veya header'a değmesin. Modül karta göre aktif alanın dikey ofseti ölçülmedi.
4. INMP441 üst ön bölgede, yatay ortada planlanmıştır: öne bakan Ø2 mm giriş pleksiye değil, üst çerçeveye açılmıştır. PCB alt portu kısa sızdırmaz kanal ile bu girişe bakmalı. Ön kavis arkasında aktif görüntü alanı üstünde yer ayır; modül 15×12×4 mm geçici zarfı gerçek ölçü değildir, OLED geriye alınmıştır; gerçek modül ve port yerleşimi teyit edilmeli. Port konumu/kalınlığı ölçülmeden taşıyıcı sabitlenmez. İnce elastik conta, portta yapıştırıcı yok. Baş tepesinin arka tarafındaki TTP223 için ayrı yer öngörüldü; mikrofonla temas etmesin. Ses örneğiyle frekans/duyarlılık, motor titreşimi ve hoparlör yankısını kontrol et.
5. Baş kablosu; 3,3 V ve GND ortak, OLED SDA/SCL, TTP223 OUT, INMP441 BCLK/WS/SD; ~8 iletken. L/R mikrofon kanal seçimi modül yanında sabitlenebilir. Esnek hafif kablolar, hareket payı ve sürtünme koruması. Boyun mekanizması baştan ayrı test edilir; motorlar gövdede kalır. Hoparlör için iki yan ızgaralı arka kapak seçeneği ayrıca eklendi; gerçek hoparlör ölçülerini aldıktan sonra tek hoparlörün kapalı arka hacmi ve iki yan sese çıkış kanalı tasarlanmalı. Bu kapakta sadece açılan menfez geometrileri var; ayrı 20 mm varsayımlı Y kanal örneği eklendi; gerçek iç akustik uyum doğrulanmadı. Başta hoparlör kullanılacaksa kablo sayısına iki esnek hoparlör iletkeni eklenir ve yük/salınım-akustik geri besleme testi gerekir.

### Baş altı ve elektronik yerleşimi

Baş yerel eksenlerinde X sağa, Y yukarı, Z arkaya gider. M2 pilotları X = ±10, Z = 0 konumunda Ø1,7 mm’dir. Dişi parça alttan iki Ø2,4 mm delikle oturur. Kablo geçişi başın ön tarafına kaydırıldı. Çapı Ø5,5 mm olan geçiş ve dişi parçanın önündeki çentik, iletken veya fişlerin sığdığını kanıtlamaz. Başlığı takmadan önce demeti ve büküm payını ölç. 12 × 8 mm anahtarın karşı yuvası 14 × 10 mm’dir. 0,6 mm kalınlıktaki dil, 1,8 mm yüksekliğindeki kanalda yalnız deneme içindir. Tırnak veya bandı taşıyıcı sayma.

Mikrofon zarfı merkezi X = 0, Y = 13,5 ve Z = −15 mm’dir. Dokunma kartı merkezi X = 0, Y = 17,5 ve Z = 9,1 mm’dir. Bu konumlar görsel yer rezervidir. Mikrofon deliğine sızdırmaz yönlendirme kanalı ve kapasitif algılama yüzeyine bağlantı henüz tasarlanmadı. Y kanalı dıştan 50 mm enindedir. Menfezlere uzanan esnek contalar ölçülmelidir. Optik kesimlerin yeniden yazmadan denetlenmesi için `python head/Kaynak/dosya_uret_ve_test.py --check-only` komutunu v04 klasöründe çalıştır.

## 4. Alt şarj durum penceresi

Lazer/Alt_LED_24x4_R2_TASLAK.svg ve DXF eşdeğer düz oval pencere, 24 x 4 mm. Gövde ön tabanına ince gömülü pencere olarak düşünüldü; oval alt kabuk CAD'inde nominal delik bulunur. Geçirgen füme/mat difüz PMMA kullan. Şarj kartının mevcut LED'lerini kısa ışık kanalıyla taşımak (kart şarj/tamam LED'i varsa ve gerçek renkleri teyit edilirse) ilave GPIO tüketmez. İki durum LED'i için optik bölme; devre şeması olmadan şarj pinlerine/LED çıkışına ESP32 bağlama. Güncel pencerede gövde açıklığı 26 × 6 R3 mm, boşluk kenar başına 1 mm. Pencereyi tutacak ayrı bir optik çerçeve gereklidir. Açıklıktan küçük parçayı yalnız boşluğa bırakarak sabitleme.

## 5. Doğrulama ve sonraki adım

Test/DOGRULAMA.txt kapalı STL ağları, nominal boyutlar ve kapalı lazer konturları kontrolünü içerir. Model gerçek bir tasarım doğrulaması/üretim onayı değildir: ölçüler üretici verisine göre, modül delikleri ve header kalınlığı, füme geçirgenliği, yapıştırıcı/kalıp sıcaklığı, mikrofonun fiziksel yeri, hoparlör yerleşimi/kanalı, TTP223 algılaması, kapak vidaları ve gizli konik diferansiyel fiziksel olarak henüz test edilmedi. CAD Kaynak/MINO_head.scad içinde part değişkeniyle ayarlanır. İlk deneme baskısından sonra geri bildirimle gerçek modül/boyun bağlantı detayları fiziksel ölçülere göre tamamlanacak.

Kaynaklar:
- https://invensense.tdk.com/wp-content/uploads/2015/02/INMP441.pdf (akustik port)
- https://github.com/adafruit/Adafruit_SH110x (OLED sürücüsü)
- https://www.acrylite.co/resources/fabrication-manuals/thermoforming-acrylite-acrylic-sheet (şekillendirme, termal küçülme)
- https://www.colorado.edu/ehs/laboratory-research-safety/laser-safety/laser-cutters (lazer güvenliği)

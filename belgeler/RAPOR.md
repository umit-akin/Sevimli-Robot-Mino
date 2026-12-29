# Mino v0.4.1 analiz raporu ve v0.5.0'da yapılanlar

İncelenen paket: `Sevimli_Robot_Mino_v0.4.1_Elektronik_Guncelleme.zip` (184 dosya). GitHub'daki [v0.4.1 haliyle](https://github.com/umit-akin/Sevimli-Robot-Mino/tree/a22f2be) dosya dosya aynıdır.
Önem: **K** kritik (robot kurulamaz veya parça zarar görür), **Y** yüksek (temel bir işlev çalışmaz), **O** orta, **D** düşük.

## Özet

- v0.4.1 bu haliyle **kurulamıyordu**. Boyun mekanizması gerçek SG90 servoya uymuyordu ve servo tablasını gövdeye bağlayan hiçbir parça yoktu.
- README "servolar kapalı" dediği halde varsayılan yazılım servoları **açık** derliyordu; ekran sürücüsü de oval robottakinden farklı seçiliydi.
- Paketin kendi testleri geçiyordu, çünkü bu sorunların hiçbirini denetlemiyordu. Örneğin "990 parça çiftinde 0 çarpışma" sonucu servo kulaklarını, boynuzu, vidaları ve kabloları içermiyor, boynu yalnız orta konumda sınıyordu.
- v0.5.0 dış görünüşü, sesli komut mantığını ve telefon uygulamasıyla uyumu koruyor. Boyun, iç şasi, güç düzeni ve belgeler yenilendi.

## Kök nedenler

Tek tek hataların arkasında dört ortak neden var:

1. **Testler tasarımla aynı yanlış varsayımı kullanıyordu.** Servo hem çizimde hem kuponda hem testte aynı hatalı ölçüyle duruyordu; üçü birbiriyle uyumlu, gerçekle uyumsuzdu.
2. **Yalnız bitmiş duruşa bakılıyordu.** Parçanın yerine nasıl gireceği, vidaya tornavidanın nasıl ulaşacağı, baş dönünce ne olacağı sorulmuyordu.
3. **Aynı bilgi birçok dosyada ayrı ayrı yazılıydı.** Ölçü, pin, vida sayısı ve "servo kapalı" bilgisi bir yerde değişince diğerlerinde eski kalıyordu.
4. **Kağıt üstünde yeterli görünen parçalar hesaplanmamıştı.** Pil akımı, dişli boşluğu, darbe basamağı ve tam sayı yuvarlaması sayıya dökülmeden kabul edilmişti.

v0.5.0'da bunların karşılığı: gerçek servo modeli, hareket ve takma yolu denetimi, tek kaynaktan okunan ölçüler ve belge denetimi, sayısal güç ve hareket testleri. Denetimlerin kendisi de bilinen hatalar yerleştirilerek sınanıyor (`testler/denetim_sinama.py`).

## 1. Mekanik

| No | Önem | v0.4.1'deki sorun | v0.5.0 |
|---|---|---|---|
| M1 | K | Servo tablasındaki vida yarıkları 33,4 mm aralıklı. Bu, SG90'ın kulaktan kulağa **toplam** boyundan (32,2 mm) bile büyük; vidalar servonun dışında kalıyordu | 27,8 mm aralık, ±0,4 mm ayar payı, önce basılacak kupon |
| M2 | K | Servo, dişli ekseni gövdenin ortasındaymış gibi çizilmişti. SG90'ın mili ortadan yaklaşık 5,4 mm kaçık; servo doğru yere konunca kulağı dış kabuktan 1–1,5 mm taşıyordu | Servo gerçek kaçıklıkla çizildi; bütün parçalara karşı çarpışma denetimi yapılıyor |
| M3 | K | Servo tablasını gövdeye taşıyan parça yoktu, yatak köprüsünün vida delikleri de tablanınkilerle karşılaşmıyordu | Şasi: taban, dikme, raf, ayak ve servo tablası tek yük yolu. Dört M2x20 hepsini birden sıkar |
| M4 | K | Üç vidanın tornavida yolu dişli veya köprüyle kapalıydı, dördüncüsünde pay yaklaşık 0,08 mm'ydi | Her vidanın tornavida yolu otomatik denetleniyor |
| M5 | Y | 7 konik dişlili diferansiyel: her çift yaklaşık 3,6° boşluklu, zincirde yaklaşık 7°. Baş eğme aralığı zaten ±8°; dişliler "yaklaşık" profildi ve 7 rulman, çelik mil, tutucu bilezik gerektiriyordu | Diferansiyel kaldırıldı. Bir servo başı döndürüyor, başın içindeki ikinci servo eğiyor. Rulman, dişli, mil yok |
| M6 | Y | Eğilme ekseni başın ağırlık merkezinin 45 mm altındaydı ve yazılım boştayken servoyu kesiyordu; baş kendi ağırlığıyla düşerdi | Eksen başın içinde, ağırlık merkezine yakın. Servo boştayken moment küçük |
| M7 | O | USB-C deliğinin merkezi Z=17,5; kart rafın üstüne konunca konnektör yaklaşık Z=19,6'da. Deliğin üst kenarı konnektörün yarısını kapatıyordu | Delik 13,5 x 8 mm ve Z=19,6'da |
| M8 | O | Omuzda kabuk duvarı yatay ölçüyle verildiği için gerçek kalınlık yaklaşık 0,75 mm'ye düşüyordu; alt kenar 0,4 mm'lik bıçak ağzıydı | Omuzda iç yüzey aşağı kaydırıldı, alt kenar 1,4 mm |
| M9 | O | Hoparlör başta, mikrofonun yakınında ve ölçüsü bilinmeyen bir kanala bağlıydı | Hoparlör tabanda, aşağı bakıyor; boyundan geçen tel de azaldı |
| M10 | O | Servo ölçü kuponu, asıl parçadaki hatanın aynısını taşıyordu; kupon "uydu" dese de parça uymazdı | Kupon asıl parçayla aynı ölçü dosyasını kullanıyor |

## 2. Yazılım

| No | Önem | v0.4.1'deki sorun | v0.5.0 |
|---|---|---|---|
| Y1 | K | `MINO_V04=0` varsayılandı: README "servo kapalı" derken varsayılan derleme servo darbesi veriyordu | Tek ayar: `MINO_NECK_ARMED` 0 (varsayılan, darbe yok), 1 (yalnız sağ-sol), 2 (ikisi). Aşama 0'da hiç darbe çıkmadığı test ediliyor |
| Y14 | K | Taslaktaki `network.h`, dosya adlarında büyük-küçük harf ayırmayan Windows'ta ESP32 çekirdeğinin `Network.h` dosyasının yerine geçiyordu; **proje Windows'ta derlenmiyordu** (macOS'ta da beklenir, denenmedi). GitHub'daki otomatik derleme Linux'ta çalıştığı için bunu göremezdi. Kanıt: eski `app.cpp` olduğu gibi 17 hata verdi, yalnız dosya adı değişince 0 | Dosya `mino_net.h` oldu; ad çakışması otomatik denetleniyor; derleme Windows'ta yapıldı |
| Y2 | Y | Mikrofondaki sabit kayma (DC) atılmıyordu. Birçok INMP441'de bu kayma eşiği tek başına aşar; robot sessizliği hiç görmez ve dinlemeye başlamaz | DC süzgeci; en alt konuşma bandı korunuyor |
| Y3 | Y | Ses eşiği sabitti; vantilatör gibi sürekli gürültüde yine hiç dinlemiyordu | Eşik ortam gürültüsüne göre ayarlanıyor (testte 0,4 sn) |
| Y4 | Y | Öğrenme 32 örnekten sonra donuyordu: 16'dan küçük farklar her seferinde sıfıra yuvarlanıyordu | Yansız yuvarlama; testte eski yöntemin donduğu, yenisinin 0,06 hatayla yakınsadığı gösteriliyor |
| Y5 | Y | Servo darbesi 12 bitti: 4,9 µs'lik, yaklaşık 0,9° basamaklar; hareket titrek olurdu | 14 bit (1,22 µs) ve ivme sınırlı izleyici |
| Y6 | O | İki servo aynı anda, aniden kalkıyordu; akım tepeleri üst üste biniyordu | 300 ms arayla ve rampayla |
| Y7 | O | Mikrofon açılışta bir kez hata verirse robot yeniden başlatılana kadar sağır kalıyordu | 5 saniyede bir yeniden deneme, `mic` tanı komutu |
| Y8 | O | Baş kablosu çıkıkken dokunma pini havada kalıyor, sahte dokunma üretiyordu | İç direnç açık |
| Y9 | O | Wi-Fi denetim sayfasında 6 haneli PIN sınırsız denenebiliyordu | Artan bekleme; testte 24 saatte en çok 188 deneme |
| Y10 | O | Ses tanıma her örnekte 32 FFT yapıyordu (C3'te kayan nokta birimi yok) | İki çerçeve tek FFT'de; sonuç bağımsız hesapla 3072 değerin hepsinde aynı |
| Y11 | D | Uzun uykuda OLED sürekli açık kalıyor, piksel yanması riski taşıyordu | 10 dakika sonra ekran kapanıyor |
| Y12 | D | Bazı Super Mini kartlarında tam Wi-Fi gücü bağlantıyı bozuyor | Varsayılan verici gücü 8,5 dBm, `net_config.h` içinden değişir |
| Y13 | O | USB takılı ama seri pencere kapalıyken her yazma ana döngüyü 100 ms'ye kadar bekletebiliyordu (ESP32 çekirdeğinin varsayılanı) | Büyük gönderme tamponu, bekleme en çok 15 ms |

Testler, v0.5.0 hazırlanırken eklenen iki yeni hatayı da yakaladı, ikisi de düzeltildi: ikili FFT'de sanal kısmın sıralanmaması ve hedef yolda değişince eksenin yazılım sınırını aşması.

## 3. Elektronik ve güç

| No | Önem | v0.4.1'deki sorun | v0.5.0 |
|---|---|---|---|
| E1 | K | 1000 mAh LiPo'nun 5 V'ta yaklaşık 2,6 A vermesi bekleniyordu (pilden yaklaşık 4C). Koruma ve güç yolu tanımsızdı | 5 V 3 A adaptör. Pil, şarj ve yükseltici kart çıktı |
| E2 | Y | Sigorta, tel kalınlığı ve akım hesabı yoktu | Servo ve elektronik için ayrı 1,1 A sıfırlanan sigorta, tel kesitleri, `elektronik/guc_butcesi.csv` |
| E3 | Y | USB ile adaptör aynı anda takılırsa ne olacağı belirsizdi | Schottky diyot ve çıkarılabilir atlama (JP1) |
| E4 | O | Baş soketinde I2S saati I2C hattının yanındaydı, tek GND vardı | Mikrofon kendi GND'siyle ayrı sokette |
| E5 | O | Malzeme listesinde tabla, köprü ve ekran adaptörü vidaları yoktu | Liste, montajdaki vida sayılarıyla otomatik karşılaştırılıyor |

## 4. Belgeler ve araçlar

| No | Önem | v0.4.1'deki sorun | v0.5.0 |
|---|---|---|---|
| B1 | Y | v0.3, v0.4 ve v0.4.1 dosyaları yan yanaydı; eski PDF veya STL'yi basmak çok kolaydı | Tek güncel sürüm; eskisi [GitHub geçmişinde](https://github.com/umit-akin/Sevimli-Robot-Mino/tree/a22f2be) |
| B2 | O | Belgeler raf, pil ve şarj kartı için birbirini tutmayan koordinatlar veriyordu | Ölçüler tek dosyada: `mekanik/kaynak/olculer.scad` |
| B3 | O | Araçlar Windows'ta Türkçe karakterlerde hata verebiliyordu, komutlar yalnız Linux içindi | UTF-8, Windows komutları |
| B5 | O | GitHub'daki otomatik Android derlemesi her seferinde kalıyordu: `sdkmanager` o makinede komut yolunda değil. Bu yüzden Android kaynağı otomatik olarak hiç denetlenmiyordu | Komut tam yoluyla çağrılıyor (v0.5.1) |
| B4 | D | Hazır WAV'ları paketlemek için bile ffmpeg gerekiyordu | 16 kHz mono WAV için gerekmiyor |

## 5. Hâlâ açık olanlar

Bunlar bilgisayarda çözülemez veya bilerek ertelendi:

- **Hiçbir parça basılmadı, hiçbir devre kurulmadı.** Servonun gövde, kulak ve yükseklik ölçüleri [Tower Pro](https://www.brain.rcast.u-tokyo.ac.jp/aad/wp-content/uploads/2024/12/SG90_a.pdf) ve [Kjell](https://www.kjell.com/globalassets/mediaassets/701916_87897_datasheet_en.pdf) çizimleriyle karşılaştırıldı. İki kulak deliği arasını (27,8 mm) yazan resmî bir çizim bulunamadı; bu değer yaygın kullanılan ölçüdür ve kumpasla doğrulanmalıdır. Kuponlar bunun için.
- Servonun derece başına darbesi klona göre değişir. Varsayılan değer temkinli: yanlışsa baş az döner, sınıra çarpmaz.
- Sesli komut gerçek insan sesiyle denenmedi. Model boş gelir, sahibinin örnekleriyle öğrenir.
- Android uygulaması (v0.3) değiştirilmedi: eski tarama zamanlayıcısı yeni bir taramayı erken durdurabilir ve Android 15'te üst çubuk altına taşma olabilir.
- BLE eşleştirme PIN'i sabittir. Güvenilmeyen ortamda BLE'yi kapalı tut.
- Projede lisans dosyası yok; başkalarının kullanabilmesi için bir lisans seçilmesi gerekir.

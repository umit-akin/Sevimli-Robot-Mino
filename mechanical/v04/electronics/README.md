# MINO v0.4.1 — elektronik yerleşim, kart rafı ve kablo demeti
**Prototip eklentisi.** Oval dış kabuk, baş, servo deck, dişliler ve firmware değişmedi. Mevcut tray.stl yerine bu klasördeki tray.stl tek başına kullanılır. Ölçüler gerçek kartlar değil, CAD rezervleridir. Fotoğraftaki C3 genişleme kartı kullanılmaz; hacmi küçültmek için Super Mini çıplak modül, kısa yumuşak lehimli uçlar ve sökülebilir kablo demeti. Gerçek pin etiketlerini doğrula. Pil/şarj/boost elektriksel montajı **onaylı değil**.

![Gövde ve baş iç yerleşimi](MINO_Elektronik_Yerlesim.png)
![Elektronik rafı ve M2 montajı](MINO_Raf_Montaj.png)
![Bağlantı şeması](MINO_Kablolama.png)

[PDF montaj rehberi](MINO_Elektronik_Montaj.pdf) · [Konnektör pin listesi](KABLO.csv) · [Koordinatlar](YERLESIM.csv) · [Ölçü formu](OLCU_ELEKTRONIK.csv) · [STL](STL/) · [Dijital kontrol](DOGRULAMA.txt)

## 1. Katmanlar (mm, X sağ/sol; +Y ön; Z yukarı)
| Bölge | Parça, nominal zarf mm | Montaj |
|---|---|---|
| Z 2,85–10,85 | LiPo 42×37×8 rezerv, tabanda | Alt kapak üzerinde yalıtılmış, gevşek tutucu; pil üzerine vida, basınç, sert yapıştırıcı yok. Gerçek hücre ve kablo çıkışı ölçülür. |
| Z 4,5–8,5 | Coin motor 12×12×4, X=+27,5 | Pilin sağ yanında, tabana sökülebilir titreşim pedi; bataryaya temas etmez. Ölçüye göre, varsayılan kapalı. |
| Z 11,5–13,3 | Yeni elektronik raf 66×55 | Eski raf yerine 4 M2, delik eksenleri X=±25,5 Y=±15,5; ahşap/metal talaş, vida ucu ve pili ayır. Alt kapak ve raf vidaları birbirine ulaşmamalı. |
| Z 14–21 | C3 25×21×7 arkada; MAX 20×19×7 önde | Kartların lehimleri yalıtılmış, USB-C arkaya bakar. C3 anteni bakır/metal/pil/güç kartından en uzak konuma; 15 mm RF boşluğu bu hacimde garanti değil. |
| Z 23,4–30,4 | Şarj 18×30×7 merkezde | Alt güç rafı; port ve fiş payı ölçülür. Yük altında şarj yok, devresine göre onay şart. |
| Z 32,5–41,5 | Boost 18×35×9; Y=−8 | Üst güç rafı; ön kablo boşluğu için eski Y=0 konumu kullanılmaz. |
| Gövde yanları | İki SG90, X=±25,5; Z=28 | Mevcut servo deck, dişliler ve rulmanlar; gövdeye sabit. |
| Baş | OLED ön, mikrofon ön üst, TTP223 tepe, hoparlör arka | C3, güç kartları ve amp gövdede. Baş yalnız hafif modüller. |

MOSFET / motor sürücü ve kapasitör için önceki rezervler korunur (gerçek devrelerin boyutları ve yönleri doğrulanmadı). MAX98357A ve C3'e kullanımda ulaşmak için baş/gövde kapaklarını aç. Ön alt pleksi yalnız optik ışık iletimi; şarj LED'ini C3'e şemasız bağlama. Mevcut arka USB açıklığı, gerçek fiş gövdesine ve ikinci şarj girişine uyarlanabilir; geçiş ve fiş erişimi henüz doğrulanmadı.

## 2. Yeni raf ve kart bağlantısı
- `tray.stl`: 1,8 mm tabla ve kör M2 pilotlu altı boss. Dört eski Ø2,4 gövde geçişi değişmedi. C3 için X=±15,5/Y=−22; MAX için X=±15,5/Y=12. Ara güç rafı için X=±15,5/Y=−6. Pilot Ø1,7, nominal derinlik 3,2 mm; vida boyunu ve diş tutunmasını kuponla kontrol et, tablayı delip pile ulaşma. 2 kablo bağı köprüsü X=±14,5/Y=22; sadece yumuşak bağ, alt pil bölgesine bağ/vida taşmaz.
- `clip.stl`: dört adet ayarlı Ø2,4 slotlu, yalıtkan PCB kenar kelepçesi; gerçek PCB kalınlığı ve çıplak kenar ölçülür. Kelepçe altına uygun yalıtkan shim; yalnız kartın boş kenarını tut. SMD, anten, USB-C, lehim ve ekran camına basma. Kartta çıplak kenar yoksa kelepçeyi hiç takma; sökülebilir ince yalıtkan taşıyıcı/bant ve yeni ölçüyle klips yap. Kelepçeler fiziksel/çakışma testi dışında.
- `riser_L.stl` / `riser_R.stl`: 2 yalıtkan raf rayı, montaj merkezi X=±15,5; taban Z=16,8. M2 ayak Y=−6. Alt raf üstü Z=23,4; üst raf üstü Z=32,5. Vida/alet erişimi CAD'de geçer; önce rayları, sonra kartları, sonra servo deck'i tak. Kartların çıplak PCB kenarı rayın iç dudağına (X≈±8,5) oturur; bağlantı ve terminal çıkışı ölçülecek. Düşük profilli yalıtkan tutucu/bağ ile sabitle; aktif bileşen üzerine baskı yok. 
- `coupon.stl`: 22×30 ölçüye göre delinen yalıtkan örnek plaka, nihai istifin parçası değil. Kartın konektörü, kablo çıkışı veya anten boşluğu rezervi aşıyorsa rafı yeniden boyutlandır; karta güç vermeden tüm modüllerle kuru prova.
- Çapraz yönlerde kablo/fiş ve vidalar da dahil ölçü için 0,6–1 mm yan boşluk bırak; güç rafları arasındaki düşey gerçek yalıtım/ısı payını ölç. Çok dar 0,6 mm sayısal sınırlar üretim garantisi değildir.

## 3. Kablo demetleri
- JH1 (8 iletken): 3V3, GND, SDA, SCL, TTP OUT, BCLK, WS, MIC SD. OLED/MIC/TTP ortak düşük gerilim. Mikrofon L/R lokal GND. I2S saatleri gövdede MAX ile paylaşılır. Header sırası modüle göre değişir; şerit üzerinde renk yerine numara da kullan.
- JH2 (2 iletken): MAX SPK+ / SPK−; çıkış yüzer, birbirine veya GND'ye bağlama. Bükümlü çift, mikrofon ve I2S demetinden mümkün olduğunca ayrı. Boyundaki dar geçitte birlikte geçmek zorunda kalabilir; temas ve EMI testi şart. Hoparlör gerçek 4Ω/3W ise ve kanala sığıyorsa kullan.
- JS-L / JS-R: 3 hat (GND, harici 4,8–5 V, PWM). Gövdede kalır, dönen dişli çevresine girmez. Servo güç dönüşü C3 pininden/ince dijital GND'den geçmez.
- JH1/JH2 kilitli küçük soketler bir adaydır; gerçek terminal/soket dış ölçüsü sağlanmadı. Soketleri başın arka kapağından erişilebilir boş alanda veya gövde servisinde konumlandır. Soket gövdesini Ø5,5 delikten zorlamadan, gövdesiz krimp/tek tek geçiş veya ayrılabilir kablo ile monte et. Başın mekanik M2 mandalı kablo çekme noktası değildir.
- Yön: C3/MAX'tan sağ ön boşluğa (X≈13,5, Y≈15, Z≈24); güç kartları öne değil arkaya alınır. Deck açıklığı ön kenarından merkeze (Z=39–44, X=0,Y≈13), dişlilerin önü (Z55,Y≈12,5), dock ön çentiği (Z70,Y≈9), baş alt Ø5,5 (Z77,Y≈8,7). Buradan demeti ayır; OLED, TTP ve mikrofon kollarını ayrı ince esnek uçlarla yönlendir. Rotada bir kablo yolu merkez eğrisi var; kesim boyu ve hareketli servis halkası değil.
- Her iki uçta yumuşak strain relief, keskin kenarda ince koruyucu burç, kabloya sıkı olmayan serbest servis yayı. Boyna kaçak kablo yok; dişlilere temas olmayacak şekilde elle tüm açıları dene. Hareket payı/çekme/bükülme ölçülmeden servo açılmaz. 
- Ø2,8 nominal prob 0,62 mm grid-düzeltilmiş radyal rezerv gösterdi; bu gerçek 10 iletken demetin Ø2,8 olduğu anlamına gelmez. Çap, kılıf ve koruma burcu dahil ölç. Büyükse dock/baş geçişi yeniden tasarlanır veya hoparlör gövdeye taşınır. Z77 sonrası dar rota tek tek dallar içindir. Akım ve voltaj düşümünü ölçmeden ince tel seçme.

## 4. Güç ve test (önce pilsiz)
1. Servo, amp ve LiPo bağlantısız; C3 yalnız USB, OLED/TTP/MIC 3V3 çıkışından (kart regülatörünün kapasitesi doğrulandıktan sonra). GND süreklilik ve kısa devre, hiçbir 5 V GPIO'ya uygulanmaz. OLED adresi ve sensör testi.
2. Harici 4,8–5 V regüle, akım sınırlamalı kaynak → MAX ve servis anahtarı/fuse üzerinden servo; C3 USB ile ayrı + hat. Yalnız ortak GND; iki kaynağın +5 V hatlarını birleştirme. MAX bypass 10 µF ve 0,1 µF yakınında; kablo, sigorta ve kaynağı ölçülen servo çiftinin tepe akımı + amp tepe akımına göre seç. Sınır aşımı/brownout/ısınma olduğunda kapat. USB bağlıyken diğer 5 V'yi C3 VBUS'a verme.
3. MINO_V04=1, MINO_NECK_ARMED=0; yerel USB CDC. GPIO20/21 UART0 ile ortak; GPIO21 motor devresi fiziksel olarak açık bırakılır (boot darbesi riski). Motor için uygun 3,3 V logic-level N-MOSFET, 100Ω gate, 100kΩ gate pull-down, anma voltajına uygun güç ve flyback diyot. Motor pozitifine diyot katodu. Kablo çıkışı ve akım ölçülmeden etkinleştirme.
4. OLED, mikrofon ve amp düşük ses, sonra hoparlör geri besleme. I2S tek çevrebirim: yarım dupleks yazılımı; dinleme ve konuşma sırayla. C3 antenini ve güç modüllerini RF testine tabi tut (Wi-Fi RSSI/BLE mesafe, gövde açık ve kapalı). Gerekirse C3'ü daha boş yere/portu kısa uzatma ile yönlendir.
5. LiPo etiketi 3,7 V / 1000 mAh. Fotoğraf kesin şarj/boost modelini, hücre C oranını, koruma veya izin verilen şarj akımını vermiyor. B+/B−, OUT+/− kartların hangisine ait olduğu ölçü ve şemayla doğrulanır. Kartlar doğrudan bağlanmaz. Güç yolu/şarj sırasında yük ayrımı, ters besleme, aşırı akım/ısı ve deşarj koruması doğrulanmadan batarya takma. Yüksek servo tepe akımı nedeniyle 1000 mAh tek hücrenin yeterli olduğu varsayılmaz. Hücreye baskı, sivri vida veya kür/ısıyla temas yok. İlk prototip dış 5 V ile çalışır.
6. Gerçek kablo ile açık gövde, motorlar yüksüz/kapalı iken sürtünme, konektör çekilmesi, mandal ve tüm elle hareket sınırları. Ardından önceki boyun kılavuzundaki güvenlik/kalibrasyon. 

## 5. Sonuç
5 yeni STL kapalı/tek solid; yeni raf 44 parçaya karşı, 6 M2 pilot + 4 geçiş; değişen güç rafı/parça konumları 220 çift, 4 rack erişim probu ve 2 gövde giriş yolu. Nötr CAD kontrolünde çakışma örneklenmedi. Üretim köprüsünün önceki bilinen alet erişim problemi bu eklentiyle çözülmez. Gerçek PCB/usb/horn, klips, kablo demeti, akustik, güç, RF, yük, dinamik kablo ve termal testler açık. Bu eklenti güvenli batarya devresi veya motorlu üretim kabulü değildir.

Kaynaklar: [Espressif anten kılavuzu](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c3/pcb-layout-design.html), [native USB GPIO](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/api-guides/jtag-debugging/configure-builtin-jtag.html), [MAX98357A veri sayfası](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX98357A-MAX98357B.pdf).

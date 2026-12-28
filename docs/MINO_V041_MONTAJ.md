# MINO v0.4.1 OVAL | üretim ve montaj rehberi

**Deneysel ön seri.** Bu belgede verilen delik koordinatları nominal CAD ölçüleridir. Dış oval form v0.4'ten korunmuştur. Yeni iç bağlantılar ve servis için bölünmüş gövde eklenmiştir. Baskı, dişli yükü, gerçek modül ve LiPo/şarj, cihaz üzerinde test edilmemiştir. Önce açık gövde ve yüksüz test; hareket güvenli varsayılan kapalı.

[Ölçülü teknik paftalar (7, A3)](../mechanical/v04/technical/MINO_V041_Teknik_Resimler.pdf) · [Görselli montaj PDF](../mechanical/v04/technical/MINO_V041_Montaj_Kilavuzu.pdf) · [Düzenlenebilir CAD ve STL](../mechanical/v04/) · [Firmware](MINO_V04_OVAL.md)

## 1. Parça ve baskı hazırlığı
- Gövde: body_front.stl + body_rear.stl (servis için ayrılan alternatif), body.stl yalnız birleşik referans; ikisini aynı anda kullanma. Alt kapak floor, dekoratif base_rim, tray ve servo_deck birer. bearing_bridge iki yatak taşıyıcısı tek STL'de. carrier, dock_male, dock_female ve latch kuponu ayrı. collar dekoratif esnek körük; yük taşımaz.
- Baş: Bas_on_prototip_MIKROFON, Bas_arka_YAN_IZGARA_PROTOTIP, OLED_sol/sag_adaptor, Pleksi_3mm_Formlu_REFERANS (yalnız referans, asıl parça lazer+form). Alternatif arka kapak ızgarasızdır, hoparlör varsa ızgaralıyı kullan.
- Gear_test.stl yaklaşık bevel, 7 eş dişli gerekir; önce 2 adet ve mesh_fixture ile fiziksel temas doğrula. 7 adet 3×7×3 mm rulman/burç zarfı, Ø3 çelik şaftlar, şaft tutucular ve gerçek SG90 horn/kaplinleri. Dişli başına 16 diş, nominal modül 0,8; gerçek konik diş geometrisi sertifikalı değildir.
- Baş PCB ölçülerini, OLED delik merkezlerini, hoparlör dış çap/kalınlığı, INMP441 port ofseti, TTP223 elektrot kalınlığı, SG90 kulak ve spline, USB ve şarj kartını kumpasla ölç. Kartların kablo ve konnektör payını ekle. Fotoğraf yalnız tahmini zarflar sağlar.
- Kuponu önce aynı baskı malzemesi/ayarlarıyla bas. M2 pilot Ø1,7, geçiş Ø2,4; anahtar 12×8 cep 14×10 (1,0 mm/yan); 13,2×9,2 alternatif kontrollü fit kuponu (0,6 mm/yan). Ölçüleri 0,4 mm genleşme/baskı farkını dikkate alarak doğrula. FDM/SLA malzemesi ve kür yük dayanımını üreticiye göre seç; olağan kırılgan reçineyi çalışan dişli/mandalın güvenli malzemesi sayma. Kabuğun yüzünü destek ve zımpara ile temizle, delikleri zorlamadan çapak al.

**Elektronik eklentisi:** [yeni kart rafı, konnektörler ve güç katları](../mechanical/v04/electronics/README.md). Bu eklentiyi kullanırken aşağıdaki eski tray ve charger/boost/coin koordinatları yerine eklentinin koordinatları geçerlidir; dış kabuk ve servo deck değişmez.

## 2. Alt gövde: vida ve servis birleşimi (TR-02, TR-05, TR-06, TR-07)
- Kabuğun X ekseni sağ-sol, +Y ön, Z yukarı. Yeni ön ve arka yarım kabuğu raf ve mekanik taşıyıcılar çevresine kuru oturt. Birleşik body.stl mevcut elektronik raf ve servo taşıyıcı için servis montaj parçası değildir.
- Kabuğun birleşim kenarındaki iki M2 erişimi: X=±35,3, Z=17, eksen Y. Arka yarıda Ø4,4 baş cebi, Ø2,4 geçiş; ön yarıda Ø1,7 pilot. Arka taraftan vidayı tak. M2×8 alçak baş yalnız aday: cep/baş ve gerçek diş boyu kumpasla kontrol edilir. Dikiş, vida diş tutunması ve yük fiziksel doğrulanmadı. 0,2 mm gridte iki yarının radial takılma yolu sayısal kontrolden geçti. Kabuğu rastgele kalıcı yapıştırma; bakım için vida tercih edilir.
- Alt dört M2 ekseni X=±25,5, Y=±15,5. Floor geçiş Ø2,4, gövde pilot Ø1,7, base_rim vida başı erişim Ø4,8. Alt kapak 61,2×51,2 ve 63,2×53,2 omuz nominal 1 mm/yan. Vidalar alt erişimden; M2×6 yalnız aday. Raf ve alt vidaların uçları aynı eksende karşılaşmamalı; kısa bağımsız vidalar ölçülür. Turkuaz şerit kabuğa dekoratif, yük yolu değildir. Henüz gerçek vida boyu yok: alt paketin toplam kalınlığı, pilot sonu ve pil boşluğu ölçülür.
- Tray (Z=11,5) dört Ø2,4 deliği, elektronik kolon/izole standoff ile yerleştirilir. Pil yalnız rezerv alanda; hücreyi kabuk/vida ile sıkıştırma, delme veya yapıştırıcı/ısıya maruz bırakma. C3 ve MAX rezerv merkez Z=17,5; şarj Z=26, boost Z=37. Modüller izole standoff, uygun vidalı klips veya sökülebilir yalıtkan taşıyıcıyla. Gerçek PCB delikleri ölçülmeden CAD'de kesin değildir.
- Servo_deck Z=41,5; servo merkez X=±25,5. Slotlar Ø2,4, merkez Y=±16,7; kulaklar farklıysa taşıyıcıyı uyarla. Gövde yarımlarını kapatmadan deck/bridge gerçek vida ve desteklerini kuru prova et. Aktarma yükü yalnız kabuğa veya servo spline'a verilmez.

## 3. Diferansiyel / gizli boyun (TR-03)
1. Mesh_fixture ile 90° diş çifti: milleri ve rulmanları yerleştir, elle tüm hareket boyunca diş teması, eksen ve backlash kontrolü. Sıkışırsa baskı profili/dişliyi değiştir; sıfır dijital çakışma yetmez.
2. İki servo gövdede dik, sağ/sol simetrik. Horn takmadan USB seri üzerinden merkez kontrolü; motor besleme kapalıyken elle mekanik nötr. Her yana 90° iki dişli aktarma; ortada üç konik dişli. Toplam yedi dişli.
3. Bearing_bridge merkezleri X=±14,2 ve ±31,1, Z=53. Girişlerde dört yatak. Bridge M2 geçişleri Ø2,4, X aynı, Y=−10,5; deck/ayrı metal taşıyıcıyla eşleme ve vida erişimi fiziksel ölçü ister. Carrier iki yatay X=±10,9 ve bir üst merkez yatağıyla desteklenir. 7,25 mm yatak cepleri, 7 mm dış çap yatak; yalnız sürtünmeye güvenme, mekanik tutucu şart.
4. Ø3 mil, rulmanlar, gerçek servo kaplinleri, axial spacer/tutucu ve sabit şaft düzlüğünü ölç. Servo spline ölçülmeden rastgele adaptör basma. Kablo ve şaft güçlerini ayır. Çıkış şaftı carrier içinden yükselir; dock_male Ø3,2 mil kanalı, çapraz Ø2,4 geçiş. Metal tutucuyu güvenli şekilde yerleştir.
5. Anahtar 12×8×2,9 mm (erkek), cep 14×10×3,9 (dişi), X=±10 iki Ø2,4 geçiş; baş alt pilotlarıyla hizala. Baş için iki M2 vida. Mandal tırnağı yalnız tutucu prototip; dişli yükü taşımaz. Yüksüz fiziksel sabitleme ve emniyet yoksa başı motorla hareket ettirme.
6. Normalleştirilmiş L=P+Y, R=P−Y; aynı yönde pitch, zıt yönde yaw. Fiziksel işaretleri ayrı belirle. Baş düşmeyecek şekilde destekle; hareket etmeden kablo ve parmak açıklığı. Baş nötr konumda 98 mm lokal merkez; baş/gövde sayısal açıklığı ideal hareket içindir.

## 4. Baş: sökülebilir kapak, ekran ve ses (TR-04, TR-06)
- Pleksi kesim/form ve optik test tamamlandıktan sonra sadece çerçevenin kavisli destek dudağına ince, optik uyumlu, sökülebilir ekran bandı (0,3 mm nominal). OLED camına yapıştırma; bant aktif alan ve mikrofon deliğini kapatmaz.
- OLED adaptör: 4× Ø1,7 baş pilotu, X=±20,5, lokal Y=±13 (41×26 merkezler). Adaptörlerde Ø2,4 geçiş slotu. OLED kartı 32×35,5×4,1; gerçek PCB delikleri ve aktif alan kayıklığı ölçülür. Adaptörü pilotlara M2 ile; PCB'yi yalıtkan standoff ile adaptöre. Vidaları cama ve karta değdirmeden boyu ölç.
- Baş alt bağlantısı: X=±10, lokal Z=0; eksen Y. İki Ø1,7 pilot, dişi boyun pabucu iki Ø2,4 geçiş. Kablo Ø5,5, X=0/Z=−8,7 ayrı. 8 esnek iletken (3V3, GND, SDA, SCL, TTP OUT, BCLK, WS, SD), başta hoparlör varsa iki ayrı SPK iletkeni. Kablo deliğini çapaktan temizle, keskin kenardan koru.
- INMP441: ön üst merkez Ø2 port (X=0,Y=22); gerçek modül akustik portunu kısa sızdırmaz kanal ile eşleştir. Port üzerine yapıştırıcı yok. TTP223 tepeye yakın, elektrotun plastiği algıladığını test et; yalıtkan ince bant/ölçüye göre taşıyıcı. Port/elektrot ve konektörler için servis erişimi bırak.
- Hoparlör: 4Ω 3W, baş arka merkez, iki yan menfez. Y kanal 50 mm genişlikte Ø20×5 mm varsayım, gerçek hoparlör ve conta/reçete ölçülmedikçe sadece örnek. Akustik arka hacmi, titreşim izolasyonu ve menfezleri kontrol et. Mikrofonu hoparlör geri beslemesinden ayır.
- Arka kapak ön kabuğa geçme kılavuzuyla girer ve arkadan dört M2 vida ile sökülebilir. Lokal X=±26,7, Y=±12,5 (53,4×25 mm), Z ekseni boyunca: Ø4,4 baş cebi lokal Z=8,25, Ø2,4 geçiş Z=4,25; Ø1,7 ön pilot Z=4…−2. M2×8 aday, nominal diş tutunması 3,75 mm. Vida başı/ucu ölç ve sıkıştırmadan bağla. Geçme yolu ve vida eksenleri 0,2 mm gridte statik kontrol edildi; gerçek malzeme ve diş tutunması fiziksel doğrulanmadı. Mandalın emniyeti ve sökülebilirliği ayrı doğrulanır; yapıştırıcıyla kapak sabitlenmez.

## 5. Kavisli pleksi ve alt LED (TR-05)
- 2,8–3,0 mm siyah levhayı yanan OLED önünde test et. Opak siyah ışık geçirmiyorsa gözler görünmez; uygun füme optik PMMA kullan. OLED kendi renk tipine bağlıdır. Şarj LED'i için ayrı geçirgen/frosted malzeme.
- DXF veya SVG'den yalnız birini kes: Yuz_OVAL_58x38_R14_TASLAK; alt LED 24×4 R2. Ölçek 1:1 mm; kerf telafisi yok. Lazer cihazı için uygunluğu, malzemenin PMMA olduğunu ve egzozu doğrula; bilinmeyen plastik/PVC kesme. Kapalı gözetimli cihaz.
- Erkek ana model 68×48×20, R48,5 temas (3 mm için); 2,8 mm için R48,6. R50 orta, R51,5 dış. 58 mm yatay yay; dikeyde büküm yok. Standart PLA/PETG/SLA kalıp sıcak PMMA ile güvenli kabul edilmez. Sadece üretici onaylı ısı/yük dayanımlı takım ya da basılan ana modelden hazırlanan uygun takım. Kontrollü üretici şekillendirme talimatı, koruyucu donanım ve havalandırma; gövde ve elektronikleri ısıtma alanına sokma. Alev kullanma.
- Soğuyan parçayı R51,5 mastarla kıyasla; geri yaylanma/kerf/genleşme testini artık parçayla yap. Kavisli dudağa bandı uygula, aktif alanın taşmadığını test et. Alt LED penceresi 26×6 kabuk açıklığı, 24×4 insert; ayrı güvenli optik tutucu/çerçeve gerekir. Şarj kartının LED'lerini ışık kanalı ile göster; şema olmadan C3'e bağlama.

## 6. Elektronik bağlantı ve yazılım
Önce pil/şarj modülleri, motorlar ve hoparlör bağlı DEĞİL. USB-native C3, OLED ve dokunma ile başla. Harici 4,8–5 V regüle akım sınırlı kaynak servo ve MAX98357A için, ortak GND. ESP32 regülatöründen beslemeyin. USB 5 V ile harici 5 V'yi gelişigüzel birleştirme. Amp SPK± iki ucu yüzer, GND'ye bağlama. GPIO20/UART RX, GPIO21/UART TX; native USB CDC, harici USB-UART bağlı olmadığını doğrula. Titreşim N-MOSFET + diyot, gate 100Ω seri/100kΩ pull-down, fiziksel besleme jumper'ı kapalı. Gerçek motor gerilim-akımına göre besle. LiPo, şarj ve boost akım/termal/koruma şemaları doğrulanmadan bağlanmaz.

| Modül | Hatlar |
|---|---|
| OLED SH1106 (ya da gerçek kontrolcü) | SDA GPIO4, SCL GPIO5, 3V3/GND; 0x3C/3D |
| INMP441 | BCLK6, WS7, SD3, L/R GND (sol), 3V3/GND |
| MAX98357A | BCLK6, WS7, DIN10, harici 5V/GND; SPK+/- |
| TTP223 | OUT1, 3V3/GND |
| SG90 sol / sağ | PWM0 / PWM20, harici 4,8–5V/GND |
| Titreşim MOSFET | gate21, varsayılan kapalı |

Arduino IDE ESP32C3 Dev Module, Arduino-ESP32 3.3.5, native USB CDC On Boot, 4 MB ve Huge APP (kart gerçek flash kapasitesi doğrulandıysa). Config: MINO_V04=1, MINO_OLED_SH1106=1 (sürücü gerçekse), MINO_NECK_ARMED=0. Yalnız bir I2S çevrebirimi ile yarım dupleks; INMP441 dinleme, MAX98357A yanıt sırasıyla. 16 kHz, 32 bit iki slot (BCLK 1,024 MHz). Amp underrun'da sessizlik; gerçek kartta osiloskop ve işitme kontrolü şart.

## 7. Sıralı kabul ve devreye alma
1. Açık gövdede akım sınırlı USB, OLED adres ve ekran; TTP223 dokunma; seri 115200, `cmd gozkirp`. `rms` ile sessizlik/konuşma; düşük `volume 20`, `cmd merhaba`, ardından mikrofonun yeniden başladığını doğrula.
2. `stats` ile heap/brownout, sıcaklık ve akım. Ses modelini gerçek ortamda Türkçe örneklerle eğit; fabrika modeli boş, sentetik sınıflandırma insan konuşması değildir. Android önceki APK ve BLE/Wi-Fi gerçek telefonla yeniden denenmeli.
3. Hornlar sökülü, harici güç kesilebilecek durumda. Servo ve dişli yönlerini ayrı düşük hareketle kontrol et; fiziksel durdurucu, metal tutucu, minimum açıklık ve baş yükünü doğrula. Ancak sonra MINO_NECK_ARMED=1. `neck status`, `neck center`, `neck jog 2 0`, `neck jog 0 2`. Yerel USB, başlangıç P±8/Y±15/motor ±20; PWM boşta kesilebilir, düşmeyecek mekanik destek şart.
4. Tüm hareket sınırlarında elle test. Kabloları, mandalı, hoparlör ve kartları sıkıştırmadan kapat; iki yanda ve alt dört vida ile dört baş arka vidasının erişimi, baş çıkarılma ve güç kesme. Dişli ve rulman yük/ömür, sıcak PMMA, LiPo/şarj, tam baş/aksesuar montajı, telefon ve gerçek Türkçe ses verisi henüz fiziksel doğrulanmadı.

**Kontrol kaydı:** [host ve gerçek derleme](../tests/DOGRULAMA_V041.md), [mekanik nötr geometri](../mechanical/v04/tests/MONTAJ_V04.txt). Bulgular v0.4.1 değişiklik listesinde. Dijital doğrulama son kullanıcı kabul testi değildir.

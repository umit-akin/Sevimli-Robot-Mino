# Mino — boyun, saatli uyku ve çift titreşim kaynak yaması

31 Aralık 2026. Mevcut v0.9.4 yayınını, APK bağlantısını, QR kodunu ve stok STL'leri değiştirmez. Bu bir kaynak yamasıdır; fiziksel robot kabulü henüz yapılmamıştır.

## 1. Baş hareketi ve kapanış

Orijinal model ±10° yazılım sınırı ve yaklaşık ±13° fiziksel durdurucu kullanır; veda sahnesi 6° öne eğilirdi. 22° denemesinde OLED kartı, sağ adaptör ve flex boyunla çakışma görüldüğünden bu değer reddedildi. Yalnızca durdurucuyu kesmek veya servo darbesini büyütmek güvenli değildir.

| | Stok baskı | Yeni geniş boyun takımı |
|---|---:|---:|
| Sağ-sol çalışma sınırı | ±25° | ±25° |
| Öne/arkaya tilt komut sınırı | ±10° | ±15° |
| Veda eğimi | +9° | +14° |
| CAD çakışmasız tilt taraması | ±12° (mevcut) | ±17° |
| Fiziksel durdurucu CAD deneyi | ±14,5° | ±18,5° |

**Bir takım olarak değiştirilecek 4 parça:** [bas_on.stl](../mekanik/STL_genis_boyun/bas_on.stl), [bas_arka.stl](../mekanik/STL_genis_boyun/bas_arka.stl) (veya [ızgarasız arka](../mekanik/STL_genis_boyun/bas_arka_izgarasiz.stl)), [oled_adaptor_sag.stl](../mekanik/STL_genis_boyun/oled_adaptor_sag.stl) ve [boyun_flex.stl](../mekanik/STL_genis_boyun/boyun_flex.stl) (TPU). Direk, servo tutucu, sol OLED adaptörü, vizör, gövde ve dönme tablası aynı kalır. İki kabuktaki direk ağzı genişletildi, sağ OLED rayının iç ucu kısaltıldı, flex tepe 1,8 mm alçaltıldı. Görünen boşluk biraz artar (CAD 1,15–2,76 mm). Mekanik durdurucu kaldırılmadı.

1. Önce beslemeyi ayır; servo boynuzunu eksenden sök ve yeni takımın elle serbest hareketini dene. OLED lehimleri, kablo gevşekliği, flex ve aksesuarlarla her iki yönde kontrol et. Durdurucuyu motorla zorlama.
2. [Montaj kılavuzundaki](MONTAJ.md) kalibrasyonu önce kafasız yap. SG90 klonunda komut açıları gerçek derece olmayabilir. 10° jog yapıp ölç ve terslik/trim ayarını doğrula.
3. Stok parçalarla **MINO_WIDE_TILT=0**. Yalnız bütün yeni takım uygunsa ve gerçek kalibrasyon yapıldıysa 1; önce `neck jog 5 0`, sonra 10, 12, 15 ve negatif değerleri küçük adımlarla sınayıp sürtünme, ses, akım ve sıcaklığı kontrol et. Pan sınırlarını da birlikte dene. Arıza veya temas varsa enerjiyi kes ve eski profile dön.
4. Kapanışta önce kaydeder, eğilir, el sallar ve sonra merkeze döner; sinyal kesilir. Enerjisizken başın eğik konumda kalması garanti edilemez (pasif park mekanizması gerekir).

Seri monitörde `kapan` veya `off`, uygulamada Kapat, 4 saniye dokunma mevcut vedayı çalıştırır. Sesli "kapan" için isteğe bağlı `MINO_KAPAN_OZEL2=1`: önce eski özel2 verisini `forget ozel2` ile sil, `teach ozel2` ile kendi sesinden en az üç temiz örnek öğret; sonra özel2'yi kapanışa ayıran ayarla derle. Yalnız öğrenmenin açıldığı evrede kullanılabilir. Yanlış tanımayı kontrol et; eski özel2 eşlemesinin yerini alır. Varsayılan 0, mevcut STOP/dur anlamı değişmez.

## 2. Uyku ve dijital saat

- 3 dakika etkileşimsizlik, telefon bağlantısı kesilmesi veya Uyu komutu: 4,2 saniyelik esneme/uyku animasyonu, merkezleme ve servo PWM çıkışlarının durması, titreşim iptali, ekranın dijital saate geçmesi.
- Telefon gerçek robota Bluetooth/Wi-Fi ile bağlanınca yerel saati `clock HHMMSS` komutuyla gönderir; 30 saniyede bir yeniler. PIN koruması ve mevcut gerçek OLED görüntü eşitlemesi korunur. Saat mesajı veya ping tek başına uyanma ya da gelişim etkileşimi sayılmaz.
- Telefon bağlantısı yokken saat ESP32'nin çalışma süresiyle ilerler; elektrik kesilirse saat bilinmez ve `--:--` gösterilir. Gerçek RTC yok; uzun bağlantısız sürede sapabilir. Saat düşük kontrastta ve dakika bazında yeri değişerek gösterilir; OLED yaşlanmasını tamamen engellemez.
- Tek kafa dokunuşu, mevcut sesli uyanma veya uygulamanın gerçek robot bağlantısını yeniden kurması uyandırır. Uygulama ön plana gelince önceki BLE/Wi-Fi oturumunu yeniden kurmayı dener; PIN saklanmışsa sonraki açılışta da son gerçek bağlantıyı deneyebilir. Bağlantı yoksa veya kullanıcı Sanal Mino'yu seçtiyse fiziksel robot uyanamaz.
- Uyku, fiziksel servo besleme hattını kesmez: PWM sinyali kapatılır, motor sürücü girişleri LOW olur. Servoda kalan bekleme akımı donanıma bağlıdır. Tam elektriksel motor kesme istenirse ayrı, doğrulanmış yük anahtarı gerekir. Tam kapatmada ekran da kapanır.

## 3. İki adet 10×3 mm, 3 V coin titreşim motoru

**Önerilen konum: taban, hoparlörün iki yanı.** Kafa veya servo tutucusuna takmamak; daha düşük ağırlık merkezi, simetrik yük, servo yatağına daha az doğrudan titreşim. CAD koordinatları taban merkezi (0,0), motor merkezleri X = −22,4 ve +22,4 mm; Y = 0, içe bakan yüz üstünde. Her bir yuva 13,6 mm dış çap; yatak 10,6 mm; kablo çıkışı genişletilmiş. 0,8 mm taban, motorun üstü açık.

- Mevcut baskıyı korumak için [titresim_yuvasi_x2.stl](../mekanik/STL_titresim/titresim_yuvasi_x2.stl) dosyasını **iki adet** PETG bas. Tabanın iç yüzüne ince, kuvvetli çift taraflı bantla yapıştır; hareketi sönümleyen kalın köpük kullanma. Motoru yuvaya elektriksel yalıtımlı sabitleme bandıyla tut; ezme, delme, üzerindeki motor etiketini sökme.
- Yeni baskı istersen [taban_titresim.stl](../mekanik/STL_titresim/taban_titresim.stl) iki yuva bütünleşik; stok tabanla aynı vida ve hoparlör bölgelerini kullanır. İki seçeneği aynı anda kullanma.
- MX1508 için sol yedek dikey plaket oluğu adaydır. Modülün verilen zarfı 24,7×21×7 mm, gövde içinde CAD olarak sığar. 1,6 mm yalıtkan plaket, yalıtkan mesafe parçası ve bağla sabitle; lehimler şasiye/karta değmesin. Lehim, konektör ve kablo bükümü CAD zarfına dahil değildir; gerçek ölçüyle doğrula. Motor kablolarını hareketli boyundan ve mikrofon hattından uzak tut, sabitleme payı bırak.

Montaj sonrası düz, kaymaz yüzeyde önce tek motor ve kısa darbe, sonra iki motor. Bacağını sürüklemesi, kayması, devrilmeye yaklaşması, kablo sıyrılması, ses paraziti, vida gevşemesi veya servo sarsıntısı varsa hemen kapat. Dört taban ayağı sağlam olsun. Motor kütlesi, eksantrik kuvvet ve zemin sürtünmesi bilinmediğinden devrilmeme garantisi verilemez; fiziksel deney şart.

### MX1508 bağlantısı (fotoğraftaki kart)

[Alternatif parça listesi (CSV)](../elektronik/titresim_mx1508.csv). Stok tek MOSFET devresinin yerine kullanılır; mevcut güç bütçesi bu çift motoru kapsamaz. Aynı 5 V adaptörden ayrı 3 V regülatör beslenecekse toplam kalkış akımı, adaptör kapasitesi, kablo ve sigorta payı yeniden doğrulanmalıdır.

[Direnc.net'teki MX1508 kartı](https://www.direnc.net/mx1508-dc-motor-surucu-modulu-l298-mini) iki DC motor kanalı içerir; 1,8–7 V kontrol girişi belirtilmiştir. Fotoğraftaki entegre MX1508'dir, L298N değildir. Aynı isim altında farklı kartlar satılabildiğinden kartın işaretlerini karşılaştır.

| MX1508 terminali | Bağlantı |
|---|---|
| + | Akım kapasitesi ölçülmüş ayrı, regüle 3,0 V motor beslemesi. 5 V bağlama. |
| − | Motor regülatörü GND; ESP32 GND ile ortak |
| IN1, IN3 | ESP32-C3 GPIO21 ortak kontrol, her girişte 10 kΩ GND'ye pull-down |
| IN2, IN4 | GND (tek yönde titreşim; açık bırakma) |
| MOTOR-A | Motor 1 iki kablosu |
| MOTOR-B | Motor 2 iki kablosu |

Motorların her ikisi kendi kanalına bağlanır; iki çıkışı birbirine bağlama. ESP32 GPIO'sundan veya C3 kartının 3V3 pininden motor besleme. İki motorun toplam kalkış akımını ölç, regülatörü ve kabloları buna göre seç. Kartın 3 V'ta güvenilir çalışmasını ve motor uçlarında nominal 3 V'u aşmadığını doğrula; gerilim düşümü varsa beslemeyi rastgele artırma. MOTOR-A/MOTOR-B çıkışlarında harici 5 V veya GND bağlantısı yapma. Motor üreticisinin çalışma/tepe akımı sınırına uy.

**GPIO21 açılışta UART0 TX işlevini de görebilir.** USB CDC On Boot Enabled zorunlu; pull-down, aktif UART sürüşüne karşı garanti değildir. Sürücü motor beslemesini ilk deneyde fiziksel olarak ayır. Osiloskop/lojik analizörle açılıştaki çıkışı, reset ve yükleme durumunu kontrol et. İstenmeyen darbeler varsa motor beslemesini ayrı anahtarla ayır veya varsayılan kapalı, gecikmeli donanım kilidi tasarla ve tekrar doğrula. Doğrulanmadan motorları enerjilendirme. Sürücü beslemesi yakınında uygun bypass ve toplu kondansatör kullan; modülde mevcut olanların bağlantısını kontrol et.

### Yazılım desenleri

`MINO_HAPTIC=0` varsayılan kalır. Devre doğruysa `MINO_HAPTIC=1` ile derle; iki kanal aynı anda (bağımsız genlik kontrolü yok). Seri monitörde `haptic test` tek 60 ms deneme verir, yalnız açık ve uyanık durumdayken çalışır.

| Durum | Desen |
|---|---|
| Açılış zili (sessiz mod dahil) | 2 × 110 ms, 160 ms ara |
| Mutlu, kahkaha, sevgi, yıldız göz | 2 × 85 ms, 130 ms ara |
| Kızgın | 3 × 145 ms, 110 ms ara |
| Dikkat çekme (100 sn sonrası ilk oyuncu bekleme jestinde) | 2 × 70 ms, 170 ms ara |
| Uyku, durma, kapanış | Titreşim iptal/RUN LOW |

Darbeler 250 ms, en çok üç darbe, en az 100 ms ara; yeni desenlerin başlangıcı arasında en az 1,6 saniye. Mikrofon motor titreşimi sırasında ve kısa süre sonrasında ses kaydı yapmaz. Bu süre sınırı donanımsal watchdog değildir; gerçek motorda ısınma/akıma göre kısalt. Titreşim çok yüksekse yazılımdaki süreyi azalt; besleme gerilimini artırma.

## 4. Denetim ve yeniden üretme

```sh
python araclar/stl_uret.py --genis --referans gecici/genis
python testler/mekanik_denetim.py gecici/genis --genis --bolum ag
python testler/mekanik_denetim.py gecici/genis --genis --bolum hareket
python testler/mekanik_denetim.py gecici/genis --genis --arka-duz --bolum hareket
python testler/mekanik_denetim.py gecici/genis --genis --bolum aksesuar
python araclar/stl_uret.py --titresim --referans gecici/titresim
python testler/titresim_mekanik_denetimi.py gecici/genis gecici/titresim
python testler/run_tests.py protokol uygulama yuz ekran ekran_arayuz boyun0 boyun1 boyun2 titresim_genis cdc
```

Yerel OpenSCAD/VTK denetimleri: geniş takımın baskı ağları kapalı ve referansla eş; 35 tilt pozu × 77 parça çifti, birleşik pan/tilt 25 poz × 6 çift, hem ızgaralı hem düz arka kapakta geçer. Durdurucu ±18,5° deneyinde direk kabuğa dayanır; fiziksel test zorunlu. Aksesuar 230 durum geçti. Yuva/motor ve sürücü çakışma karşılaştırmalarında CAD zarfı sığdı. Bilgisayar firmware testlerinde gece yarısı, millis taşması, süreli dijital saat, uzun uyku, dokunma, titreşim darbe sınırı ve iptali kontrol edildi.

### GitHub Actions denetimi

[25. denetim çalışması](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/52951607132):

- Yazılım: 26/26 grup geçti; elektronik ve belge denetimi başarılı.
- ESP32-C3: 5/5 profil (varsayılan, pan, pan+tilt+titresim, geniş boyun+titresim+özel2 kapan ve SSD1306). Flash %52, sabit RAM %32; kaynak uyarısı 0.
- Android: Debug APK derlendi, gömülü WebAssembly aynı firmware kaynağıyla derlendi ve yaşam/profil denetimi geçti. [Test derlemesi ve denetim dosyaları](https://github.com/umit-akin/Sevimli-Robot-Mino/actions/runs/52951607132). Bu, yeni imzalı bir Releases APK'sı değildir; mevcut kurulumu kaldırma.
- Mekanik: stok ve geniş takımın hareket, çarpışma, ağ ve titreşim montajı denetimleri bu çalışma sayfasından izlenebilir. **Henüz gerçek robot veya titreşim motorunda fiziksel yük, sıcaklık, akım, devrilme ve kablo testi yapılmadı.** Bu nedenle isteğe bağlı donanım ayarları kapalı kalır.

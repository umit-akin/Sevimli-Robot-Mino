# Denetim raporu: v0.8.0

Tarih: 29.12.2026. v0.8.0'da robotun yazılımı, Android uygulaması ve belgeler değişti; yazılım denetimleri genişletildi ve baştan yapıldı. Elektronik ve mekanik v0.7.0 ile aynı. Parçalar v0.6.0 ile aynı olduğu için mekanik sonuçlar o sürümdendir. Hepsi bilgisayarda yapıldı; **basılmış parça veya kurulmuş devre üzerinde hiçbir ölçüm yok**.
Her denetim projedeki bir betiktir ve yeniden çalıştırılabilir.

| Denetim | Betik | Sonuç |
|---|---|---|
| 1. Elektronik ve güç | `testler/elektronik_denetim.py` | Geçti, 73 kontrol |
| 2a. Yazılım davranışı | `testler/run_tests.py` | Geçti, 17 grup |
| 2b. Gerçek ESP32-C3 derlemesi | `testler/derleme_denetimi.py` | Geçti, 4 yapı, 0 uyarı |
| 2c. Robot ve uygulama eşitliği | `testler/esitleme/` | Geçti, en zayıf grup %99,89 ([ayrıntı](ESITLEME.md)) |
| 3a. Mekanik | `testler/mekanik_denetim.py` | Geçti, 167 kontrol |
| 3b. Belge tutarlılığı | `testler/belge_denetimi.py` | Geçti, 87 kontrol |
| Denetimlerin sınanması | `testler/denetim_sinama.py` | Geçti, 30/30 hata yakalandı; eşitlik denetimlerinde 14 hatanın 14'ü yakalandı |

## 1. Elektronik ve güç

- Yazılımdaki 10 pin, bağlantı tablosuyla aynı. Açılış ve USB pinleri boş, hiçbir pin iki işe bağlı değil.
- C3'e sinyal veren her modül 3,3 V'tan besleniyor. Servo ve amplifikatör C3 üzerinden beslenmiyor.
- Adaptör 3000 mA: tipik 457 mA, bütün tepeler aynı anda olursa 2483 mA.
- Servo sigortası: iki servo kilitlenirse 1400 mA geçer, sigortanın tutma akımı 1100 mA; uzun kilitlenmede keser.
- Elektronik sigortası: en kötü durumda 1083 mA, tutma akımı 1100 mA. **Pay dar.** Yüksek seste sigorta ısınıyorsa sesi kıs.
- C1 kondansatörü servo kalkışında gerilimi 0,70 V'tan fazla düşürmüyor (adaptörün 1 ms geç kaldığı varsayımıyla).
- Boyundan geçen 12 tel, en dar konumda açıklığın %22'sini kaplıyor.

Akımlar üretici değerlerinden ve yaygın ölçümlerden alınmış tahminlerdir; gerçek kartta ölçülmelidir.

## 2. Yazılım

Bilgisayarda, sahte Arduino ortamıyla:

- **Programın tamamı** sahte bir kartta, sanal saatle çalıştırıldı: açılışta göz kırpma, dokunarak ders ve sınav, soru, dans, uyku, vedalı kapanış, yeniden açılış, sonra 900 rastgele işlem. Aynı deneme kart 24,8 ve 49,7 gün açık kalmış gibi de yapıldı (saat sayacının taştığı anlar). Servo sınırı aşılmadı, aynı anda iki ses kanalı açılmadı.
- Kapalıyken 700 saniye boyunca telefon ve seri komutlar denendi: ses, servo, ekran ve mikrofon hiç açılmadı.
- 26 yüz ifadesi ikişer ikişer karşılaştırıldı; en benzer ikisi 69 piksel farklı. Vedada el 17 piksel sallanıyor, 10 kez yön değiştiriyor.
- Sekiz dansın her adımında baş hedefe en az 80 ms önce varıyor. Notalar en çok 0,1 sent sapıyor.
- İlk derste 20 örnek, 4 flaş yazımı. Beş yanlış "evet"ten sonra kelimenin eski haline benzerliği 0,93.
- v0.6'dan kalan kayıt yeni yazılımda okunuyor.
- Ses özelliği bağımsız bir Fourier hesabıyla karşılaştırıldı: 3072 değerin hepsi aynı.
- Öğrenme 32 örnekten sonra da sürüyor (ortalama hata 0,06).
- Mikrofon kayması atılıyor, gürültüye uyum 0,4 sn.
- Aşama 0'da hiç servo darbesi yok. Aşama 1 ve 2'de 4000 rastgele harekette darbe ve açı sınırı aşılmadı.
- PIN denemesi 24 saatte en çok 188.
- USB CDC kapalıyken UART pinlerini kullanan yapı derlenmiyor.

Gerçek derleme (Arduino-ESP32 3.3.5, bütün uyarılar açık):

| Profil | Program belleği | RAM | Taslakta uyarı |
|---|---|---|---|
| Varsayılan: servo kapalı, SH1106 | 1.642.440 bayt (%52) | 106.012 bayt (%32) | 0 |
| Ağ açık, yalnız sağ-sol servo | 1.650.576 bayt (%52) | 106.028 bayt (%32) | 0 |
| Ağ açık, iki servo, titreşim | 1.650.906 bayt (%52) | 106.028 bayt (%32) | 0 |
| SSD1306 ekran | 1.641.852 bayt (%52) | 105.996 bayt (%32) | 0 |

Bu denetim, yalnız kodu okuyarak bulunamayan bir v0.4.1 hatasını da ortaya çıkardı: taslaktaki `network.h`, Windows'ta ESP32 çekirdeğinin `Network.h` dosyasının yerine geçiyordu (rapordaki Y14). Eski `app.cpp` aynı derleyiciyle olduğu gibi 17 hata verdi, yalnız dosya adı değişince 0.

İlk tam derlemede bir uyarı daha çıktı: `pet.h` içindeki durum metni 20 baytı aşabilir. Gerçek bir hata değildi, çünkü bozuk kayıt zaten yüklenirken reddediliyor; yine de değerler artık yazılırken de sınırlanıyor.

## 3. Mekanik ve belgeler

- **Ağ:** robotun bütün parçaları ve basılacak 36 STL (aksesuarlar dahil) kapalı, tek gövde. Baskı dosyaları denetlenen parçalarla aynı.
- **Duruş:** 376 parça çiftinde (vida, kart, servo, boynuz ve mıknatıs zarfları dahil) çarpışma yok.
- **Hareket:** pan ±29° ve tilt ±12° süpürmesinde çarpışma yok; ±33° ve ±14,5°'de parça durdurucuya dayanıyor.
- **Ağırlık:** baş yaklaşık 66 g, ağırlık merkezi eksenin 6,1 mm önünde. Aksesuarlar takılıyken de en büyük moment 0,04 kg·cm; SG90 anma değeri 1,2–1,8.
- **Bütünlük:** baş yukarı çekilince 1,7 mm sonra döner tabla gövde ağzına dayanıyor, boynuz kolu yuvasından çıkmıyor.
- **Montaj:** 11 takma yolu ve 27 tornavida erişimi açık.
- **Flex boyun:** baş ±12° eğilirken flexe değmiyor (en yakın 0,51 mm); yandan görünen aralık 0,49–0,91 mm arasında kalıyor.
- **Görünmeyen yuvalar:** yedi yuvanın üstünde dış yüzey, yuvasız biçimle aynı (fark 0,000 mm). Mıknatısın önünde en az 0,81 mm kabuk var.
- **Aksesuarlar:** 230 durumda çarpışma yok (baş ve gövde uç konumlardayken, birlikte takılabilenler dahil). Kollar yuvada ±120° çevrilince gövdeye girmiyor. Dokunma alanı ve mikrofon açık. En ağır parça 12 g.
- **Belgeler:** bağlantılar, vida sayıları, servo ölçüleri, pinler, varsayılan ayarlar, seri komutlar, kalibrasyon formülleri parça adları, aksesuar tablosu ve lisanslar kaynak dosyalarla aynı.

Çarpışma denetimi 0,12 mm'den küçük girişimi temas sayar. Mukavemet, baskı çekmesi, sürtünme, kablo sertliği ve mıknatısın gerçek çekme gücü denetlenmez.

## GitHub'daki otomatik denetimler

v0.5.0 yüklenince aynı denetimler GitHub'ın Linux makinelerinde de çalıştı:

| İş | v0.5.0 sonucu |
|---|---|
| Yazılım, elektronik ve belgeler | Geçti |
| Mekanik (parçalar orada yeniden üretildi) | Geçti |
| ESP32-C3 derlemesi, dört yapı | Geçti |
| Android uygulamasının derlenmesi | **Kaldı** |

Android işi v0.4.1'de de aynı nedenle kalıyordu (rapordaki B5). v0.5.1 bunu düzeltti ve dört iş de geçti. Güncel sonuç: [Actions sayfası](https://github.com/umit-akin/Sevimli-Robot-Mino/actions).

## Denetimlerin bulduğu ve düzeltilen hatalar

### v0.8.0 hazırlanırken

| Bulan | Sorun | Neden | Çözüm |
|---|---|---|---|
| Uygulamaya bakarken | Eğitim sayfasında kelime sayıları hiç görünmeyebiliyordu | Bilgi paketi yalnız değişince bir kez gidiyordu; kaybolursa gelmiyordu | 5 saniyede bir yinelenir |
| Canlı yayın testi | Robot yeni açılmışken boş bir paket gidebiliyordu | Kelime bilgisi hazır olmadan yollanıyordu | Hazır olana kadar beklenir |
| Uygulamaya bakarken | Telefondaki baş öne yerine arkaya eğiliyordu | Çizimde yön ters alınmıştı | Yön mekanik modelle aynı yapıldı |
| Denetimin sınanması | Eşitlik denetimleri, bilerek konan 14 hatanın 5'ini kaçırıyordu | Oran yüzlerce kolay ölçümle yükseliyordu; bazı gerçek değerler yayının kendisinden okunuyordu | Davranış denemelerinde %100 kuralı; gerçek değerler bağımsız yerden okunuyor |

### v0.7.0 hazırlanırken

| Bulan | Sorun | Neden | Çözüm |
|---|---|---|---|
| Programın tamamı | Dersten sonra söylenen ilk kelime duyulmuyordu | Bekleyen boş zaman hareketi hemen başlıyordu; baş oynarken mikrofon kapalı | Ders, dans ve menüden sonra 6 saniye kıpırdamaz |
| Programın tamamı | Sınavda bir kelime bazen eksik soruluyordu | İkinci tur, birincinin son kelimesiyle başlayınca o soru atlanıyordu | Atlanan kelime turun sonunda sorulur |
| Yüz resimleri | Bazı ifadelerde ağız siliniyor, gözyaşı gözün üstüne biniyordu | Alt göz kapağı ağızdan sonra çiziliyordu | Ağız gözlerden sonra çizilir, damlaların yeri değişti |
| Tasarım incelemesi | Baş dans adımlarına yetişemeyecekti | Ekran çizimi 20 ms'lik servo adımlarını kaçırtıyor | Kaçan adımlar telafi edilir |
| Tasarım incelemesi | Kart 24,8 gün açık kalınca, dans hiç edilmemişken dokunmak "sevdim" sayılabilirdi | Saat sayacının taşması | Karşılaştırma düzeltildi, taşma anı test ediliyor |

### v0.6.0 hazırlanırken

| Bulan | Sorun | Neden | Çözüm |
|---|---|---|---|
| Mekanik | Kolların diski gövdeye 0,46 mm giriyordu | Gövdenin yan yüzü kol hizasında hafif içbükey; yuva düz sanılmıştı | Yuvanın eğimi düzeltildi, kollara 0,3 mm pay verildi |
| Mekanik | Mıknatıs yuvasının kenarında kabuk 0,5 mm'ye iniyordu; koyu iz belli olabilirdi | Kabuk eğri, yuvanın tabanı düz | Ortadaki kabuk 1,15 mm'den 1,45 mm'ye çıktı, kenarda en az 0,81 mm kaldı |
| Taslak kontrolü | Başın yuvarlak altı braket vidasına, mıknatıs yatağı ön kabuğa giriyordu (0,45–0,58 mm) | Yeni biçim eski parçaların üstüne gelmişti | Çakışan yerler boşaltıldı |
| Gözle kontrol | Başın altında, yanda küçük kare bir delik vardı (v0.5.0'dan beri) | Braket payı kabuğu da deliyordu | Pay yalnız iç hacimle sınırlandı |

### v0.5.0 hazırlanırken

Bunlar v0.4.1'den kalma değil, yeni yapılan hatalardı. Hepsi yayından önce düzeltildi.

| Bulan | Sorun | Neden | Çözüm |
|---|---|---|---|
| Yazılım | Ses özelliği yanlış çıkıyordu | İki çerçeveyi tek FFT'ye koyarken sanal kısım sıralanmamıştı | Sıralama iki kısma da uygulandı |
| Yazılım | Hedef yolda değişince baş, yazılım sınırını aşıyordu | Fren formülü sürekli hareket içindi, hareket ise adımlı | Adımlı fren formülü |
| Mekanik | Tilt servosu yerine kaydırılamıyordu | Alt vida ayağı takma yolunun üstündeydi | Ayak kulak levhasının öbür yanına alındı |
| Mekanik | Direk arka kapağa, braket ön kabuğa ve ekrana değiyordu (0,4–1,5 mm) | Baş açıklığı ve braket payı dardı | Açıklık ve paylar büyütüldü |
| Mekanik | Braket vidasının başı kapağa 0,3 mm değiyordu | İlk denetimde vidalar yoktu; vida zarfları eklenince görüldü | Kapakta vida başına yer açıldı |
| Mekanik | Dokunma ve mikrofon kartları başın eğimli tavanına giriyordu | Kart zarfları sonradan eklendi | Kartların yeri düzeltildi |
| Mekanik | Bir vida ayağı ön kabuktan kopuktu; baskıda düşerdi | Vida taşınınca ayak ile duvar arasında 0,5 mm kaldı | Dört ayak da kaburgayla duvara bağlandı |
| Belge | Güç kartı, servo tablası takıldıktan sonra yerine giremiyordu | Montaj sırası yanlıştı | Kart artık tabladan önce takılıyor |

## Denetimler gerçekten hata yakalıyor mu?

Geçici bir kopyaya 30 hata tek tek kondu; önce hatasız kopyanın geçtiği, sonra ilgili denetimin yeni bir hata verdiği doğrulandı. Hepsi yakalandı.

- **v0.4.1'de gerçekten bulunan hatalar (9):** öğrenme yine düz yuvarlıyor; mikrofon kayması atılmıyor; ses eşiği ortama uymuyor; aşama 0'da servoya darbe gidiyor; yanlış PIN bekletmiyor; vida listesi eksik; varsayılan yazılımda servo açık; belgede servo delik aralığı 33,4 mm; pan servosu 5,4 mm kaymış.
- **v0.7.0 için eklenenler (6):** açılışta göz kırpılmıyor; dans boynun yetişemeyeceği kadar hızlı; uzun dokunma basılıyken uyutuyor; cevapsız kalan soru yine de öğretiyor; kapalıyken telefon komutları çalışıyor; profil kaydının boyutu değişti.
- **Başka hatalar (15):** FFT sanal kısmı sıralamıyor; boyun geç frenliyor; hareket bitince servo kesilmiyor; USB CDC kilidi yok; SDA açılış pinine taşındı; mikrofona 5 V verildi; C1 küçük seçildi; kırık belge bağlantısı; pan durdurucu vidası yok; servo tablasının yolunda kart var; STL'de delik var; aksesuar tablosunda parça eksik; flex boyun başa değiyor; kol mıknatısının yeri dışarıdan belli oluyor; kulak kafanın içine giriyor.

Bu sınama da iki zayıflık buldu ve düzeltildi: elektronik denetimi bir hatada düzgün uyarı vermek yerine çöküyordu; üç belge hatası ise ilk denemede yanlış nedenle yakalanmıştı.

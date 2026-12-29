# Denetim raporu: v0.5.0 ve v0.5.1

Tarih: 28.12.2026 (GitHub bölümü 29.12.2026). v0.5.1'de yazılım, parçalar ve elektronik değişmedi. Hepsi bilgisayarda yapıldı; **basılmış parça veya kurulmuş devre üzerinde hiçbir ölçüm yok**.
Her denetim projedeki bir betiktir ve yeniden çalıştırılabilir.

| Denetim | Betik | Sonuç |
|---|---|---|
| 1. Elektronik ve güç | `testler/elektronik_denetim.py` | Geçti, 73 kontrol |
| 2a. Yazılım davranışı | `testler/run_tests.py` | Geçti, 10 grup |
| 2b. Gerçek ESP32-C3 derlemesi | `testler/derleme_denetimi.py` | Geçti, 4 profil |
| 3a. Mekanik | `testler/mekanik_denetim.py` | Geçti, 106 kontrol |
| 3b. Belge tutarlılığı | `testler/belge_denetimi.py` | Geçti, 64 kontrol |
| Denetimlerin sınanması | `testler/denetim_sinama.py` | Geçti, 20/20 hata yakalandı |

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

- Ses özelliği bağımsız bir Fourier hesabıyla karşılaştırıldı: 3072 değerin hepsi aynı.
- Öğrenme 32 örnekten sonra da sürüyor (ortalama hata 0,06).
- Mikrofon kayması atılıyor, gürültüye uyum 0,4 sn.
- Aşama 0'da hiç servo darbesi yok. Aşama 1 ve 2'de 4000 rastgele harekette darbe ve açı sınırı aşılmadı.
- PIN denemesi 24 saatte en çok 188.
- USB CDC kapalıyken UART pinlerini kullanan yapı derlenmiyor.

Gerçek derleme (Arduino-ESP32 3.3.5, bütün uyarılar açık):

| Profil | Program belleği | RAM | Taslakta uyarı |
|---|---|---|---|
| Varsayılan: servo kapalı, SH1106 | 1.599.014 bayt (%50) | 102.308 bayt (%31) | 0 |
| Ağ açık, yalnız sağ-sol servo | 1.607.158 bayt (%51) | 102.332 bayt (%31) | 0 |
| Ağ açık, iki servo, titreşim | 1.607.486 bayt (%51) | 102.332 bayt (%31) | 0 |
| SSD1306 ekran | 1.598.418 bayt (%50) | 102.292 bayt (%31) | 0 |

Bu denetim, yalnız kodu okuyarak bulunamayan bir v0.4.1 hatasını da ortaya çıkardı: taslaktaki `network.h`, Windows'ta ESP32 çekirdeğinin `Network.h` dosyasının yerine geçiyordu (rapordaki Y14). Eski `app.cpp` aynı derleyiciyle olduğu gibi 17 hata verdi, yalnız dosya adı değişince 0.

İlk tam derlemede bir uyarı daha çıktı: `pet.h` içindeki durum metni 20 baytı aşabilir. Gerçek bir hata değildi, çünkü bozuk kayıt zaten yüklenirken reddediliyor; yine de değerler artık yazılırken de sınırlanıyor.

## 3. Mekanik ve belgeler

- **Ağ:** robotun bütün parçaları ve basılacak 19 STL kapalı, tek gövde. Baskı dosyaları denetlenen parçalarla aynı.
- **Duruş:** 298 parça çiftinde (vida, kart, servo ve boynuz zarfları dahil) çarpışma yok.
- **Hareket:** pan ±29° ve tilt ±12° süpürmesinde çarpışma yok; ±33° ve ±14,5°'de parça durdurucuya dayanıyor.
- **Ağırlık:** baş yaklaşık 63 g, ağırlık merkezi eksenin 6,7 mm önünde. En büyük moment 0,04 kg·cm; SG90 anma değeri 1,2–1,8.
- **Bütünlük:** baş yukarı çekilince 1,7 mm sonra döner tabla gövde ağzına dayanıyor, boynuz kolu yuvasından çıkmıyor.
- **Montaj:** 11 takma yolu ve 27 tornavida erişimi açık.
- **Belgeler:** bağlantılar, vida sayıları, servo ölçüleri, pinler, varsayılan ayarlar, seri komutlar, kalibrasyon formülleri ve parça adları kaynak dosyalarla aynı.

Çarpışma denetimi 0,12 mm'den küçük girişimi temas sayar. Mukavemet, baskı çekmesi, sürtünme ve kablo sertliği denetlenmez.

## GitHub'daki otomatik denetimler

v0.5.0 yüklenince aynı denetimler GitHub'ın Linux makinelerinde de çalıştı:

| İş | v0.5.0 sonucu |
|---|---|
| Yazılım, elektronik ve belgeler | Geçti |
| Mekanik (parçalar orada yeniden üretildi) | Geçti |
| ESP32-C3 derlemesi, dört yapı | Geçti |
| Android uygulamasının derlenmesi | **Kaldı** |

Android işi v0.4.1'de de aynı nedenle kalıyordu (rapordaki B5). v0.5.1 bunu düzeltir. Güncel sonuç: [Actions sayfası](https://github.com/umit-akin/Sevimli-Robot-Mino/actions).

## Denetimlerin bulduğu ve düzeltilen hatalar

Bunlar v0.4.1'den kalma değil, v0.5.0 hazırlanırken yapılan yeni hatalardı. Hepsi yayından önce düzeltildi.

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

Geçici bir kopyaya 20 hata tek tek kondu; önce hatasız kopyanın geçtiği, sonra ilgili denetimin yeni bir hata verdiği doğrulandı. Hepsi yakalandı.

- **v0.4.1'de gerçekten bulunan hatalar (9):** öğrenme yine düz yuvarlıyor; mikrofon kayması atılmıyor; ses eşiği ortama uymuyor; aşama 0'da servoya darbe gidiyor; yanlış PIN bekletmiyor; vida listesi eksik; varsayılan yazılımda servo açık; belgede servo delik aralığı 33,4 mm; pan servosu 5,4 mm kaymış.
- **Başka hatalar (11):** FFT sanal kısmı sıralamıyor; boyun geç frenliyor; hareket bitince servo kesilmiyor; USB CDC kilidi yok; SDA açılış pinine taşındı; mikrofona 5 V verildi; C1 küçük seçildi; kırık belge bağlantısı; pan durdurucu vidası yok; servo tablasının yolunda kart var; STL'de delik var.

Bu sınama da iki zayıflık buldu ve düzeltildi: elektronik denetimi bir hatada düzgün uyarı vermek yerine çöküyordu; üç belge hatası ise ilk denemede yanlış nedenle yakalanmıştı.

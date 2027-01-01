# Mino — Geliştirici rehberi

[← Proje ana sayfasına dön](../README.md)

Bu sayfa kaynak dizinleri, yeniden üretme ve test komutlarıyla önceki mekanik/yazılım düzeltmelerini bir araya getirir. Güncel yama hakkında [yeni yama kılavuzuna](YAMA_BOYUN_UYKU_TITRESIM.md), sürüm geçmişi için [değişiklikler](../DEGISIKLIKLER.md) belgesine bak.

## Klasörler

| Klasör | İçerik |
|---|---|
| `yazilim/MINO_C3` | Arduino taslağı |
| `mekanik/STL` | Basılacak parçalar (baskı yönünde) |
| `mekanik/kaynak` | OpenSCAD kaynakları, bütün ölçüler `olculer.scad` içinde |
| `aksesuarlar/STL` | Mıknatıslı aksesuarlar (baskı yönünde) |
| `elektronik` | Bağlantı, güç bütçesi ve malzeme tabloları |
| `belgeler` | Kılavuzlar ve raporlar |
| `testler`, `araclar` | Otomatik denetimler; STL, görsel, ses ve eğitim araçları |
| `android` | Telefon uygulaması ([kurulum](../android/README.md)) |

## Kalıcı yayın düzeni

Güncel kaynaklar main dalında. Her kod değişikliğinden önce uyumluluk, ilgili işlev testleri ve sürüm geçmişi değerlendirilir. Yeni sürüm için Android sürüm kodu/adı ve firmware sürümü birlikte artırılır; DEGISIKLIKLER.md içinde tek ve dolu sürüm bölümü, README.md sonunda tarihli duyuru bulunur. İmzaları değiştirme; başarıyla tamamlanmış [OTA yayın akışını](OTA.md) kullan. Gerçek donanım doğrulanmadıysa bunu duyuruda açıkça belirt. İmzalı yayın sonrasında README ve Android indirme bağlantısı otomatik güncellenir.

## Denetimleri kendin çalıştır

```powershell
python testler/run_tests.py
python testler/esitleme/denetim_sinamasi.py
python testler/elektronik_denetim.py
python testler/belge_denetimi.py
python testler/derleme_denetimi.py
python araclar/stl_uret.py --referans gecici/ref
python testler/mekanik_denetim.py gecici/ref
python testler/denetim_sinama.py gecici/ref
```

Gerekenler: Python 3, g++, Node.js (Arduino IDE 2 kuruluysa gerekmez), arduino-cli, OpenSCAD 2021.01; mekanik denetim için `pip install numpy vtk`, ekran resimleri için `pip install pillow`.

Ek mekanik seçenekler: [geniş boyun](../mekanik/STL_genis_boyun) ve [titreşim motoru yuvaları](../mekanik/STL_titresim). Yeni parça üretme ve CAD kontrol komutları [yama kılavuzunda](YAMA_BOYUN_UYKU_TITRESIM.md).

## v0.4.1'de bulunan ve v0.5.0'da çözülen sorunlar

34 bulgunun tamamı [analiz raporunda](RAPOR.md), denetimlerin sonuçları [denetim raporunda](DENETIM.md).

| Sorun | Neden | Çözüm (v0.5.0) |
|---|---|---|
| SG90 servolar yerine takılamıyordu | Kulak vidası yarıkları 33,4 mm aralıklı çizilmişti; servonun toplam boyu bile 32,2 mm. Servo mili de gövdenin ortasında sanılmıştı, oysa yaklaşık 5,4 mm kaçık | Servo gerçek ölçüleriyle modellendi; bütün parçalar tek ölçü dosyasından besleniyor; önce basılacak kupon var |
| Boyun mekanizmasını gövdeye bağlayan parça yoktu | Parçalar tek tek çizilmiş, yükün nereden geçtiği denetlenmemişti | Taban, dikme, şasi ve servo tablası dört uzun vidayla birleşiyor |
| Bazı vidalara tornavida ulaşmıyordu | Çarpışma testi yalnız bitmiş duruşa bakıyordu; vidalar ve takma yolu testte yoktu | Her vidanın tornavida yolu ve her parçanın takılma yolu otomatik denetleniyor |
| Baş hareketi boşluklu ve titrek olurdu | 7 konik dişlide yaklaşık 7° boşluk birikiyordu, darbe çözünürlüğü yaklaşık 0,9°'ydi, eğilme ekseni başın 45 mm altındaydı | Dişli ve rulmanlar kalktı. Bir servo çeviriyor, biri eğiyor; eksen başın içinde, darbe 14 bit |
| "Servolar kapalı" yazdığı halde yazılım servolara darbe veriyordu | Belge değişmiş, varsayılan derleme ayarı eski kalmıştı | Tek ayar, üç aşama; varsayılanda darbe çıkmadığı test ediliyor |
| Yazılım Windows'ta derlenmiyordu | Taslaktaki `network.h`, büyük-küçük harf ayrımı olmayan Windows'ta ESP32'nin `Network.h` dosyasının yerine geçiyordu. Eski denetimler yalnız Linux'ta çalışıyordu | Dosya yeniden adlandırıldı, dört yapı Windows'ta derlendi |
| Robot sessizliği fark edemeyip hiç dinlemeyebilirdi | Mikrofonun sabit kayması atılmıyordu ve ses eşiği sabitti | Kayma süzgeci ve ortama göre ayarlanan eşik |
| 32 örnekten sonra öğrenme duruyordu | Tam sayı bölmesi küçük farkları sıfıra yuvarlıyordu | Yansız yuvarlama |
| Pil düzeni gereken akımı veremezdi | 1000 mAh pilden yaklaşık 4C çekiliyordu; sigorta ve koruma tanımsızdı | 5 V 3 A adaptör, iki ayrı sigorta, USB ile adaptörü ayıran atlama |

**Bu sorunlar neden fark edilmemişti?** Eski testlerin hepsi geçiyordu, çünkü testler tasarımla aynı yanlış ölçüleri kullanıyordu. Yeni denetimlerde servo modeli yayımlanmış ölçülerle karşılaştırıldı; vidalar, kartlar, hareket ve takma yolu da denetime girdi. Denetimlere bilerek hata yerleştirilip yakaladıkları ayrıca sınandı.

## Sınırlar

- Servo klonları farklıdır. İki kulak deliği arasını (27,8 mm) yazan resmî bir çizim bulunamadı; kumpasla ölç.
- Robot serbest konuşmayı anlamaz, öğrettiğin kısa kelimeleri ayırt eder. Gerçek insan sesiyle başarısı henüz ölçülmedi.
- Mino'nun el sallaması ekrandadır; aksesuar kolların motoru yok.
- Android uygulamasının emülatör/sanal robot denetimi yapılmıştır; gerçek telefon ve robotla kabul denemesi henüz belgelenmemiştir.
- Mıknatısların çekme gücü hesaplandı, ölçülmedi. Önce bir yuva ve bir aksesuarla dene.
- Neodim mıknatıs yutulursa tehlikelidir. Aksesuarları küçük çocuğa verme.

- Yeni boyun ve çift titreşim motoru isteğe bağlıdır; fiziksel kalibrasyon ve elektriksel kabul yapılmadan etkinleştirme.
- Uyku saati telefonla eşitlenir; güç kesilirse bağlantıya kadar gerçek saat bilinmez. Servo PWM sinyali kesilir, besleme hattı fiziksel olarak kesilmez.

## Lisans

- Yazılım, betikler ve belgeler: [MIT](../LICENSE)
- 3B modeller, STL'ler, şema ve görseller: [CC BY 4.0](../LISANS-CIZIMLER.md)

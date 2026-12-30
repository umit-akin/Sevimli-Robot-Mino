# Sevimli Robot Mino v0.6.0

ESP32-C3 Super Mini ile çalışan, Türkçe konuşan, internet gerektirmeyen ve senin sesinle eğitilen masaüstü robotu. OLED gözleri var; başını çeviriyor, eğiyor ve dokunmaya tepki veriyor. Kulağı, kolu, kurdelesi mıknatısla takılıp çıkıyor.

![Mino ve aksesuarları](belgeler/resimler/mino_kapak.png)

| Dans | Baş, flex boynun üstünde kayıyor |
|---|---|
| ![Dans hareketi](belgeler/resimler/hareket_dans.gif) | ![Eğilme hareketi](belgeler/resimler/hareket_egilme.gif) |

> **Durum:** bilgisayardaki bütün denetimlerden geçti, **henüz basılmadı ve kurulmadı**. Görseller ve animasyonlar 3B modelden çizilmiştir, fotoğraf veya video değildir. İlk iş üç küçük kuponu basıp kendi servonla denemek.

## v0.6.0 ile gelenler

![Aksesuarlar](belgeler/resimler/aksesuarlar.png)

- **Bombeli flex boyun.** Baş ile gövde arasındaki boşluğu siyah, yumuşak bir parça kapatıyor. Başın altı yuvarlatıldı; baş eğilirken flexe değmeden, hep aynı yakınlıkta üstünden geçiyor.
- **Mıknatıslı aksesuarlar.** Kedi kulağı, kurdele, anten, sivri arkalık, dino sırtı, logo rozeti, penguen kanadı ve robot kolu. STL'leri ayrı klasörde: [aksesuarlar](aksesuarlar/README.md).
- **Görünmeyen yuvalar.** Yedi mıknatısın hepsi baş ve gövde kabuğunun içinde. Aksesuar çıkınca dışarıda delik, çıkıntı veya iz kalmıyor; bunu otomatik denetim de ölçüyor.
- **Kapanan açıklık.** Başın altında, yan taraftaki küçük kare delik kapatıldı.
- **Lisans.** Yazılım MIT, çizimler CC BY 4.0.
- **Sıradaki fikir.** Mino takılan aksesuarı nasıl tanır? RF'li ve RF'siz yöntemlerin karşılaştırması: [araştırma](belgeler/AKSESUAR_ALGILAMA.md).

Yazılım ve elektronik v0.5.1 ile aynı.

## İsteğe bağlı güncellemeler

- [Kayar boyun — Rev4](guncellemeler/kayar-boyun-rev4/README.md): v0.5.1 tabanlı deneysel, tek parça manşetli alternatif mekanizma; STL, firmware, yamalar, montaj kılavuzu ve animasyon. Ana v0.6.0 flex boyun ve mıknatıslı aksesuar tasarımının yerine otomatik olarak geçmez; yalnızca ayrı bir çalışma kopyasında uygulanır.

## Nereden başlamalı

1. [Malzeme listesi](elektronik/malzemeler.csv): önce servoları al, ölçmeden büyük parça basma.
2. [Montaj](belgeler/MONTAJ.md): ölçü, kupon, baskı ayarları, sırayla kurulum.
3. [Kablolama](belgeler/KABLOLAMA.md): şema, güç kartı, pinler.
4. [Yazılım](belgeler/YAZILIM.md): kurulum, ayarlar, komutlar.
5. [Eğitim](belgeler/EGITIM.md): kendi kelimelerini öğretme.
6. [Aksesuarlar](aksesuarlar/README.md): baskı, mıknatıs yapıştırma, takma.
7. [Test planı](belgeler/TEST_PLANI.md): gerçek robotta doldurulacak kontrol listesi.

Diğerleri: [Bluetooth, Wi-Fi ve telefon](belgeler/AG_VE_ANDROID.md) · [öneriler](belgeler/ONERILER.md) · [değişiklikler](DEGISIKLIKLER.md)

## v0.4.1'de bulunan ve v0.5.0'da çözülen sorunlar

34 bulgunun tamamı [analiz raporunda](belgeler/RAPOR.md), denetimlerin sonuçları [denetim raporunda](belgeler/DENETIM.md).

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
| `android` | Telefon uygulaması (v0.3'ten beri değişmedi) |

## Denetimleri kendin çalıştır

```powershell
python testler/run_tests.py
python testler/elektronik_denetim.py
python testler/belge_denetimi.py
python testler/derleme_denetimi.py
python araclar/stl_uret.py --referans gecici/ref
python testler/mekanik_denetim.py gecici/ref
python testler/denetim_sinama.py gecici/ref
```

Gerekenler: Python 3, g++, arduino-cli, OpenSCAD 2021.01; mekanik denetim için `pip install numpy vtk`.

## Sınırlar

- Servo klonları farklıdır. İki kulak deliği arasını (27,8 mm) yazan resmî bir çizim bulunamadı; kumpasla ölç.
- Robot serbest konuşmayı anlamaz, öğrettiğin kısa kelimeleri ayırt eder. Gerçek insan sesiyle başarısı henüz ölçülmedi.
- Android uygulaması gerçek telefonda denenmedi.
- Mıknatısların çekme gücü hesaplandı, ölçülmedi. Önce bir yuva ve bir aksesuarla dene.
- Neodim mıknatıs yutulursa tehlikelidir. Aksesuarları küçük çocuğa verme.

## Lisans

- Yazılım, betikler ve belgeler: [MIT](LICENSE)
- 3B modeller, STL'ler, şema ve görseller: [CC BY 4.0](LISANS-CIZIMLER.md)

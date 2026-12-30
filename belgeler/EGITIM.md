# Mino'ya kelime öğretmek

Kısaca: Mino ekranda ne söyleyeceğini yazar, sen söylersin, o da öğrenir. Bilgisayar ve internet gerekmez.

## En kolay yol: ders

1. Mino'ya **3 kez dokun**, menüde DERS yazarken **2 kez dokun**. (Seri portta `lesson`.)
2. İlk derste 5 kez "RASTGELE KELİME" ister: her seferinde komut olmayan farklı bir kelime söyle (masa, kapı, bugün...). Mino böylece komut olmayan sesi ayırt eder.
3. Sonra üç kelimeyi üçer kez ister. Kelimeyi 15–40 cm'den, bir kez ve 1 saniyeden kısa söyle. Kelimenin altındaki çubuk kalan süreyi gösterir.
4. Ders **sınavla** biter: 6 soru, sonunda yüzde ve seviye. Yanlış bildiği sesten de biraz öğrenir.
5. Sonraki dersi Mino seçer: önce hiç bilmediği, sonra sınavda karıştırdığı, sonra az örnekli kelimeler. Beş ders 13 komutun hepsini tamamlar.

Derste 1 dokunuş kelimeyi geçer, 2 dokunuş son örneği siler, uzun dokunuş dersi bitirir. İki kez süre dolarsa ders kendiliğinden biter. Kelime bitince kaydedilir; yarım kalan da kaybolmaz.

Kelime bir öncekine hiç benzemezse "FARKLI GELDİ" der ve bir kez daha ister; aynı sesi tekrar edersen kabul eder. "DAHA YÜKSEK SESLE" veya "DAHA ALÇAK SESLE" yazarsa ona uy.

Tek kelime çalışmak için `lesson kalp`, yalnız sınav için menüden SINAV veya `quiz`.

## Kullanırken öğrenme

Mino bir sesi tanıdı ama emin olamadıysa ekranda **"BUNU MU DEDİN?"** diye sorar:

- **1 dokunuş evet:** o sesten öğrenir ve komutu yapar.
- **2 dokunuş hayır:** varsa ikinci tahminini sorar; hiçbir şey öğrenmez.
- **Dokunmazsan** 6 saniye sonra soru kapanır, hiçbir şey öğrenmez.

En sık 45 saniyede bir sorar; iki soru cevapsız kalırsa 10 dakika susar. Yanlışlıkla "evet" dersen `undo` yaz. Onaylanan ses eski örneklerin yanında az ağırlık taşır, bu yüzden birkaç yanlış onay kelimeyi bozmaz. Soru istemezsen `ask off`.

## Seviye

| Seviye | Koşul |
|---|---|
| BEBEK | Başlangıç |
| ÇOCUK | 3 komut öğrenildi |
| GENÇ | 7 komut |
| USTA | 12 komut ve sınavda en az %70 |

Seviye yalnız göstergedir, hiçbir özelliği kilitlemez.

## Seri monitörden, elle

1. Seri monitörde `mic` yaz. İki yuvadan birinde ses görünmeli.
2. `rms` yaz, konuş ve sus. Konuşurken `rms` değeri `esik` değerinin belirgin üstüne çıkmalı. Eşik oda gürültüsüne kendisi uyar; elle ayar gerekirse `vad 220` gibi bir taban değer ver.
3. Önce **komut olmayan** kelimeler: `teach unknown` yaz, 1 saniye bekle, rastgele kısa bir kelime söyle. En az 3, tercihen 10–20 farklı kelime. Bu yapılmadan hiçbir komut tanınmaz.
4. Komut: `teach merhaba` yaz, 1 saniye bekle, "merhaba" de. En az 3, tercihen 10–20 kez; farklı uzaklık (15–40 cm) ve tonlarla.
5. Kelime 1 saniyeden kısa olmalı. "Ornek reddedildi" görürsen ya çok kısık ya da kırpılacak kadar yüksek söylemişsindir.
6. `stats` örnek sayılarını gösterir. Kelimeyi söyle; seri monitörde skor ve fark görünür.
7. Karışan kelimeler varsa `forget ETİKET` ile silip daha farklı bir kelime seç.

Her etiket için öğretmede kullanmadığın 10 denemeyle doğruluğu say. Ayrıca 5 dakika normal konuşma ortamında kaç kez yanlış tetiklendiğini not et.

## Etiketler

| Söyle | Etiket | Tepki |
|---|---|---|
| Merhaba | `merhaba` | Mutlu göz, baş sallama, bağ +1 |
| Kırp | `gozkirp` | Göz kırpma |
| Gülümse | `gulumse` | Kahkaha |
| Üzül | `uzul` | Üzgün göz |
| Şaşır | `sasir` | Büyük göz |
| Uyu / Uyan | `uyu`, `uyan` | Uyku, uyanma |
| Dans | `dans` | 8 danstan biri; hangisini sevdiğini öğrenir |
| Kalp | `kalp` | Kalp göz, bağ +1 |
| Nasılsın | `nasilsin` | Bağa göre ifade |
| Aferin | `aferin` | Yıldız göz, bağ +5; danstan hemen sonra o dansı daha çok sever |
| Dur | `dur` | Hareketi keser, bağ −1 |
| Senin kelimen | `ozel1`, `ozel2` | `map ozel1 dans` ile seçtiğin tepki |
| Hey Mino | `hey` | Uykudan uyandırır |

Uykudayken yalnız `hey` dinlenir. Robotun adını değiştirirsen (`name PAMUK`) `hey` örnekleri silinir; "Hey Pamuk" için yeniden öğret.

## Bilgisayarda eğitim (isteğe bağlı)

WAV dosyaları 16 kHz, mono, 16 bit olmalı:

```
veri\train\unknown\01.wav   veri\train\merhaba\01.wav   ...
veri\test\unknown\01.wav    veri\test\merhaba\01.wav    ...
```

```powershell
python araclar/train_model.py veri
```

Araç, robottaki C++ kodunun aynısını kullanarak `factory_model.h` üretir ve test klasörü varsa `testler/egitim_raporu.csv` yazar. Aynı kaydı hem `train` hem `test` içine koyma. Robotta daha önce öğretilenler fabrika modelinin önüne geçer; yeni modeli tam kullanmak için `reset YES` ver.

`ornekler/factory_model_synth.h` yalnız sentetik (eSpeak) sesle hazırlanmış bir denemedir. 47/48 sonucu sentetik ses içindir, insan sesi doğruluğu değildir.

## Robotun sesini değiştirmek

`sesler/yanitlar.csv` içindeki adlarla kendi izinli kayıtlarını hazırla ve [sesler/README.md](../sesler/README.md) adımlarını izle.

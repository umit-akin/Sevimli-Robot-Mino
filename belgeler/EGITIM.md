# Mino'ya kelime öğretmek

## Robotun üzerinde (internet gerekmez)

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
| Gülümse | `gulumse` | Mutlu göz |
| Üzül | `uzul` | Üzgün göz |
| Şaşır | `sasir` | Büyük göz |
| Uyu / Uyan | `uyu`, `uyan` | Uyku, uyanma |
| Dans | `dans` | Baş dansı |
| Kalp | `kalp` | Kalp göz, bağ +1 |
| Nasılsın | `nasilsin` | Bağa göre ifade |
| Aferin | `aferin` | Sevgi, bağ +5 |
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

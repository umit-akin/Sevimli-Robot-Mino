# Öğrenme ve kişiselleştirme
## Cihaz üzerinde (internet yok)
1. Mikrofonu bağla; Serial Monitor'de `rms` ile sessiz oda ve konuşma seviyelerine bak.
   Varsayılan VAD 180. Eşiği sessizlik seviyesinin üzerinde, normal konuşmadan aşağıda
   seç (ör. `vad 220`). Sürekli yüksek arka plan varsa daha sessiz ortam bul.
2. `teach unknown` yaz. 1 sn bekle, normal konuşma temposuyla **komut olmayan**
   kısa bir kelime söyle. Farklı kelimelerle en az 3, tercihen 10-20 kere tekrarla.
   Sadece sessizlik öğretme; VAD sessizliği zaten eler.
3. `teach merhaba` yaz, 1 sn bekle, "merhaba" de. En az 3, tercihen 10-20 kez.
   Kısa söyleyiş, mikrofona 15-40 cm mesafe; farklı oturumlarda farklı ton/mesafe.
4. `teach gozkirp` gibi diğer etiketleri öğret. Her çağrı 1 örnek kaydeder.
   Bir örneğin ~1 saniyeden kısa olması gerekir; uzun ifadeleri tek sözcüğe indir.
5. `stats` sayaçları ve boş heap'i gösterir. Bilinen komutu söyle. Seri log score,
   margin ve reddetme sonucunu gösterir. Komutun sonucu düşükse gürültü, ses uzunluğu,
   yanlış etiket ve kırpılma kontrolü yap. Birden fazla komut birbirine benziyorsa
   onları ayrı sözcüklerle öğret.
6. `forget LABEL` o sınıfı sıfırlar; `reset YES` tüm NVS profili ve kullanıcı
   örneklerini temizler, firmware'deki fabrika modelini yükler.
7. Sadece komutun öğretilmiş olması onun genellenebildiği anlamına gelmez.
   Her sınıf için eğitimde kullanılmayan 10 örneği, farklı oturumda test et.
   Gürültü ve bilinmeyen konuşma için yanlış tetikleme oranı ölç.
8. Hareket, titreşim ve ses oynatımı sırasında tanıma geçici olarak durur.
   RX geri dönünce bekle; animasyonun sonunu beklemek gerekebilir. Sesli dur da bu sırada algılanmaz; seri dur komutu hareket senaryosunu iptal edip servoları merkeze döndürür.

## PC'de veri seti ile (bağlantı gerektirmez)
Python 3 ve g++ gerekir (Windows'ta MinGW/MSYS2 ve PATH). WAV'ları 16 kHz mono
signed PCM16 olarak hazırla. Örn. kendi ses dosyası:
`ffmpeg -i kayit.wav -ac 1 -ar 16000 -c:a pcm_s16le cikis.wav`.
Kısa tek kelime, başlangıçta 50-150 ms sessizlik.

    dataset/
      train/
        unknown/01.wav ...
        merhaba/01.wav ...
        gozkirp/01.wav ...
      test/
        unknown/01.wav ...
        merhaba/01.wav ...
        gozkirp/01.wav ...

Farklı oturum/konuşmacıları train ve test arasında ayır. Aynı kaydın kopyasını
iki bölüme koyma. İlk kişisel model için sınıf başına 20-40 örnek, unknown için
farklı kelime ve ortamlarla daha fazla örnek hedefle.
`python tools/train_model.py dataset --vad 180` aynı C++ DSP'yi PC'de kullanıp
factory_model.h üretir ve bağımsız test varsa tests/training_report.csv yazar.
Tek prototipli sınıflandırıcının başarı garantisi yoktur. Farklı konuşmacılar için
ayrı ve daha dengeli veri; yetersizse daha gelişmiş CNN/speech KWS için ESP32-S3
veya C3 üzerinde bellek ölçülerek yeni model değerlendirilir.
Arduino'yu yeniden derle/yükle. Önceki NVS örnekleri fabrika modelinin üstüne
gelir. Yeni fabrika modelini tümüyle kullanmak istersen `reset YES` ver (profil silinir).

## Komut eşlemesi
| Söylenebilecek örnek | Etiket | İşlev |
|---|---|---|
| Merhaba | merhaba | mutlu ol, baş salla |
| Kırp | gozkirp | göz kırp |
| Gülümse | gulumse | mutlu gözler |
| Üzül | uzul | üzgün |
| Şaşır | sasir | büyük göz |
| Uyu | uyu | uyku |
| Uyan | uyan | uyan |
| Dans | dans | baş dansı |
| Kalp | kalp | kalp gözler |
| Nasılsın | nasilsin | bağa göre ifade |
| Aferin | aferin | bağ +5 ve mutlu |
| Dur | dur | hareket/ses kes, bağ -1 |
| Özel kelime 1 | ozel1 | seçilmiş tepki |
| Özel kelime 2 | ozel2 | seçilmiş tepki |

`map ozel1 kalp` ve `teach ozel1`: ör. robotun adını kısa bir kelime olarak öğret.
`map ozel2 dans`: başka kişisel kelimeyi dansa eşle.
`owner Sahip` profil sahibini saklar (konuşma metnini dinamik üretmez);
`volume 35`, `mode calm` / `mode play`, `save`.
Mutluluk/bağ, iltifat ve dokunmalar ile artar; dur azaltır. Bağ >50 iken boşta
bakış hareketi farklılaşır. Bu, açık geri bildirimli davranış adaptasyonudur,
gerçek duygu veya açık uçlu öğrenme değildir. Profil değişiklikleri 60 saniyede bir
veya ayar komutunda kaydedilir. Kapatmadan önce save ver.

## V0.3 Hey + robot adı
Bkz. AG_VE_ANDROID.md. teach hey, kısa "Hey Mino" veya kişisel robot adı. İsim değiştiğinde hey sınıfı silinir. Uyku sırasında yalnız hey sınıfı sesle uyandırır; dokunma ve telefon uyanma çalışır. Önce bilinmeyen örneklerini öğret.

## Sentetik demoyu denemek
examples/README.md ve factory_model_synth.h isteğe bağlıdır. 47/48 farklı TTS ayarı testi insan sesi doğruluğu değildir. Varsayılan model boş; gerçek kullanıcı örneklerini öğret.

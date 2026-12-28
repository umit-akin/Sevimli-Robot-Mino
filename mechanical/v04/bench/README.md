# MINO v0.4.1 – İlk baskı ve elle boyun prova seti

**Eklenti; motorlu montaj değil.** Dış kabuk, firmware ve v0.4.1 geometrik tasarım değişmedi. Bu ayrı masaüstü fikstürü, gerçek 3 mm mil/rulman/M2 bağlantıların ve yaklaşık konik dişlilerin motor ve baş takılmadan elle prova edilmesi içindir. Fikstür robot içine yerleştirilmez, servo veya baş yükü taşımaz. Kafanın güvenli sabitlenmesi için sonraki boyun bağlantısı gerçek ölçülere göre revize edilecektir.

[Ölçülü görsel kılavuz](MINO_Ilk_Baski_Kilavuzu.pdf) · [SCAD](MINO_Ilk_Baski.scad) · [STL](STL/) · [Dijital kontrol](DOGRULAMA.txt) · [Doldurulacak ölçü formu](OLCU_FORMU.csv)

## Neden ayrı test düzeneği?

v0.4.1 üretim köprüsünün X=±14,2 ve ±31,1, Y=−10,5 vida eksenlerinde Ø4,2 tornavida erişimi denenince üç örneklenen çakışma bulundu. V0.4.1 için bu erişim daha önce kabul edilmemişti. Yeni **test köprüsü**, yatak merkezlerini ve Z=53 dişli referansını korur; ayakları arkaya uzatarak deliklerin Y koordinatını −15 mm'ye taşır. Üretim köprüsü STL değişmedi. Yeni ayakların genişliği nedeniyle üretim kabuğuna doğrudan uymaz. Gerçek SG90 spline/çıkış yüksekliği, rulman tutucu ve metal miller ölçülmeden iç montaj revizyonu yapılmamalıdır.

## Baskı sırası — önce küçük kuponlar

| Dosya | Adet | İşlev |
|---|---:|---|
| STL/servo_gauge.stl | 1 | 40×46×3 mm; 16×28 mm kesit, nominal SG90 kulağı için Y=±16,7 mm slot |
| STL/bearing_gauge.stl | 1 | Mil ve rulman deliklerini fiziksel numuneyle karşılaştır |
| STL/cable_gauge.stl | 1 | Ø4–7 mm kablo demeti geçme kontrolü, 0,5 mm kademeler |
| ../STL/coupon.stl | 1 | 0,6 ve 1,0 mm/yan geçme; M2 pilot/geçiş |
| ../STL/mesh_fixture.stl | 1 | İlk 90° manuel dişli eşleme |
| ../STL/gear_test.stl | 2 | İlk çift; elle dönme ve temas kontrolü |
| ../STL/dock_male.stl, dock_female.stl, dock_latch.stl | 1'er | Baş kilit fikrinin ayrı kuru provası, tırnak güvenli yük taşımaz |

Mümkün olduğunca son baskıda kullanacağın aynı malzeme, nozül/katman ve ayarı kullan. Baskı kuponları gerçek malzeme, genleşme ve tolerans farkını gösterir. SLA/FDM malzemesinin dişli ve vida taşıma dayanımı doğrulanmadan motor yükü uygulanmaz.

## İkinci aşama – manuel test standı

| Dosya | Adet | İşlev |
|---|---:|---|
| STL/stand.stl | 1 | 86×64×41 mm taban ve iki arka kule |
| STL/rail.stl | 2 | 24×21,5×4 mm sökülebilir destek rayı |
| STL/bridge_fixture.stl | 1 dosya / 2 fiziksel yarım | Uzatılmış test köprüsü, sadece test standında |
| ../STL/carrier.stl | 1 | Ortadaki diferansiyel taşıyıcı; yük onayı yok |
| ../STL/gear_test.stl | 7 toplam | Sadece ilk 2 dişli başarıyla kontrol edilirse kalanları bas |
| 3×7×3 mm rulman/burç | 7 | Gerçek örnek ve kuponla kontrol |
| Ø3 mm düz metal mil ve tutucular | Ölçerek | Montajda dönme/tutuculuk; hazır kaplin doğrulanır |
| M2 plastik pilot vidası / M2 cıvata-somun | 4 + 4 aday | Ray-taban, köprü-ray; vida boyu gerçek parça ve diş tutunması ile seçilir |

1. Tabanı düz bir tezgâha sabitle (taban dört Ø4,5 geçiş deliği; X=±36, Y=−34/+14 mm). Gövde içine koyma.
2. İki rayı X=±22,65, Y=−18,25, Z=41 konumunda yerleştir. Kule pilotları X=±22,65±6, Y=−23, Ø1,7; ray geçişi Ø2,4. Dört M2 ile bağla; gerçek pilot, vida boyu ve malzeme önce kuponla kontrol edilir.
3. Uzatılmış test köprüsünün iki yarısını Z=53 referansında raylara oturt. Dört M2 geçiş: X=±14,2/±31,1, Y=−15. Ray altı somun için erişim bırakıldı; Ø2,2 gövde, Ø4,2 üst tornavida ve Ø4,5 alt somun zarfı sayısal kontrol edildi. Gerçek vida başı/anahtar ölçüsü ve sıkma dayanımı kontrol edilmeli. Üst yüzey/braket altındaki vida yeterince diş tutmalı; hiçbir uç dişliye temas etmemeli.
4. Yataklar: iki girişte 4 adet, merkez taşıyıcıda 3 adet. Nominal dış çap 7 mm, yuva Ø7,25; kuponla kontrol. Metal mil/güvenli mekanik tutucu üzerinde her dönme ekseni serbest olmalıdır. Girişler yatay Z=53, X ekseni; iki dikey giriş dişlisi ve 3 merkez dişli, toplam 7. Yaklaşık STL dişli gerçek eşlenmiş konik üretim geometrisi değildir.
5. İlk iki dişli ile temas izini elle incele. İkinci bir milin dönüşünü önce el ile düşük hızda gözlemle. Dönme yönü ve backlash kayıtlarını al. Yedi dişli düzeninde her iki giriş elle çevrilebilir olmalı; sıkışma, diş atlaması veya yuva gevşemesi varsa dur.
6. Kafayı yükleme veya servoyu çalıştırma. Sürtünme, dişli teması, akslar, tutucular ve dinamik dönme aralığı fiziksel doğrulanmadan motor etkinleştirilmez. Bu testten sonra iç montajda servis edilebilir bağlantı revizyonu yapılır.

## Kablo ve baş bağlantısı

- Boyun başındaki mevcut Ø5,5 mm geçiş için 8 hatlık esnek demeti (hoparlör baştaysa 10 hat) komple ölç. Ø5,5 nominal deliğe zorlamadan girmeli; kablo kılıfı ve koruyucu burç ayrı yer kaplar. Ø4,5 mastardan serbest geçiş, nominal Ø5,5 deliğe 1 mm çap farkı sağlar; ancak gerçek bükülme, burç ve tolerans ayrıca doğrulanır.
- Demette hoparlör SPK+/− ayrı bükümlü çift; güç, sinyal ve hoparlör hatları gerilmemeli. Gerçek esneme ve baş açısı kontrolü motor kapalı yapılır. Kablo herhangi bir dişli/şaft/mandal yanından geçerken sıkışmamalı.
- Erkek/dişi anahtar geçmesini kuvvet uygulamadan kontrol et. 12×8 erkek / 14×10 cep 1 mm/yan; 0,6 mm/yan kontrollü kupon ayrıca. M2 keeper ve şaft tutucu seçimi ölçümden sonra yapılır. Mandal bağımsız fiziksel ömür/yük testi bekliyor.

## Sonraki adım için gerçek ölçüleri paylaş

[OLCU_FORMU.csv](OLCU_FORMU.csv) içindeki SG90 gövde/ear/spline, hoparlör, INMP441 ve kablo değerlerini kumpasla doldur. Formu, her parçanın üst/yan fotoğrafıyla gönder. Böylece gerçek servo tablası, kaplin ve kablo kıvrım alanı tasarıma güvenli şekilde entegre edilir.

## Sayısal sınır

6 yeni STL ağında açık/nonmanifold kenar yok; test köprüsü tek dosyada iki bağımsız sol/sağ yarım. 19 nötr parça ve 171 çiftte 0,2 mm taramada örneklenen çakışma yok. 24 vida, pilot, tornavida ve somun erişim probu geçti. Gerçek bağlantı malzemesi, dönen diş temasları, fiziksel yük, kablo ve baş testi yapılmadı. **Mevcut MINO firmware'inde servo kapalı kalır.**

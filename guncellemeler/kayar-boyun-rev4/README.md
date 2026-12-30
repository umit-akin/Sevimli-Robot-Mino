# İsteğe bağlı kayar boyun — Rev4

Deneysel, ayrı bir mekanik yükseltme. Mino'nun ana v0.6.0 flex boyun ve mıknatıslı aksesuar tasarımı değişmez. Bu alternatif [v0.5.1 (473eb6d)](https://github.com/umit-akin/Sevimli-Robot-Mino/tree/473eb6d6e99a84bcea0c7464bfeb71cef2f237b7) tabanlıdır. Mevcut tasarımı kullanmaya devam etmek isteyenler hiçbir işlem yapmamalıdır.

![Rev4 dış görünüşü ve gerçek CAD modeli](gorseller/mino_kayar_boyun_onizleme.png)

[Servo hareket animasyonu (MP4)](gorseller/servo-hareket.mp4) · [Montaj](gorseller/mino_manset_montaj.png) · [Baskı yönleri](gorseller/mino_boyun_baski.png) · [Kesit](gorseller/mino_kayar_boyun_kesit.png)

## İndirme

| Dosya | Kullanım |
|---|---|
| [MINO_rev4_baski_ve_yazilim.zip](MINO_rev4_baski_ve_yazilim.zip) | Git gerekmez: değişen 7 STL, kaynak kodları, OpenSCAD, firmware, testler, montaj ve lisanslar. |
| [v051-rev4-yama.zip](v051-rev4-yama.zip) | Temiz v0.5.1 tabanı için Git yaması; kaynaklar, STL ve belgeler. |
| [rev3-rev4-yama.zip](rev3-rev4-yama.zip) | Yalnız önceki yerel Rev3 prototipi (800db25) için. Eski iki pabuç STL'sini kaldırır. |
| [Görseller](gorseller/) | İndirilen dört PNG dosyasını belge bağlantıları çalışsın diye ayrı çalışma kopyasındaki belgeler/resimler klasörüne kopyala. MP4 isteğe bağlıdır. |
| [SHA256SUMS.txt](SHA256SUMS.txt) | İndirme bütünlüğü. |

## Kurulum

1. Mevcut robot dosyalarını ve servo kalibrasyonunu yedekle. [Temiz v0.5.1 kaynak ZIP'ini](https://github.com/umit-akin/Sevimli-Robot-Mino/archive/473eb6d6e99a84bcea0c7464bfeb71cef2f237b7.zip) ayrı bir klasöre indir.
2. Hazır paketin içindeki dosyalar klasörünün **içeriğini** bu ayrı v0.5.1 kopyasına yerleştir. Dört PNG'yi yukarıdaki görsel klasöründen indirip belgeler/resimler içine koy. Git kullanıcıları bunun yerine belirtilen tabana ilgili yamayı, önce git apply --check ile denetleyerek uygulayabilir. Yama kontrolü başarısızsa zorlamayın. Her iki yol da aynı Rev4 kaynak ve STL dosyalarını verir.
3. v0.5.1'den yükseltirken bas_on, bas_arka **veya** bas_arka_izgarasiz, govde_on, govde_arka, donen_tabla ve kayar_manset parçalarını birlikte bas. Rev3 prototipinden geçişte yalnız bas_on ve kayar_manset değişir; eski iki pabucu kullanma.
4. Paketteki belgeler/MONTAJ.md ve belgeler/KAYAR_BOYUN.md kılavuzunu izle. Manşet alttan yerleştirilir, iki M2×6 vida içeriden takılır; tilt grubu arkadan, içbükey rotor alttan monte edilir. Manşete tabladan sökülebilir destek ve brim önerilir.
5. Firmware'de kalibrasyonunu koru ve MINO_NECK_ARMED=0 ile başla. Gerçek kablo, boşluk, servo merkezlemesi ve mekanik sınırları kontrol edip hareketi aşamalı etkinleştir.

**v0.6.0 kullanıcıları:** Rev4 doğrudan v0.6.0 üzerine uygulanmaz. Karışık flex boyun, mıknatıslı aksesuar yuvaları ve kabuk parçalarının uyumluluğu doğrulanmadı. Rev4'ü denemek için ayrı bir v0.5.1 tabanlı çalışma kopyası kullan; değişen mekanik parçaları set halinde değiştir. Manyetik aksesuar işlevini korumak bu paketin kapsamı dışındadır. Geri dönmek için önce gücü kes, orijinal mekanik seti ve yedek yazılım/kalibrasyonunu geri yükle.

## Denetimler ve sınırlar

- Tek parça U manşet, 2,60 mm ön bağlantı, 2,91 mm yan kol minimum kesitleri.
- PAN ±25°, TILT ±10°; komut hızı 50°/s, rampa 260 ms.
- 349 parça çifti, 13 montaj yolu, 29 tornavida erişimi; örneklenmiş CAD hareketi geçti.
- 33 pozda 37.323 bağımsız geometrik ışın; eşleşen kavislerde minimum radyal açıklık 0,740 mm.
- Host yazılımı 10/10 test grubu; elektrik/BOM ve belge denetimleri geçti.
- **Gerçek baskı, servo yükü, sürtünme, dilimleyici ve tam ESP32-C3 derlemesi doğrulanmadı.** Animasyon gerçek robot videosu değil, CAD hareket görselleştirmesidir. Ayrıntılı rapor paketteki belgeler/KAYAR_BOYUN.md dosyasındadır.

Lisans: Yazılım, betikler ve belgeler [MIT](../../LICENSE); CAD/STL ve görseller [CC BY 4.0](../../LISANS-CIZIMLER.md). Kaynak: Sevimli Robot Mino, umit-akin. Değişiklik: isteğe bağlı kayar boyun Rev4.

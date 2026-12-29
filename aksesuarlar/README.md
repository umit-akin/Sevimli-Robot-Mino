# Mıknatıslı aksesuarlar

Her aksesuar 10 x 1 mm neodim mıknatısla tutunur. Robottaki mıknatıslar baş ve gövde kabuğunun **içindedir**; aksesuar çıkınca yüzeyde hiçbir iz kalmaz. Hiçbiri henüz basılmadı, çekme gücü ölçülmedi.

![Mıknatıs yuvaları](../belgeler/resimler/miknatis_yuvalari.png)

## Yuvalar

| Yuva | Yeri | Robottaki mıknatıs | Uyan aksesuar |
|---|---|---|---|
| Yuva 1 | Başın sağ üst yanı (`bas_arka`) | 1 | Kulak, kurdele, anten |
| Yuva 2 | Başın sol üst yanı (`bas_arka`) | 1 | Kulak, kurdele, anten |
| Yuva 3 | Başın arkası, üst (`bas_arka`) | 1 | Sivri arkalık, dino sırtı |
| Yuva 4 | Başın arkası, alt (`bas_arka`) | 1 | Sivri arkalık, dino sırtı |
| Yuva 5 | Göğüs (`govde_on`) | 1 | Logo rozeti |
| Yuva 6 | Sağ kol (`govde_on`) | 1 | Penguen kanadı, robot kolu |
| Yuva 7 | Sol kol (`govde_on`) | 1 | Penguen kanadı, robot kolu |

## Parçalar

| Aksesuar | STL | Mıknatıs | Öneri |
|---|---|---|---|
| Kedi kulakları | `kulak_sag`, `kulak_sol`, `kulak_ic_sag`, `kulak_ic_sol` | 2 | İç parçalar pembe; yapıştırılır |
| Kurdele | `kurdele` | 1 | Sağ üst yan |
| Anten | `anten_sap_sag`, `anten_sap_sol`, `anten_top_x2` | 2 | Sap flex, top iki kez basılır |
| Sivri arkalık | `arkalik_sivri` | 2 | |
| Dino sırtı | `dino_sirti` | 2 | |
| Logo rozeti | `rozet`, `rozet_isaret` | 1 | İşaret ayrı renk; kendi logonla değiştirebilirsin |
| Penguen kanatları | `penguen_kanadi_sag`, `penguen_kanadi_sol` | 2 | Koyu renk |
| Robot kolları | `robot_kolu_sag`, `robot_kolu_sol` | 2 | |

Robotta 7, bütün aksesuarlarda 14 mıknatıs kullanılır. Kollar yuvada çevrilerek yukarı veya aşağı poz verilebilir.

## Baskı

- Katman 0,12–0,16 mm, 3 duvar, %15 dolgu, PLA. STL'ler basılacak yönde kayıtlıdır.
- Robot kolu, penguen kanadı, rozet ve anten topu desteksiz basılır. Diğerlerinde tabladan destek aç; destek kabuğa oturan yüzde kalır, görünmez.

## Mıknatısları yapıştırma

1. Bütün mıknatısları üst üste diz ve hepsinin aynı yüzüne kalemle nokta koy.
2. **Robotta:** noktalı yüz **dışarı** (kabuğa) bakacak. İçerideki yuvarlak yatağa epoksiyle yapıştır.
3. **Aksesuarda:** noktalı yüz aksesuarın **içine** bakacak, noktasız yüz robota bakacak.
4. Yapıştırıcı kurumadan önce aksesuarı robota yaklaştır: çekmeli, itmemeli. 24 saat beklet.

Bu kuralla her aksesuar uyduğu her yuvada çalışır. Mıknatıslar arasında 1,7 mm (kollarda 2 mm) kalır; hesapla çift başına çekme gücü yaklaşık 170 gram (kollarda 150 gram) olur (N35). En ağır aksesuar bunun çok altındadır.

> **Dikkat:** Birden fazla mıknatıs yutulursa bağırsakta birbirini çeker ve ağır yaralanmaya yol açar. Gevşeyen mıknatısı hemen yapıştır, aksesuarları küçük çocuğa verme. Mıknatısları kalp pili ve manyetik karttan uzak tut.

## Kendi aksesuarın

`mekanik/kaynak/aksesuar.scad` dosyasındaki `rozet_sekil` yerine kendi logonu (SVG) koy veya bir modülü kopyalayıp değiştir. Yuvaların yeri `olculer.scad` içindeki `YUVA_...` satırlarındadır.

```powershell
python araclar/stl_uret.py rozet_isaret
```

Lisans: [CC BY 4.0](../LISANS-CIZIMLER.md). Mino'nun takılan aksesuarı tanıması sonraki geliştirmedir: [araştırma](../belgeler/AKSESUAR_ALGILAMA.md).

# Mekanik

- `STL/`: baskı yönünde hazır parçalar. Baskı ayarları ve sıra: [MONTAJ.md](../belgeler/MONTAJ.md). Aksesuarlar: [aksesuarlar/STL](../aksesuarlar/README.md).
- `kaynak/`: OpenSCAD 2021.01 kaynakları.
- `lazer/`: ön cam (vizör) taslağı, 58 x 38 mm, köşe R14, 3 mm akrilik. Kesimden sonra `vizor_kalibi` ile bükülür.

| Kaynak | İçerik |
|---|---|
| `olculer.scad` | Ortak ölçüler ve SG90 modeli. **Servon farklıysa yalnız bunu değiştir** |
| `govde.scad` | Gövde yarıları, taban, şasi, servo tablası, döner tabla, flex boyun, klips |
| `bas.scad` | Baş kabukları, tilt braketi, tilt direği, OLED adaptörleri, vizör kalıbı |
| `aksesuar.scad` | Mıknatıslı aksesuarlar |
| `kupon.scad` | Üç deneme kuponu |
| `montaj.scad` | Bütün robotu gösterir; `PAN`, `TILT`, `PATLAT` değerlerini değiştirerek incele |

## Ölçü değiştirip yeniden üretme

```powershell
python araclar/stl_uret.py --referans gecici/ref
python testler/mekanik_denetim.py gecici/ref
```

OpenSCAD PATH'te değilse önce `$env:OPENSCAD` değişkenine `openscad.com` dosyasının yolunu yaz. Yalnız birkaç parça üretmek için adlarını yaz: `python araclar/stl_uret.py servo_tablasi KUPON_servo_yuvasi`.

`mekanik_denetim.py` ikinci satırda "GECTI" demeden yeni parçaları basma.

Lisans: [CC BY 4.0](../LISANS-CIZIMLER.md).

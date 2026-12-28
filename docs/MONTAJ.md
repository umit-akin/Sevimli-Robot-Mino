# Adım adım güvenli montaj — v0.3

**Yeni oval v0.4.1 için [güncel montaj](MINO_V041_MONTAJ.md)**. Bu sayfa eski pan/tilt gövdesi içindir.

![Katmanlar](images/montaj-katmanlari.png)

## 1. Kuru prova
Gerçek C3, OLED, SG90, mikrofon, amp, hoparlör ve sensörü kumpasla ölç. Kart zarfları tahminidir.
[Baskı kuponu](../mechanical/STL/tolerance_coupon.stl): delikler soldan sağa 1,6 / 1,7 / 1,8 / 2,4 mm.
Ayrı 10×6 mm parça, 12×8 mm yuvada yüz başına 1 mm serbest geçmeyi denetler.
M2 vida pilotunu gerçek vidayla test et, vidalar pili/PCB'yi delmesin.
İki head_joiner, diğer STL montaj parçalarından birer tane bas.

## 2. Güç ve sinyal kablolaması

```mermaid
flowchart LR
  USB["USB / native CDC"] --> C3["ESP32-C3"]
  REG["Harici regüle 5 V"] --> AMP["MAX98357A"]
  REG --> SERV["2 × SG90"]
  C3 -->|"3.3 V + I²C (4,5)"| OLED["SSD1306"]
  C3 -->|"3.3 V + BCLK6 WS7"| MIC["INMP441"]
  MIC -->|"SD GPIO3"| C3
  C3 -->|"BCLK6 WS7 DIN10"| AMP
  AMP -->|"SPK+ ve SPK−"| SPK["4 Ω 3 W"]
  C3 -->|"3.3 V"| TOUCH["TTP223"]
  TOUCH -->|"OUT GPIO1"| C3
  C3 -->|"PWM0,20"| SERV
  C3 -->|"GPIO21 + 100 Ω"| MOS["N-MOSFET + diyot"]
  MOTORREG["Motor anma geriliminde kaynak"] --> MOTOR["Titreşim motoru"]
  MOTOR --> MOS
  GND["Tüm GND ortak"] --- C3
  GND --- REG
  GND --- MOTORREG
```

[Pinlerin tamamı](pinler.csv).
MAX98357A hoparlör uçları köprü tipidir, GND'ye bağlama. Motoru GPIO'dan sürme.
MOSFET gate 100 Ω seri, 100 kΩ pull-down, diyot katodu motor +, anodu motor −.
GPIO21 boot UART riski; motor besleme jumper'ı başlangıçta kapalı.
GPIO20/21 UART0 ile ortak; native USB CDC kullan, breakout kartın yollarını doğrula.
USB ve harici 5 V hattını rastgele birbirine bağlama; yalnız ortak GND.
470–1000 µF kondansatör, önce gerçek akım ve gerilim ölçümü.
LiPo 1000 mAh etiketi güvenli deşarj akımı değildir. Koruma, şarj, boost ve güç yolu
doğrulanmadan pili bağlama. Pil rezervi yalnız mekanik.

## 3. Elektronik testi
1. OLED ve TTP223, seri 115200. `cmd gozkirp` ve dokunma.
2. INMP441: L/R GND, SD GPIO3. `rms` ile sessizlik/konuşma.
3. MAX98357A: düşük `volume 20`, `cmd merhaba`, sonra mikrofon dönüşü.
4. Her SG90 ayrı, horn sökülü; 90° merkez. Pan 65–115°, tilt 77–103° başlangıç.
5. MOSFET/diyot ayrı test; ancak sonra ENABLE_HAPTIC=true. Sıkışırsa gücü kes.
6. `stats`, min heap, kaynak voltajı, brownout/ısı.

## 4. Üst üste montaj
- Alt: pil yalnız rezerv, raf ve vidalar hücreye basmaz. Raf 1: C3 + amp + MOSFET + kondansatör.
- Raf 2: güç kartı rezervi, ortada dik pan servo. Hoparlör ön, titreşim arkada.
- Pan horn yoke'a; tilt servo gövdesi başa, horn sabit yoke'a, karşı mil serbest dönmeli.
- OLED, mikrofon, TTP223 başta; iki joiner M2 ile gevşek sabitlenir.
- Kablo bükülmesi, port hizası, anten çevresi, bütün hareket sınırlarını prova et.
- [Türkçe ses eğitimi](EGITIM.md), [Android panel](AG_VE_ANDROID.md), [kabul testi](TEST_PLANI.md).
Hiçbir geometrik/derleme testi fiziksel ürün onayı değildir.

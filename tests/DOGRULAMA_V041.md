# MINO v0.4.1 OVAL — ayrı iki model incelemesi

## 1. Mekanik (GPT-6.3 Astra)
Actual SCAD/STL, 0,2 mm grid occupancy screen. İlk incelemede rulman yuvalarını kapatan union destekleri ve gövde/floor, tray/PCB, bridge/gear, carrier/dock, dock/head, head halves, mic/TTP/speaker çakışmaları bulundu. Çakışmalar, LED yuvası, kablo ve baş pabucu revize edildi. Birleşik gövdede raf takma kısıtı görüldü; iki yarım gövde, iki arka M2 ve dört alt M2 önerisi uygulandı. Arka başa dört M2 vida erişimi eklendi.

- [Nötr 45 parça/zarf, 990 çift](../mechanical/v04/tests/MONTAJ_V04.txt): örneklenen çakışma 0; 2 gövde yarısının düz Y takılması (29 sabit parça), arka kapağın 9 sabit parça karşısındaki takılması, 6 vida erişim probu Ø4,2/2,0/1,6 geçti.
- [Geometri](../mechanical/v04/tests/DOGRULAMA_V04.txt): kapalı STL ağları, 527 ideal baş pozu (yalnız kabuk), 4,68 mm min düşey ayrım, 10 gövde zarfı/45 AABB çifti; nominal yatak boşlukları; yaklaşık diş örneklemesi.
- [Baş ve lazer](../mechanical/v04/head/Test/DOGRULAMA.txt): kapalı DXF/SVG konturları, kalıp R48,5, dış mastar R51,5 ve 58 mm orta yay. 
- Dijital tarama tek nötr poz ve sonlu çözünürlük; boy/baş çapı, gerçek vida ucu ve tornavida sapı, kablolar, servo ears/spline, mandal, tutucu, yapıştırıcı, yük ve gerçek üretim toleransı dahil değildir. Mekanizma yük altında kabul edilmedi.

## 2. Firmware ve elektrik (GPT-6.2 Sol)
Gerçek ESP32-C3 hedef derlemesi, Arduino-ESP32 3.3.5, 4 MB Huge APP ve native USB CDC:
| Profil | Flash (B) | Global RAM (B) | Statik kalan (B) |
|---|---:|---:|---:|
| v0.3 SSD1306 | 1.603.758 | 100.204 | 227.476 |
| v0.4.1 SH1106 disarmed | 1.597.648 | 100.196 | 227.484 |
| v0.4.1 SH1106 armed test | 1.605.098 | 100.220 | 227.460 |

Host testleri: 40.401 mikser kombinasyonu, iki yeni disarmed/armed PWM mock profili, kısmi PWM attach, jog sınırı ve merkeze dönüş; warnings-as-errors + UBSan. CDC kapalı armed host derlemesi beklenen hatayla durdu. ELF sembollerinde v0.3/armed LEDC bağlama var, disarmed yok. 4/4 sentetik ses sınıflandırması sadece ton; fabrika insan sesi modeli boş. 131 eski geometri ve bridge testleri geçmiş. Yeni I2S TX auto-clear ve servo davranış hataları düzeltildi. INMP441 16 kHz × 64 BCLK ve MAX98357A 32-bit standart I2S uyumlu nominal konfigürasyon; C3'te tek I2S, RX/TX yarım dupleks. Statik RAM çalışma anı heap garantisi değil. GPIO20 UART0 RX/GPIO21 TX; USB native CDC, gerçek kartta scope/elektrik testi gerekli.

## 3. Kabul edilmemiş işler
Fiziksel donanım/servo/kaplin/yatak yükleri, vida pilotu ve diş tutunması, raf/deck/bridge sabitleme ve tornavida erişimi, mandal, mikrofon ve hoparlör kanalı, PCB delikleri, gerçek kablo/termal/optik ve LiPo/şarj testleri. Hareket kapalı. Android APK önceki v0.3 (telefon testi ve yeniden derleme yok). Türkçe insan sesi eğitimi yok. Ürün hayvan zekâsı değildir.

[TR montaj ve devreye alma](../docs/MINO_V041_MONTAJ.md) · [CI](../.github/workflows/ci.yml)

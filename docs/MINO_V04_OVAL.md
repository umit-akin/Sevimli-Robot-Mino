# MINO v0.4.1 OVAL — yeni firmware ve elektronikleri

Deneysel mekanik ön sürüm, gerçek cihaz montajı yapılmadı. [Yeni mekanik dosyalar](../mechanical/v04/README.md), [CAD render](../mechanical/v04/MINO_v04_oval_CAD.jpg), [test](../tests/DOGRULAMA_V041.md) · [görselli güncel montaj](MINO_V041_MONTAJ.md).

## Bağlantı

Eski GPIO eşlemesi aynıdır. Yeni modda GPIO0 sol, GPIO20 sağ SG90. 1.3 inç 128×64 I2C OLED muhtemelen SH1106(G); kontrolcüyü doğrula. 3,3 V uyumlu OLED SDA4/SCL5, TTP223 OUT1; INMP441 BCLK6/WS7/SD3, L/R GND(sol), 3.3V/GND. MAX98357A BCLK6/WS7/DIN10, 5V harici kaynak. Hoparlör SPK+ ve SPK− köprü çıkışının hiçbir ucunu GND'ye bağlama. Motor PWM0/20, titreşim MOSFET gate21 (varsayılan kapalı). Native USB CDC; GPIO20/21 UART0 RX/TX ile paylaşılır. Etkin servo profilinde CDC On Boot zorunlu; GPIO20 üzerinde harici aktif UART TX olmamalı. Harici akım sınırlamalı 4,8–5 V servo/amp kaynağı ve ortak GND, ESP32 regülatöründen motor gücü geçirme. LiPo ve şarj/boost gerçek akım sınırı, koruma ve şeması teyit edilmeden bağlama.

Baş konnektörü: 3,3 V/GND, SDA/SCL, OUT, BCLK/WS/SD = 8 iletken; hoparlör başta ise iki SPK iletkeni daha, ayrı bükümlü çift. Esnek kablo, hareket payı ve strain relief. LED penceresi gerçek şarj kartı ışığını optik kanalla aktarır; GPIO gerekmez.

## Derleme

Arduino ESP32 3.3.5; Adafruit SSD1306 2.5.18, SH110X 2.1.15, GFX 2.0.1, BusIO 1.17.4, NimBLE-Arduino 2.6.1.
Eski varsayılan v0.3 korunur. Yeni profile MINO_V04=1 ver; ekran seçimi MINO_OLED_SH1106=1. 0x3C/0x3D taraması yapılır; adres sürücü tipini tespit etmez. OLED 3,3 V uyumunu doğrula.
Arduino CLI:

    arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=huge_app,FlashSize=4M --build-property 'compiler.cpp.extra_flags=-DMINO_V04=1' MINO_C3

Arduino IDE: config.h içindeki MINO_V04 varsayılanını 1 yap; MINO_NECK_ARMED 0. Yeni modda servo kapalı, önce ekran/mikrofon/dokunma. SH1106 değilse MINO_OLED_SH1106=0. İki servo ve dişli yüksüz kalibre edilip hareket payı/akım/ısı teyit edilmeden MINO_NECK_ARMED=1 yapma. LEFT_SIGN/RIGHT_SIGN ve LEFT_CENTER/RIGHT_CENTER gerçek hareket yönü/merkezine göre. Yerel USB seri 115200:

    neck status
    neck center
    neck jog 2 0
    neck jog 0 2

Jog yerel, artık boşta kesilen PWM merkez komutuyla yeniden merkez darbesi verir; kanal hazır değilse hata bildirir. Sınırlar pitch ±8, yaw ±15, motor ±20; geri merkeze döner. İki PWM kanalının attach başarısı gerekir. Fiziksel servo kablosu/sıkışma geri bildirimi yok. Boşta PWM kesilir, dengesiz başın düşmesini fiziksel olarak önle.
Çevrim dışı Türkçe TinyML, kişiselleştirme, dokunma/ruh hali, BLE/Wi-Fi ve Android protokolü korunur. Android APK v0.3 yeniden derlenmedi; gerçek telefon/kart testi yok. Mikrofon/hoparlör yer değiştiği için yeniden örnek topla. Konuşma eğitim modeli eğitilmemiştir, sentetik ton testi insan sesi başarımını göstermez. Eski PDF v0.3 içindir.

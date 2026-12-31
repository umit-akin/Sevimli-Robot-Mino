# Mino — Sistem mimarisi

[← Proje ana sayfası](../README.md) · [Güncel denetim ve analiz](GUNCEL_DURUM.md)

Aşağıdaki grafikler güncel kaynak yapısını ve donanım tasarımını özetler. Yeni geniş boyun ve çift titreşim isteğe bağlıdır, fiziksel kabul gerektirir. Mimari grafikler kablo şemasının yerine geçmez.

## 1. Sistem görünümü

```mermaid
flowchart TB
  PERSON["Kullanıcı"]
  subgraph ROBOT["Gerçek robot"]
    MIC["INMP441 mikrofon"]
    TOUCH["TTP223 dokunma"]
    CORE["ESP32-C3 firmware<br/>Davranış · öğrenme · yaşam"]
    DB["NVS<br/>Çift yuvalı kalıcı kayıt"]
    OLED["OLED ekran"]
    SOUND["MAX98357A ve hoparlör"]
    NECK["SG90 pan / tilt"]
    MOTOR["MX1508 + 2 coin motor<br/>İsteğe bağlı"]
    MIC --> CORE
    TOUCH --> CORE
    CORE <--> DB
    CORE --> OLED
    CORE --> SOUND
    CORE --> NECK
    CORE -.-> MOTOR
  end
  subgraph PHONE["Android uygulaması"]
    UI["Mino arayüzü"]
    REAL["Gerçek robot modu"]
    VIRTUAL["Sanal Mino<br/>Firmware tabanlı WebAssembly"]
    PROFILE["Yerel profil"]
    UI <--> REAL
    UI <--> VIRTUAL
    VIRTUAL <--> PROFILE
    REAL <-->|Uygun BLE eşitlemesi| PROFILE
  end
  PERSON --> TOUCH
  PERSON --> MIC
  PERSON --> UI
  REAL <-->|Kimlik doğrulamalı BLE| CORE
```

Gerçek robot ve Sanal Mino ayrı kullanım modlarıdır. Uygulama gerçek bağlantıdayken robotun OLED tamponunu gösterir; Sanal Mino firmware mantığını telefon içinde çalıştırır. Temel kullanım internet bağlantısı gerektirmez. İsteğe bağlı çevrim içi özellikler telefon üzerinden kullanıcı ayarıyla çalışır.

## 2. Firmware ve canlı eşitleme

```mermaid
flowchart TB
  IN["Mikrofon, dokunma ve yetkili telefon komutları"] --> CMD["Komut ve olay katmanı"]
  CMD --> LIFE["Davranış, kişilik, öğrenme ve yaşam"]
  LIFE --> SAVE["Kalıcı profil / NVS"]
  LIFE --> MOTION["Açı sınırı ve hareket denetimi"]
  LIFE --> FACE["OLED çizim ve animasyon"]
  LIFE --> AUDIO["Ses / konuşma / dans"]
  LIFE --> SLEEP["Uyku ve dijital saat"]
  SLEEP --> FACE
  MOTION --> STATE["Canlı durum ve olay paketleri"]
  FACE --> FRAME["Gösterilen OLED karesi"]
  FRAME --> LIVE["Canlı yayın ve oturum doğrulaması"]
  STATE --> LIVE
  LIVE --> BLE["BLE bildirimi"]
  BLE --> VERIFY["Android tam kare ve bütünlük doğrulaması"]
  VERIFY --> DISPLAY["Robot ekranı ve baş açısı"]
```

| Katman | Kaynak / açıklama |
| --- | --- |
| ESP32-C3 firmware | [Arduino kaynak klasörü](../yazilim/MINO_C3); [ayarlar](../yazilim/MINO_C3/config.h). |
| Komut ve canlı veri | [Canlı paket protokolü ve ekran eşitleme](ESITLEME.md). |
| Yaşam ve öğrenme | [Yaşam evreleri](YASAM_V093.md), [eğitim](EGITIM.md). |
| Android uygulaması | [Uygulama kaynağı ve kılavuz](../android/README.md). |
| Uyku, motor ve geniş boyun | [Güncel kaynak yaması](YAMA_BOYUN_UYKU_TITRESIM.md). |

[Fiziksel eşleştirme ve HMAC doğrulama akışı](AG_VE_ANDROID.md). Eski şifresiz HTTP kumanda yolu kapalıdır. [Ayrı Wi-Fi servis mimarisi ve yayın güvenliği](BAGLANTI_V095.md).

## 3. Donanım: besleme ve hareket

```mermaid
flowchart TB
  ADAPTER["5 V / 3 A adaptör"] --> F1["F1 servo koruması"]
  ADAPTER --> F2["F2 elektronik koruması"]
  F1 --> SERVOS["İki SG90 servo"]
  F2 --> AMP["MAX98357A"]
  AMP --> SPEAKER["Hoparlör"]
  F2 --> USBISO["D1 + JP1"]
  USBISO --> ESP["ESP32-C3"]
  ESP --> SENSORS["3,3 V: OLED, INMP441, TTP223"]
  ESP -.->|GPIO 0 ve 20| SERVOS
  ESP -.->|I2S| AMP
  REG["Ayrı regüle 3,0 V motor beslemesi<br/>Kapasite ölçümle seçilir"] --> MX["MX1508"]
  ESP -.->|GPIO 21 ortak kontrol| MX
  MX --> M1["Coin motor 1"]
  MX --> M2["Coin motor 2"]
```

Bütün GND bağlantıları ortaklanır. Kesikli oklar denetim sinyallerini temsil eder. USB takılıyken JP1 ve adaptör ayrımına dikkat edilir. Motorlar ESP32'nin 3,3 V pininden beslenmez. MX1508 ve yeni motorlar stok akım bütçesine dahil değildir. Açılışta GPIO21 UART etkisi kontrol edilmelidir. Tam kablo tablosu için [Kablolama](KABLOLAMA.md) ve [titreşim bağlantısı](YAMA_BOYUN_UYKU_TITRESIM.md).

## 4. Uyku ve uyanma akışı

```mermaid
flowchart TD
  AWAKE["Uyanık / etkileşim"] --> IDLE{"3 dakika etkileşim yok,<br/>bağlantı kesildi veya uyku komutu?"}
  IDLE -->|Hayır| AWAKE
  IDLE -->|Evet| ANIM["Uyku animasyonu"]
  ANIM --> STOP["Merkezleme ve servo PWM durdurma<br/>Titreşim iptali"]
  STOP --> CLOCK["Düşük kontrastlı dijital saat"]
  CLOCK --> WAKE{"Baş dokunuşu / sesli uyanma<br/>veya gerçek bağlantı yeniden kuruldu?"}
  WAKE -->|Hayır| CLOCK
  WAKE -->|Evet| AWAKE
  AWAKE -->|Kapat komutu| BYE["Veda, eğilme ve merkezleme"]
  BYE --> OFF["Tam kapatma: ekran kapalı"]
  OFF -->|Dokunma / uyanma| AWAKE
```

Saat Android telefonun yerel saatiyle eşitlenir. Güç kesilirse saat yeniden eşitlenene kadar bilinmez. Servo PWM durması motorun elektriksel besleme hattının kesilmesi değildir. Stok mekanik ve titreşim güvenlik varsayılanları korunur.

## 5. Mekanik mimari

| Katman | İşlev |
| --- | --- |
| Taban ve şasi | Elektroniği ve servo taşıyıcıyı destekler; yeni yuvalar iki motoru tabanda simetrik konumlandırır. |
| Pan servo ve döner tabla | Başın yatay hareketi; yazılım ±25°. |
| Tilt direği, kafa kabuğu ve flex boyun | Stok ±10°; yeni uyumlu parçalarla fiziksel doğrulamadan sonra ±15° yazılım sınırı. |
| OLED ve kafa elektronikleri | Mimik, dokunma ve ses etkileşimi. |
| Mıknatıslı aksesuarlar | Çıkarılabilir, motoru olmayan aksesuarlar. |

[Montaj çizimleri ve animasyonlar](GORSELLER.md) · [Mekanik kaynak ve baskı](../mekanik/README.md) · [Güncel denetim sonuçları](GUNCEL_DURUM.md).

[← Ana sayfa](../README.md)

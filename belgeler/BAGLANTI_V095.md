# Mino v0.9.5 — Bağlantı protokolleri ve güncelleme

[Proje ana sayfası](../README.md) · [Kullanım](AG_VE_ANDROID.md) · [Mimari](MIMARI.md)

## 1. Bluetooth — fiziksel onay

```mermaid
sequenceDiagram
    actor Kullanici
    participant OLED as Mino / fiziksel baş
    participant APK as Android
    participant NVS as Robot NVS
    Kullanici->>OLED: 5–8 saniye basıp bırak
    OLED-->>Kullanici: MINO-kimlik ve 6 rakam, 30 sn
    Kullanici->>APK: Kimlik ve güncel kod
    APK->>OLED: Yalnız seçilen robotta BLE eşleştirme
    Note over OLED,APK: Şifreli, MITM doğrulamalı BLE
    OLED-->>APK: Robot kimliği ve rastgele oturum meydan okuması
    APK->>OLED: Geçerli kod + yeni 256 bit anahtar
    OLED->>NVS: Yeni anahtarı yaz, eskiyi iptal et
    OLED-->>APK: HMAC kimlik kanıtı
    APK->>APK: Kimlik, BLE adresi ve anahtar (Keystore)
    APK->>OLED: Yetkili komutlar / profil / OLED
    Note over OLED,APK: 120 sn içinde eşleşme yoksa pencere kapanır
```

Sonraki bağlantıda geçici kod kullanılmaz. Telefon yalnız kayıtlı adresi arar; robot kimliği ve iki yönlü HMAC-SHA256 doğrulaması yapılır. BLE kimliği tek başına yetki sağlamaz. Yeni fiziksel eşleşme eski telefonun anahtarını geçersiz kılar. Süre dolarsa önceden kayıtlı anahtar korunur; hiç eşlenmemiş robot BLE'yi kapatır.

| Süre | İşlev |
| --- | --- |
| 0,85–5 sn bırakma | Uyku / uyanma, aktif dersin sonucu |
| 5–8 sn bırakma | Fiziksel eşleştirmeyi başlat |
| 8 sn basılı | Vedalı kapanış |
| 30 sn | Kod yenilenir |
| 120 sn | Eşleşme penceresi kapanır |

## 2. Wi-Fi — dışa dönük servisler

```mermaid
flowchart LR
  APK["Son doğrulanmış Android telefonu"] -->|"Şifreli BLE · SSID/parola"| C3["ESP32-C3"]
  C3 -->|"2,4 GHz STA"| ROUTER["Ev ağı"]
  C3 -->|"TLS 8883 · kullanıcı/parola + CA"| MQTT["Yerel MQTT broker"]
  MQTT -->|"Retained discovery + durum"| HA["Home Assistant"]
  C3 -->|"HTTPS · güvenilen CA"| GH["GitHub Releases API"]
  GH -->|"Sürüm bilgisi (dosya kurulmaz)"| C3
  C3 -->|"HTTPS · açık izin + kısa metin"| AI["Yapılandırılan AI servisi"]
  AI -->|"İzinli tepki listesi"| C3
  BLOCK["Eski HTTP kumanda / robot AP"] -.->|"Kapalı"| C3
```

- Telefon üzerinden Ayarlar → Robotun Wi-Fi bağlantısı → ağı kaydet. Bilgiler yalnız yetkili BLE oturumundan veya fiziksel USB bakım kanalından kabul edilir, arka planda yeniden bağlantı denenir.
- Gerçek robot Wi-Fi sunucusu açmaz; MAC/robot adına göre başka telefonlardan komut kabul etmez. Wi-Fi hizmetleri dışa dönüktür; Bluetooth eşleştirmesinin yerine geçmez.
- Home Assistant MQTT keşfi, kimliğe bağlı tokluk, bağ, enerji, uyku sensörleri ve çevrimiçi durum (LWT) yayımlar. TLS broker sertifikası doğrulanır. İlk sürüm **salt okunur telemetri**, MQTT'den motor/komut kabul edilmez.
- GitHub API yeni firmware içeren sürümü arar, OLED'de yeni yazılım bildirimi gösterir. Otomatik indirme/flash veya imzasız OTA yoktur. Elle sürüm denetim düğmesi kullanılabilir.
- AI hizmeti HTTPS ile, yalnız Usta ve üzeri evre, kullanıcı izni ve yetkili telefondan açık istekle çalışır. Robotun doğrudan gönderdiği istek en çok 110 bayt metin ve yaşam evresidir; mikrofon, öğrenilmiş sesler ve anılar gönderilmez. Tepki izin listesi sınırlıdır. Tam yazılı yanıtı görmek için mevcut telefon üzerinden AI işlevini kullan.
- Wi-Fi işçisi ayrı düşük öncelikli FreeRTOS görevinde çalışır. Yetersiz bellek, bağlantı veya doğru saat yoksa TLS işlemi başlatılmaz; bağlantı kontrolü zaman sınırlıdır. Gerçek cihaz bellek, eşzamanlı BLE/Wi-Fi ve broker kabulü yapılmalıdır.

### Yerel yapılandırma

Arduino IDE kütüphanelerine PubSubClient 2.8 ve ArduinoJson 7.4.2 ekle. `net_secrets.example.h` dosyasını **yerel** `net_secrets.h` olarak kopyala. Hiçbir parolayı GitHub'a yükleme.

| Hizmet | Gerekli özel ayar |
| --- | --- |
| Home Assistant MQTT | `MINO_MQTT_HOST`, `MINO_MQTT_PORT` (8883), `MINO_MQTT_USER`, `MINO_MQTT_PASSWORD`, `MINO_MQTT_CA` PEM; broker sertifikası hostname ile uyuşmalı |
| GitHub | `MINO_GITHUB_CA` geçerli güven zinciri (PEM); yalnız sürüm meta verisi |
| AI | `MINO_AI_URL` HTTPS, `MINO_AI_CA` PEM, gerekiyorsa `MINO_AI_TOKEN` |

Varsayılan yayın kaynakları bu özel alanları boş bırakır: yapılandırılmamış hizmet ağa çıkmaz. Her robot için benzersiz MQTT kullanıcı kimliği ve konu erişim kısıtlaması önerilir (`mino/<kimlik>/#` ve o robota ait `homeassistant/sensor/mino_<kimlik>/+/config`). Robot flash'ına fiziksel erişime karşı NVS/firmware sırlarının donanım şifrelemesi garanti edilmez.

## 3. Yayın ve güncelleme

```mermaid
flowchart TD
  SRC["GitHub firmware + Android kaynak"] --> CI["C++/Node, ESP32, Android, mekanik ve belge denetimi"]
  CI --> VALID{"Tümü geçti mi?"}
  VALID -->|Hayır| STOP["Yayın yok"]
  VALID -->|Evet| SIGN["GitHub Secrets: önceki kalıcı imza"]
  SIGN --> CERT{"Eski v0.9.4 APK sertifikasıyla aynı mı?"}
  CERT -->|Hayır| STOP
  CERT -->|Evet| REL["v0.9.5 Releases · APK + firmware kaynak/binary ZIP + SHA256"]
  REL --> APP["Eski APK açılışta yeni sürümü bulur"]
  APP --> APPROVE["Kullanıcı onayı · paket ve imza denetimi"]
  APPROVE --> INSTALL["Android kurulum ekranı"]
  REL --> ROBOT["Robot HTTPS sürüm bildirimi"]
  ROBOT --> USB["İmzalı firmware OTA hazır olana dek kullanıcı onayıyla USB yükleme"]
```

APK'nın yerinde yükselmesi için önceki uygulamanın imzalama özel anahtarı gerekir. İş akışı, aynı sertifika parmak izi doğrulanmazsa yayın yapmaz. GitHub Actions'ta `MINO_KEYSTORE_BASE64`, `MINO_STORE_PASSWORD`, `MINO_KEY_ALIAS`, `MINO_KEY_PASSWORD` dört gizli değer olarak tanımlanır. Özel anahtarı/parolayı kaynak dosyasına, issue'ya veya sohbete koyma. Release başarılı olduktan sonra ana sayfa ve QR güncellenir; eski sürümler arşivde kalır. Sonraki sürümlerde versionName, versionCode, sürüm notu ve QR yenilenir; ana dalda açık `[MINO-YAYIN]` işaretiyle aynı dört gizli değer ve v0.9.4 sertifika doğrulaması yeniden kullanılır.

## 4. Kabul denetimi

- İki robot ve iki telefonla kimlik, yanlış kod, zaman aşımı ve eski yetki iptali.
- Android sistem eşleştirme penceresi, izin reddi, tekrar bağlantı, Bluetooth/STA aynı anda çalışma ve uyku.
- Mosquitto TLS: yanlış CA/parola ile bağlantı reddi, doğru CA ile keşif, broker kesintisi ve LWT.
- GitHub CA hatası/çevrimdışı durum, yeni sürüm bildirimi; kesinlikle otomatik flash olmamalı.
- AI izin kapalı, düşük yaşam evresi ve geçersiz eylem reddi; çevrimiçi izinli istek ve hareketin sabit kalması.
- İmza doğrulaması: eski APK ile eşleşmeyen sertifikada yayın yok. Gerçek telefonda veriyi koruyarak güncelleme.

# Güvenli Bluetooth eşleştirme — v0.9.5

[Proje ana sayfası](../README.md) · [Android kullanım kılavuzu](../android/README.md) · [Robot yazılımı](YAZILIM.md)

> Hem Android APK hem ESP32-C3 firmware v0.9.5 gerekir. Eski sabit PIN ve şifresiz HTTP kumandası gerçek robotta artık kullanılmaz; ev Wi-Fi ağı dışa dönük servisler için korunur. İlk fiziksel kabul gerçek telefon ve gerçek robotla yapılmalıdır.

## İlk bağlantı veya yeni telefon

1. Mino'nun başına **5 saniye basılı tut ve bırak**. 8 saniye boyunca tutarsan eşleştirme yerine vedalı kapanış olur.
2. OLED'de **MINO-** ile başlayan 12 onaltılık karakterli robot kimliğini, büyük 6 rakamlı kodu ve kalan süreyi gör.
3. Uygulamada Ayarlar → Bağlantı → **Eşleştir / kodu yenile**. Kimliği ve o anda gösterilen kodu gir. Android Bluetooth eşleşme penceresi açarsa aynı güncel kodu gir.
4. Kod 30 saniyede bir yenilenir, toplam pencere 120 saniyedir. Süre dolarsa yeni kodla tekrar dene; toplam süre bittiğinde başına yeniden 5 saniye bas. Beş yanlış uygulama kodu denemesi pencereyi kilitler.
5. Başarıdan sonra yalnız son eşleştirilen telefon yetkilidir. Anahtar telefonun Android Keystore korumalı saklama alanında, robotun anahtarı NVS'de saklanır. Daha sonra **Kayıtlı Mino’ya bağlan** düğmesini kullan.
6. Eski Android Bluetooth bağı sorun çıkarırsa, Android Bluetooth ayarlarında ilgili MINO cihazını unut, ardından fiziksel eşleştirmeyi yeniden yap. Robotun öğrenilmiş profili ayrı kalır. Başarılı eşleşmeden önce eski anahtar silinmez.

Telefon uzaktaysa veya eşleşme olmazsa Mino normal çevrimdışı yaşamına döner. Daha önce eşlenmişse yalnız kayıtlı anahtar yeniden bağlantı sağlayabilir; hiç eşlenmemişse BLE kapanır. İzin verilen eski telefon da yeni fiziksel pencere boyunca komut gönderemez. Bağlantı doğrulanmadan motor, ayar, profil veya OLED verisi açılmaz.

## Güvenlik akışı

```mermaid
flowchart TD
  A["Normal çevrimdışı Mino"] --> B{"Gerçek başa 5–8 sn basıp bırakıldı mı?"}
  B -->|Hayır| A
  B -->|Evet| C["120 sn eşleştirme · her 30 sn yeni kod"]
  C --> D{"Kimlik, şifreli BLE ve güncel kod doğru mu?"}
  D -->|Hayır| E{"120 sn doldu mu?"}
  E -->|Hayır| C
  E -->|Evet| A
  D -->|Evet| F["256 bit yeni anahtar · eski anahtar iptal"]
  F --> G["Kayıtlı kimlik + adres + karşılıklı HMAC doğrulaması"]
  G --> H["Yetkili kontrol ve canlı OLED"]
```

## Teknik protokol

- BLE hizmeti `EA2C2200-7816-437E-8BD8-E2F04C39C501`. Kimlik fabrika eFuse MAC tabanlıdır, değiştirilebilir robot adı yetki vermez.
- `2206` şifreli ve MITM kimlik doğrulamalı BLE yetkilendirme kanalı; rastgele oturum meydan okuması, fiziksel pencerede OTP ile yeni anahtar, sonraki bağlantılarda HMAC-SHA256 ile karşılıklı doğrulama. Tek kullanımlık meydan okuması ve bağlantı nesli eski paketlerin tekrarını engeller. MAC/kimlik tek başına güvenlik kanıtı değildir.
- `2201` komut, `2202` durum, `2203` ayarlar, `2204` canlı bildirim, `2205` profil. UUID'nin geri kalanı aynıdır. Yetki alınmadan komutlar ve özel veriler kapalıdır. Eski `PIN|komut` biçimi gerçek robotta kaldırılmıştır. Eşleştirme için MTU en az 115 gerekir.
- Yeni anahtar Android SecureRandom ile 256 bit üretilir; geçici kod saklanmaz. ESP32 RNG radyo başladıktan sonra kullanılır. Robot NVS'si fiziksel flash erişimine karşı şifreli depolama garantisi vermez.
- USB seri port fiziksel bakım kanalı olmaya devam eder. Robotu devrederken `reset YES` kullan (profil ve eşleşme silinir, dikkat).

## Çevrim içi mod

Hava durumu ve isteğe bağlı yapay zekâ isteğini telefon yapar; robot yalnız kısa izinli tepkiler alır. Mikrofon sesi gönderilmez. Wi-Fi ağını yalnız yetkili Bluetooth üzerinden tanımla. Eski yerel HTTP kumandası kapalıdır; robotun doğrulanmış TLS üzerinden GitHub sürüm denetimi, MQTT keşfi ve isteğe bağlı AI tepkisi kullanılabilir. [Wi-Fi mimarisi ve kurulum](BAGLANTI_V095.md#2-wi-fi--dışa-dönük-servisler). Sanal Mino'nun cihaz içi benzetimi ağ erişimi sağlamaz.

## Kabul denemesi (gerçek cihaz)

- İki ayrı Mino açıksa uygulamanın yalnız ekranda yazan kimliğe gitmesini dene.
- 29, 30, 119 ve 120. saniyelerde geçerli/eski kodu dene; 5 hatadan sonra giriş reddedilmeli.
- Eşleş, yeniden başlat, kayıtlı telefonla bağlan; farklı telefonla fiziksel yeniden eşleştirme yap ve eski telefonun bağlanamadığını kontrol et.
- 8 saniye kapanış, kısa uyku, 2 dakika zaman aşımı, radyo kopması, uygulamadan çıkış/dönüş, OLED eşitleme ve mekanik sınırları denetle.
- NVS yazma sorunu, izin reddi, Android eşleşme istemi ve farklı Android üreticilerinde MTU davranışı fiziksel test gerektirir.

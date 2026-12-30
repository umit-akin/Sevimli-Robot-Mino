# Geliştirme önerileri

Sıra, faydaya ve riske göre. İlk iki madde bitmeden diğerlerine geçme.

## Önce yapılacaklar

1. **Servo ölçümü ve kuponlar.** Kalan en büyük belirsizlik bu. Küçük parçalar, bir akşamda sonuç verir.
2. **Masada elektronik.** Mikrofon, ses ve dokunma gövdeden önce çalışsın ([TEST_PLANI.md](TEST_PLANI.md) B ve C).

## Kısa vade

| Öneri | Neden | Emek |
|---|---|---|
| Metal dişli MG90S servo | SG90 ile hemen hemen aynı ölçüde, dişlisi daha dayanıklı. Kulak yüksekliğini ölç | Az |
| Kendi sesinle fabrika modeli | 10–20 örnekle `araclar/train_model.py` bir başlangıç modeli üretir; silinse de geri gelir | Orta |
| Hareket sırasında ses | Şimdi robot hareket ederken dinlemiyor; motor gürültüsü örnekleriyle eğitilirse bu kısıt gevşetilebilir | Orta |
| Güç kartını baskı devre yap | Delikli plaket yerine 24,5 x 30 mm PCB, daha düzgün ve güvenli | Orta |
| Aksesuara göre tepki | Seri komut veya telefonla "kulak takılı" seçilir; Mino ona göre ses ve mimik yapar. Donanım gerektirmez ([araştırma](AKSESUAR_ALGILAMA.md), 1. adım) | Az |
| Yeni aksesuarlar | Şapka, gözlük, mevsim takımı. Yuva ölçüleri `olculer.scad` içinde, örnekler `aksesuar.scad` içinde hazır | Az |

## Orta vade

| Öneri | Neden | Emek |
|---|---|---|
| Gerçekten sallanan kol | Şimdi el ekranda sallanıyor. Robot kolu için üçüncü bir SG90 ve boş bir PWM bacağı gerekir; C3'te titreşimin GPIO21 bacağı kullanılabilir. Güç bütçesi ve gövde yeniden denetlenmeli | Orta |
| Uygulamada sabit imza anahtarı | Şimdi APK deneme anahtarıyla imzalı; başka yerde derlenen sürüm eskisinin üstüne kurulmayabilir | Az |
| Kablosuz güncelleme (OTA) | Gövdeyi açmadan yazılım yükleme. 4 MB flaşta iki uygulama bölümüne yer açmak için kütüphaneleri küçültmek gerekir | Orta |
| Home Assistant bağlantısı | Robotun durumu evde görünür, "biri geldi" gibi olaylara tepki verir. Yalnız yerel MQTT ile | Orta |
| Takılan aksesuarı algılama | Gizli mıknatısların arkasına I2C'li Hall algılayıcısı; hangi aksesuar olduğunu bilmek için kafanın arkasına NFC. RF şart değil ([araştırma](AKSESUAR_ALGILAMA.md), 2-4. adım) | Orta |
| BLE için eşleştirmeye özel PIN | Şimdi sabit PIN var; ekranda gösterilen rastgele PIN daha güvenli | Az |

## Uzun vade

| Öneri | Neden | Dikkat |
|---|---|---|
| ESP32-S3'e geçiş | Kayan nokta birimi, yapay zeka komutları ve iki I2S birimi: aynı anda dinleme ve konuşma, gerçek uyandırma kelimesi | Kart, pin ve güç düzeni değişir; ayrı sürüm (v1.x) olmalı |
| Pil | Taşınabilirlik | Korumalı pil, hazır şarj ve yükseltici modül, 3 A tepe akımı ve ısı denetimi gerekir. Kapanışa derin uyku da eklenmeli; dokunma bacağı GPIO1, C3'ü derin uykudan uyandırabilir. Adaptörlü sürüm iyice oturmadan başlama |
| Kamera veya mesafe algılayıcı | Yüze dönme | Boyundan geçen tel sayısı artar; VL53L0X gibi I2C algılayıcı mevcut hatta bağlanabilir |

## Bilerek yapılmayanlar

- **Diferansiyel boyun geri gelmemeli.** Bu boyutta basılı konik dişlinin boşluğu, sağladığı ±8° harekete yakın.
- **Bulut sesli yardımcı eklenmedi.** Projenin amacı internetsiz ve özel kalmak.

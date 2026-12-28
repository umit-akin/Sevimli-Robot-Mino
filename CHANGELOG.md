# MINO değişiklikleri

## 0.4.1 OVAL — 28.12.2026 / deneysel prototip
- Elektronik eklentisi: 5 STL (yeni kart rafı, 2 güç rayı, klips, kupon), M2 bağlantıları ve 4 pafta, konnektör listesi. İlk eski güç istifi kablo rotasını engelliyordu; boost Y−8, şarj Z26,9, coin X+27,5/Z6,5 rezervleri ile önden boş yol. 44+220 sayısal parça çifti, 10 raf deliği, 4 ray erişimi ve 2 gövde giriş yolu; Ø2,8 nötr geometrik prob. Gerçek 10 tel, dinamik servis halkası, kartlar, ısı/RF/pil henüz doğrulanmadı. Üretim kabuğu, boyun ve yazılım değişmedi.
- İlk baskı eklentisi: 6 STL, SG90/yatak/kablo kuponları, manuel boyun fikstürü. Üretim köprüsünde 3 tornavida erişim çakışması teşhis edildi; sadece test köprüsünde Y=−15 ayaklarıyla giderildi. 171 nötr çift ve 24 vida erişim probu sayısal geçti. Fiziksel ölçü formu ve montaj rehberi eklendi.
- README: güncel STL parçalarından oluşturulan üç açılı bitmiş ürün renderı ve yeniden üretilebilir Blender kaynağı.
- Yedi A3 teknik pafta: üç görünüş, patlatılmış montaj, A–A/B–B kesitleri, OLED/pilot/bant, lazer ve kalıp, vida/delik haritası, arka kapak ve gövde vida erişimi. PDF montaj kılavuzu ve düzenlenebilir oluşturma kaynakları.
- Rulman deliklerine giren taşıyıcı destekleri çıkarıldı; dış yatak merkezleri ±31,1 mm; dock anahtar ve kablo geçişi revize. Alt LED kabuk açıklığı 26×6; PCB ve sensör zarfları düzeltildi.
- Sökülebilir iki gövde yarısı, iki arka M2 ve dört alt M2; baş arka kapağı dört M2; 1 mm/yan anahtar serbest geçmesi. Gerçek servo kaplinleri, raf/deck/bridge sabitlemesi ve mandalın fiziksel testi açık.
- Farklı iki modelle inceleme: mekanik GPT-6.3 Astra, yazılım GPT-6.2 Sol. 0,2 mm örnekleme ile 990 nötr parça çifti, radial gövde ve düz baş kapak montaj yolu, altı arka vida ekseni. Çakışma örneklenmedi; dinamik ve fiziksel test değildir.
- Devre dışı/başarısız PWM hareketlerinin ses algılamasını kesmesi ve boşta PWM kesildikten sonra merkez komutunun darbe vermemesi düzeltildi. I2S TX underrun sessizlik; armed profil native USB CDC zorunluluğu.
- Üç hedef derlemesi + host regresyonları başarılı. Eski v0.3 varsayılanı ve Android uygulaması korundu. Gerçek Türkçe veri eğitimi yapılmadı, fiziksel donanım ve telefon testi yok.

## 0.4 OVAL
Oval CAD kabuğu, kavisli PMMA, SH1106 opsiyonu, deneysel gizli diferansiyel profili. İlk STL ve sayısal kontroller; önceki sürüm Git geçmişindedir.

## 0.3
Arduino-ESP32 hedef derlemesi, Android debug APK, kişiselleştirme/öğrenme, BLE/Wi-Fi, masaüstü prototip.

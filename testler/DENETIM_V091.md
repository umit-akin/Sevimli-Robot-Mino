# v0.9.1 denetimlerini yeniden çalıştırma

Proje kökünde Python 3, g++ (C++17), Node.js ve gerektiğinde JDK 17 kullanın.
Fiziksel robot ve telefon olmadan çalışan testler gerçek donanımı temsil etmez.

- Tüm regresyon: `python testler/run_tests.py`
- Yeni denetimler: `python testler/run_tests.py denetim_girdi denetim_kayit denetim_profil`
- Eşitleme testlerinin hata yakalama becerisi: `python testler/esitleme/denetim_sinamasi.py`
- Elektronik ve belge: `python testler/elektronik_denetim.py`, `python testler/belge_denetimi.py`
- Dört ESP32-C3 derlemesi: `python testler/derleme_denetimi.py` (Arduino CLI ve belgelerdeki çekirdek/kütüphaneler gerekir).
- Ağ ve GATT zaman aşımı saf-Java testi: aşağıdaki sınıfları bir dizine derleyip çalıştırın (Android cihazına gerek yok).
  ```sh
  mkdir -p gecici/java
  javac -encoding UTF-8 -d gecici/java android/app/src/main/java/com/mino/companion/NetPolicy.java android/app/src/main/java/com/mino/companion/OpWatchdog.java testler/java/com/mino/companion/TestAudit.java
  java -cp gecici/java com.mino.companion.TestAudit
  ```
- Tarayıcı testleri: Playwright ve Chromium kurulu olmalı. `node testler/tarayici/esitleme.js` ve `node testler/tarayici/ekran.js`. İsteğe bağlı `MINO_CHROME` özel Chromium yolu, `MINO_OUT` çıktı klasörü. Varsayılan çıktı `gecici/denetim-v091`. Bunlar HTML/WASM ile çalışan uygulama kodunu, taklit Android köprüsünü ve sanal robotları dener; gerçek Android BLE/RF testini ikame etmez.
- Tam eşitleme ve bağlantı için `testler/esitleme` betikleri: ayrıntılar `belgeler/ESITLEME.md`. Kısa regresyon eşiği %96'dır; tekil farklar logda saklanır.
- Sanal WASM'ı yeniden üretmek için Emscripten 3.1.74 ve `testler/run_tests.py:sanal_flags` tanımlarıyla `testler/sanal_mino.cpp` dosyasını derleyin. APK'daki WASM, bu firmware'den yeniden üretilmiştir.

Güncelleme uyarısı: v0.9.1 robot firmware'i eski NVS kayıtlarını okur ve bir sonraki kayıt işleminde yeni CRC32 çift-yuva biçimine taşır. Eski sürüme dönerseniz v0.9.1'de kaydedilen ilerleme eski firmware'de görünmeyebilir. Herhangi bir NVS silme veya fabrika sıfırlamadan önce veriyi yedekleyin. Üretim anahtarı değil, deneme APK imzası kullanılmıştır.

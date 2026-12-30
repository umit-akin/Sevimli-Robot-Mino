# 🤖 Mino Android APK v0.9.0

**Test/ön sürüm — 30.12.2026**

Mino artık gerçek robot yanında olmasa da telefonda yaşayan sanal bir arkadaş. Besle, sev, oyun oyna ve ayarlarını değiştir. Gerçek Mino bağlandığında hangi profilin kullanılacağına sen karar ver.

<table>
<tr><td>

## [APK'yı indir](https://github.com/umit-akin/Sevimli-Robot-Mino/raw/main/android/yayin/v0.9.0/Mino-Android-v0.9.0-test.apk)

Android 8.0+ · APK test imzalı · Gerçek robot profil aktarımı için ESP32-C3 v0.9.0 ve şifreli Bluetooth gerekir.

- [Türkçe kullanım kılavuzu](KULLANIM_KILAVUZU.md)
- [ESP32-C3 robot yazılımı](kaynak/Mino-ESP32-C3-v0.9.0-kaynak.zip)
- [Android uygulama kaynak kodu](kaynak/Mino-Android-v0.9.0-kaynak.zip)
- [Derleme ve test kaynakları](kaynak/Mino-v0.9.0-yazilim-kaynak.zip)
- [SHA-256 kontrolü](SHA256.txt)

</td><td align="center">

<a href="https://github.com/umit-akin/Sevimli-Robot-Mino/raw/main/android/yayin/v0.9.0/Mino-Android-v0.9.0-test.apk"><img src="gorseller/qr-apk-indir.png" width="180" alt="Mino APK indirme karekodu"></a>

**Telefonla tara**

</td></tr>
</table>

## Ekranlar

<p align="center">
<img src="gorseller/01_sanal_mino.png" alt="Sanal yaşam ekranı" width="30%">
<img src="gorseller/05_esitleme_secimi.png" alt="Eşitleme yönü" width="30%">
<img src="gorseller/06_yukleme.png" alt="Eşitleme yükleme animasyonu" width="30%">
</p>
<p align="center">Sanal Mino · Eşitleme seçimi · Yükleme efekti</p>

<p align="center">
<img src="gorseller/03_egitim.png" alt="Ders ve eğitim" width="30%">
<img src="gorseller/02_ayarlar.png" alt="Ayarlar" width="30%">
<img src="gorseller/07_tamamlandi.png" alt="Eşitleme tamamlandı" width="30%">
</p>
<p align="center">Eğitim · Ayarlar · Başarılı aktarım</p>

*Görseller gerçek uygulama HTML/JS ve WebAssembly'den, Chromium mobil görünümünde alınmıştır. Robot bağlantısı ikinci bağımsız sanal firmware ile taklit edilmiştir; fiziksel robot veya Android telefon fotoğrafı değildir.*

## Nasıl çalışır?

1. APK'yı kur ve Mino'yu aç. Sanal Mino otomatik başlar. Deneyim ve ayarlar telefonda saklanır.
2. Gerçek robot için Ayarlar → robot PIN'i → Bluetooth ile bağlan.
3. **Evet:** telefondaki deneyim ve ayarlar robota aktarılır. **Hayır:** robotun kayıtları telefona alınır. **Vazgeç:** sanal Mino'ya dönülür.
4. Eşitleme sırasında yükleme efekti, doğrulanınca uyanış/silkeleme. Robot koparsa sanal Mino son doğrulanmış profilinden devam eder.

PIN, Wi-Fi parolaları, gerçek mikrofon eğitim örnekleri ve fiziksel kalibrasyon eşitleme dışıdır. Yerel Wi-Fi üzerinden kalıcı profil aktarımı yapılmaz. Ayrıntıları kullanım kılavuzunda oku.

## Denetimler

- [Teknik analiz](raporlar/ANALIZ_RAPORU.md)
- [Test raporu](raporlar/TEST_RAPORU.md)
- [Fiziksel kabul kontrol listesi](FIZIKSEL_TEST_LISTESI.md)
- [Derleme talimatı](DERLEME.md)

**Önemli:** Gerçek Android telefon ve fiziksel ESP32-C3 testi tamamlanmadı. Bu nedenle bu dosya yalnız test amaçlıdır; üretim sürümü değildir.

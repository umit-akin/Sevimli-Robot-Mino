# Mino proje çalışma ve yayın kuralları

- Güncel kaynakları koru. Değişiklikleri ana dalın güncel sürümü üzerine yap; geçmiş sürümleri ve kullanıcı çalışmalarını silme.
- Her yeni işlev veya düzeltmeyi test et. Android/firmware değişikliklerinde yazılım regresyonları, BLE ve Wi-Fi benzetimi, Android ve ilgili ESP32 derlemeleri; gerekliyse emülatör ve fiziksel kabul. Fiziksel test yapılmadıysa başarılı sayma; bilinen kusurları açıkça belirt.
- Yeni ikili sürümün Android versionCode/versionName ve firmware sürüm kodları uyumlu ve artan olmalıdır. Kalıcı APK imzası ve robot P-256 doğrulama anahtarı korunur. Eski sürüme dönme, imza atlama veya OTA uyumsuz donanımda zorla yükleme yapma.
- Her değişiklik ve sürüm için DEGISIKLIKLER.md kaydını güncelle; README.md en sonundaki **Güncelleme duyuruları** bölümünde tarihli, kullanıcıya anlaşılır bir kayıt ekle. Kaynak/test/gerçek yayın durumlarını ayrı belirt. MINO işaretlerini bozma.
- Yalnız başarılı denetimlerden sonra main dalına aktar. İmzalı dağıtım için .github/workflows/mino-release.yml yayın akışını kullan. Yayın için aynı imzalar ve kullanıcı kurulum onayı zorunlu. Sadece APK ve donanım profiline özel .mino güncelleme dosyaları eklenir; tam proje paketleri oluşturulmaz.
- Sürüm yayınlandıktan sonra Actions duyuru işi, ana sayfadaki duyuruyu ve APK indirme bağlantısını günceller. Yayın gerçekleşmeden indirme bağlantısını yeni sürüme değiştirme. İmzalı ilk kurulum ve OTA geçişi bir defalıktır; sonraki uyumlu sürümlerde temiz kurulum gerektirme.

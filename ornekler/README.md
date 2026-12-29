# Sentetik TinyML demo modeli

factory_model_synth.h: eSpeak NG ile Türkçe 16 etiket, 6 eğitim + 3 ayrı TTS ayarı test örneği/sınıf,
96 eğitim ve 48 test; 47/48 sentetik test. Aynı motorun sentetik konuşmasıdır; insan doğruluğu değildir.
Fabrika modelini otomatik etkinleştirmedik: kullanıcıya özel eğitim gereklidir ve yanlış tetikleme riski var.
Servolar kapalıyken (`MINO_NECK_ARMED=0`) dene. Önce mevcut `factory_model.h` dosyasını yedekle.
İstersen bu başlığı `yazilim/MINO_C3/factory_model.h` olarak kopyala ve yeniden derle; eski NVS kayıtları üstün gelir.
Hey etiketi "Hey Mino" içindir; isim değişince silinir. Fiziksel konuşma ile kalibre et.
```powershell
python araclar/make_demo_dataset.py demo_dataset
python araclar/train_model.py demo_dataset --output ornekler/factory_model_synth.h
```
eSpeak NG, Python 3, g++ ve ffmpeg gerekir (yalnız sentetik veri üretmek için; kendi kayıtlarınla eğitimde eSpeak gerekmez). Demo veri seti otomatik oluşturulur; kullanıcı kaydı içermez.

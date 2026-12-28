# Sentetik TinyML demo modeli

factory_model_synth.h: eSpeak NG ile Türkçe 16 etiket, 6 eğitim + 3 ayrı TTS ayarı test örneği/sınıf,
96 eğitim ve 48 test; 47/48 sentetik test. Aynı motorun sentetik konuşmasıdır; insan doğruluğu değildir.
Fabrika modelini otomatik etkinleştirmedik: kullanıcıya özel eğitim gereklidir ve yanlış tetikleme riski var.
Servo/haptik enerjisi ayrılmışken dene. Önce mevcut factory_model.h dosyasını yedekle.
İstersen bu başlığı MINO_C3/factory_model.h olarak kopyala ve yeniden derle; eski NVS kayıtları üstün gelir.
Hey etiketi "Hey Mino" içindir; isim değişince silinir. Fiziksel konuşma ile kalibre et.
```sh
python3 tools/make_demo_dataset.py demo_dataset
python3 tools/train_model.py demo_dataset --output examples/factory_model_synth.h
```
eSpeak NG, Python 3, g++, ffmpeg gerekir. Demo veri seti otomatik oluşturulur; kullanıcı kaydı içermez.

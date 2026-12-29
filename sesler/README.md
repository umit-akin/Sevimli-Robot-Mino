# Sentetik Türkçe robot sesi

Özgün 17 kısa cümle, eSpeak NG 1.52 yerel ses sentezi (tr+f3, pitch 77, speed 190) ile oluşturuldu.
Gerçek anime oyuncusu veya doğal konuşma taklidi değildir; yüksek perdeli, teknik robot sesi.
demo/ dizinindeki PCM16 mono 16 kHz WAV'lar, 270649 bayt PCM8 olarak firmware'e gömüldü.
Gerçek kartın hoparlör ses kalitesi ölçülmedi. Kullanıcının gerçek ses kaydı veya harici servis yok.
Kaynak metinler yanitlar.csv, üretim aracı araclar/make_demo_voice.py.

Kendi izinli kaydını bu dizine adlarıyla koy, sonra:
```powershell
python araclar/pack_voices.py sesler
```
16 kHz, mono, 16 bit WAV için ek program gerekmez; diğer biçimler için ffmpeg gerekir.
Hazır demoyu geri yüklemek için:
```powershell
python araclar/pack_voices.py sesler/demo
```
Her dosya max 5 s, toplam PCM8 max 480 KB; eksiklerinde kısa elektronik cıvıltı.
unknown ve dur kayıtları mevcut ama güvenlik nedeniyle reddedilen komut ve stop sessizdir.

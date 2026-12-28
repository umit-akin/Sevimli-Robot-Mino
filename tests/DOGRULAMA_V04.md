# v0.4 OVAL ayrı yazılım ve donanım kontrolü (önceki rapor)

**v0.4.1 incelemesi ve yeni ölçümler:** [güncel rapor](DOGRULAMA_V041.md).


## Yazılım: gerçek C3 hedef derlemeleri
Arduino ESP32 3.3.5, Huge APP / 4 MB:
| Profil | Flash | Global RAM | Statik RAM kalan |
|---|---:|---:|---:|
| v0.3 SSD1306 | 1.603.734 B (50%) | 100.204 B | 227.476 B |
| v0.4 SH1106, servo devre dışı | 1.597.502 B (50%) | 100.196 B | 227.484 B |
| v0.4 SH1106, test servo etkin | 1.604.952 B (51%) | 100.220 B | 227.460 B |

Statik rapor çalışma anı heap garantisi değildir. ESP32-C3 tek I2S RX/TX yarım dupleks düzeni korunur. Gerçek kartta I2S/PWM, ses, OLED, Wi-Fi ve BLE test edilmedi.
Host: C++ model/FFT, pet, telefon protokolü, 40.401 açı kombinasyonu, 4/4 sentetik ton sınıflandırması, WAV paketleme, 131 eski geometri ve 2 köprü testi geçti. Android APK korunmuştur; yeniden derleme ve telefon testi yoktur.

## Donanım / CAD
[Sayısal rapor](../mechanical/v04/tests/DOGRULAMA_V04.txt), STL kapalı ağlar, 10 modül zarfı/45 AABB çifti, 527 ideal baş pozu, nominal yatak boşlukları ve yaklaşık konik eşleşme örneklemesi. Görsel STL render, fiziksel cihaz değil. Diş teması/yük ve gerçek kaplin ölçüleri onaylı değil.

### Fiziksel kabul, yapılmadı
- [ ] PCB delikleri, pin header, SG90 spline/kulak, hoparlör OD/kalınlık, mikrofon port, pil/şarj/boost ölçüleri.
- [ ] Pleksi ışık geçirgenliği ve termal takım malzemesi; ısı ve genleşme.
- [ ] Gerçek dişli, mil, yatak, mandal, kapak emniyeti ve baş ağırlığı; sıkışma, parmak ve kablo koruması.
- [ ] Servo/amp tepe akımı, güç kaynağı, sıcaklık, pil koruması ve şarj.
- [ ] OLED, dokunma, mikrofon, ses/yankı, status LED ve iki servo yönü.
- [ ] Android ve gerçek Türkçe ses eğitimi, yanlış tetikleme.

Yalnızca deneysel ön sürüm. Hareket ilk kurulumda kapalı.

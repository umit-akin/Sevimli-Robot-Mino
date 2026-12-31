#pragma once
#include <stdint.h>

// MINO v0.9 ayarlari. Uc ana secenek derleme bayragiyla da verilebilir (-DMINO_NECK_ARMED=1 gibi).

// Boyun servolari asamali acilir. Ilk kurulumda 0 kalmali.
//   0 = servo cikisi yok (varsayilan)   1 = yalniz pan   2 = pan + tilt
#ifndef MINO_NECK_ARMED
#define MINO_NECK_ARMED 0
#endif
// 1 = SH1106 (1,3 inc modullerin cogu), 0 = SSD1306 (0,96 inc modullerin cogu)
#ifndef MINO_OLED_SH1106
#define MINO_OLED_SH1106 1
#endif
// Titresim motoru istege bagli. MX1508 veya MOSFET devresi kurulup denenmeden 1 yapma.
#ifndef MINO_HAPTIC
#define MINO_HAPTIC 0
#endif

#ifndef MINO_WIDE_TILT
#define MINO_WIDE_TILT 0 // sadece genis kabuklar takilip fiziksel dogrulama yapildiginda 1
#endif
#ifndef MINO_KAPAN_OZEL2
#define MINO_KAPAN_OZEL2 0 // ozel2 temizlenip "kapan" ile ogretildikten sonra istege bagli
#endif
#if MINO_WIDE_TILT != 0 && MINO_WIDE_TILT != 1
#error "MINO_WIDE_TILT 0 veya 1 olmali"
#endif
#if MINO_NECK_ARMED < 0 || MINO_NECK_ARMED > 2
#error "MINO_NECK_ARMED 0, 1 veya 2 olmali"
#endif

namespace Config {
// GPIO numaralari (D-pini degil). ESP32-C3 Super Mini.
// 2, 8 ve 9 acilis (strapping) pinleridir; bilerek kullanilmadi.
constexpr int SDA=4, SCL=5, BCLK=6, WS=7, MIC=3, AMP=10;
constexpr int TOUCH=1, PAN=0, TILT=20, HAPTIC=21;

constexpr uint8_t OLED_ADDR=0x3C;               // 0x3D de otomatik denenir
constexpr uint32_t I2C_HZ=400000;               // boyun kablosu uzunsa 100000 dene
constexpr uint32_t SLEEP_ANIM_MS=4200;         // esneme ve uyku, ardindan dusuk kontrastli saat

constexpr bool TOUCH_ACTIVE_HIGH=true;
constexpr bool PAN_ARMED=MINO_NECK_ARMED>=1, TILT_ARMED=MINO_NECK_ARMED>=2;
constexpr bool ENABLE_HAPTIC=MINO_HAPTIC!=0;
constexpr bool ENABLE_MIC=true, ENABLE_AMP=true;

constexpr int MIC_GAIN=4;                       // artirinca kirpilmayi izle
constexpr int MIC_LEFT=0;                       // INMP441 L/R -> GND ise 0, L/R -> 3V3 ise 1
constexpr uint16_t SAMPLE_RATE=16000, BLOCK=256;
constexpr uint16_t VAD_RMS=180;                 // taban esik; ortam gurultusu ustune eklenir
constexpr uint16_t MIN_VOICE_RMS=65;
constexpr uint16_t MAX_CLIPPED=100;
constexpr uint32_t MIC_RETRY_MS=5000;           // I2S acilamazsa yeniden deneme araligi
constexpr float MIN_SCORE=0.72f, MIN_MARGIN=0.055f;
constexpr uint8_t MIN_EXAMPLES=3;               // unknown da en az 3

// --- Servo ---
// 14 bit: 1,22 us adim. (Eski 12 bit 4,88 us adimdi, yani yaklasik 0,9 derece; hareket titrekti.)
constexpr int PWM_FREQ=50, PWM_BITS=14;
constexpr int SERVO_CENTER_US=1500;
constexpr int SERVO_MIN_US=1000, SERVO_MAX_US=2000;   // yazilimin asla disina cikmadigi aralik
constexpr int PAN_TRIM_US=0, TILT_TRIM_US=0;          // merkez ince ayari
constexpr bool PAN_REVERSE=false, TILT_REVERSE=false;
// Derece basina darbe, 0,1 us biriminde. 56 = 1000-2000 us / 180 derece kabulu (temkinli).
// Bircok SG90 klonunda dogru deger 100 civaridir; o zaman gercek aci komutun yarisi kadar olur.
// belgeler/MONTAJ.md "Servo kalibrasyonu" adiminda olcup yaz. Olcmeden buyutme.
constexpr int PAN_US10_PER_DEG=56, TILT_US10_PER_DEG=56;
// Yazilim sinirlari (derece). Mekanik durdurucular: pan 30, tilt 13.
#if MINO_WIDE_TILT
constexpr int PAN_LIMIT=25, TILT_LIMIT=15;
#else
constexpr int PAN_LIMIT=25, TILT_LIMIT=10;
#endif
constexpr int SPEED_DEG_S=90;                   // en yuksek hiz
constexpr int RAMP_MS=120;                      // bu hiza cikis suresi

constexpr uint32_t HOLD_SLEEP_MS=850, HOLD_PAIR_MS=5000, HOLD_OFF_MS=8000;   // dokunma: birakinca uyku, tutmaya devam edince kapanis
constexpr uint32_t FRAME_MS=60;                           // yuz cizim araligi; bir kare I2C'de yaklasik 25 ms surer
constexpr uint32_t QUIET_MS=400, IDLE_SLEEP_MS=180000;
constexpr uint32_t SAVE_INTERVAL=60000;

static_assert(PAN_US10_PER_DEG>=50&&PAN_US10_PER_DEG<=120&&TILT_US10_PER_DEG>=50&&TILT_US10_PER_DEG<=120,
  "derece basina darbe 5,0 - 12,0 us araliginda olmali");
static_assert(SERVO_CENTER_US+PAN_TRIM_US+PAN_LIMIT*PAN_US10_PER_DEG/10<=SERVO_MAX_US&&
  SERVO_CENTER_US+PAN_TRIM_US-PAN_LIMIT*PAN_US10_PER_DEG/10>=SERVO_MIN_US,"pan siniri darbe araligini asiyor");
static_assert(SERVO_CENTER_US+TILT_TRIM_US+TILT_LIMIT*TILT_US10_PER_DEG/10<=SERVO_MAX_US&&
  SERVO_CENTER_US+TILT_TRIM_US-TILT_LIMIT*TILT_US10_PER_DEG/10>=SERVO_MIN_US,"tilt siniri darbe araligini asiyor");
static_assert(PAN_LIMIT>0&&PAN_LIMIT<30&&TILT_LIMIT>0&&TILT_LIMIT<(MINO_WIDE_TILT?17:13),"yazilim siniri mekanik durdurucunun icinde kalmali");
}

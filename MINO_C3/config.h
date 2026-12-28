#pragma once
#include <stdint.h>

// Defaults preserve the v0.3 wiring and behavior. Enable V04 only for the new head.
#ifndef MINO_V04
#define MINO_V04 0
#endif
#ifndef MINO_NECK_ARMED
#define MINO_NECK_ARMED 0
#endif
#ifndef MINO_OLED_SH1106
#define MINO_OLED_SH1106 MINO_V04
#endif
// GPIO numaralari (D-pini degil). Super Mini / ESP32C3 Dev Module.
namespace Config {
constexpr int SDA=4, SCL=5, BCLK=6, WS=7, MIC=3, AMP=10;
constexpr int TOUCH=1, PAN=0, TILT=20, HAPTIC=21;
constexpr uint8_t OLED_ADDR=0x3C;
constexpr bool TOUCH_ACTIVE_HIGH=true;
constexpr bool DIFFERENTIAL=MINO_V04!=0;
constexpr bool ENABLE_SERVOS=!DIFFERENTIAL||MINO_NECK_ARMED!=0;
constexpr bool ENABLE_HAPTIC=false; // MOSFET kontrol edilince true
constexpr bool ENABLE_MIC=true, ENABLE_AMP=true;
constexpr int MIC_GAIN=4;          // arttirinca clipping izlenmeli
constexpr int MIC_LEFT=0;          // INMP441 L/R -> GND
constexpr uint16_t SAMPLE_RATE=16000, BLOCK=256;
constexpr uint16_t VAD_RMS=180;    // serial rms ile kalibre et
constexpr uint16_t MIN_VOICE_RMS=65;
constexpr uint16_t MAX_CLIPPED=100;
constexpr float MIN_SCORE=0.72f, MIN_MARGIN=0.055f;
constexpr uint8_t MIN_EXAMPLES=3; // unknown da en az 3
constexpr int PWM_FREQ=50, PWM_BITS=12;
constexpr bool PAN_REVERSE=false, TILT_REVERSE=false;
// New motor channels: PAN=left, TILT=right. Set calibrated signs/centers only after a no-load test.
constexpr int LEFT_CENTER=90,RIGHT_CENTER=90,LEFT_SIGN=1,RIGHT_SIGN=-1;
static_assert(LEFT_CENTER>=70&&LEFT_CENTER<=110&&RIGHT_CENTER>=70&&RIGHT_CENTER<=110,"invalid differential center");
static_assert((LEFT_SIGN==1||LEFT_SIGN==-1)&&(RIGHT_SIGN==1||RIGHT_SIGN==-1),"invalid differential motor sign");
constexpr int PAN_MIN=65, PAN_MAX=115, TILT_MIN=77, TILT_MAX=103;
constexpr int SERVO_CENTER=90, PULSE_MIN=1000, PULSE_MAX=2000;
constexpr uint32_t QUIET_MS=400, IDLE_SLEEP_MS=180000;
constexpr uint32_t SAVE_INTERVAL=60000;
}

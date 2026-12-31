#pragma once
// Bilgisayarda test icin en kucuk Arduino taklidi. Donanim davranisini kanitlamaz.
#include <algorithm>
#include <stdint.h>

using std::max;
using std::min;
#define constrain(value, lo, hi) std::clamp(value, lo, hi)

inline constexpr int INPUT=0, OUTPUT=1, INPUT_PULLUP=2, INPUT_PULLDOWN=3, LOW=0, HIGH=1;
struct ArduinoMock {
  uint32_t now=0;
  int failedPin=-1, attachCount=0, positiveWrites=0, touchLevel=LOW;
  bool attached[22]{};
  uint32_t duty[22]{}, attachAt[22]{};
  int mode[22]{}, level[22]{};
};
inline ArduinoMock arduino;

inline uint32_t millis(){return arduino.now;}
inline void delay(uint32_t ms){arduino.now+=ms;}
inline void pinMode(int pin, int m){arduino.mode[pin]=m;}
inline void digitalWrite(int pin, int v){arduino.level[pin]=v;}
inline int digitalRead(int){return arduino.touchLevel;}
inline bool ledcAttach(int pin, int, int){
  ++arduino.attachCount;arduino.attachAt[pin]=arduino.now;
  return arduino.attached[pin]=pin!=arduino.failedPin;
}
inline void ledcDetach(int pin){arduino.attached[pin]=false;}
inline void ledcWrite(int pin, uint32_t duty){
  if(duty)++arduino.positiveWrites;
  arduino.duty[pin]=duty;
}
inline struct {void println(const char*){}} Serial;

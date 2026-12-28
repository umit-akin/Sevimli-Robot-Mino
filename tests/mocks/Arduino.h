#pragma once
#include <algorithm>
#include <stdint.h>

using std::max;
using std::min;
#define constrain(value, lo, hi) std::clamp(value, lo, hi)

inline constexpr int INPUT=0, OUTPUT=1, LOW=0, HIGH=1;
inline struct {
  uint32_t now=0;
  int failedPin=-1, attachCount=0, positiveWrites=0;
  bool attached[22]{};
  uint32_t duty[22]{};
} arduino;

inline uint32_t millis(){return arduino.now;}
inline void pinMode(int, int){}
inline void digitalWrite(int, int){}
inline int digitalRead(int){return LOW;}
inline bool ledcAttach(int pin, int, int){
  ++arduino.attachCount;
  return arduino.attached[pin]=pin!=arduino.failedPin;
}
inline void ledcDetach(int pin){arduino.attached[pin]=false;}
inline void ledcWrite(int pin, uint32_t duty){
  if(duty)++arduino.positiveWrites;
  arduino.duty[pin]=duty;
}
inline struct {void println(const char*){}} Serial;

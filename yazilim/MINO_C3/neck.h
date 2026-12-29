#pragma once
// Dogrudan pan/tilt boynunun saf matematigi. Arduino'ya bagli degil, bilgisayarda test edilir.
#include <stdint.h>
#include "config.h"
namespace Neck {
constexpr int TICK_MS=20;
constexpr int VMAX=Config::SPEED_DEG_S*100*TICK_MS/1000;              // santiderece / adim
constexpr int ACC=VMAX*TICK_MS/Config::RAMP_MS>0?VMAX*TICK_MS/Config::RAMP_MS:1;
constexpr int clamp(int x,int a,int b){return x<a?a:(x>b?b:x);}
constexpr int absI(int x){return x<0?-x:x;}
inline int isqrt(uint32_t v){uint32_t r=0,b=1u<<30;while(b>v)b>>=2;while(b){if(v>=r+b){v-=r+b;r=(r>>1)+b;}else r>>=1;b>>=2;}return int(r);}

// Ivme ve hiz sinirli izleyici. Konum santiderece; 0 = merkez. Hedefi asmaz.
struct Axis {
  int pos=0,vel=0;
  bool still(int target)const{return pos==target&&!vel;}
  void follow(int target){
    const int err=target-pos;
    if(absI(err)<=ACC&&absI(vel)<=2*ACC){pos=target;vel=0;return;}
    // Adim adim fren: v+(v-A)+(v-2A)+... <= kalan yol. Surekli formul (kok 2*A*yol) her adimda biraz
    // gec frenliyor; hedef yolda degisirse yazilim siniri asiliyordu.
    // ACC/8+1: hiz ACC'nin tam kati degilken toplamin en buyuk yuvarlama payi.
    const int room=clamp(absI(err)-ACC/8-1,0,36000);
    int want=(isqrt(uint32_t(ACC*ACC)+uint32_t(8*ACC)*uint32_t(room))-ACC)/2;
    if(want>VMAX)want=VMAX;
    if(err<0)want=-want;
    vel=clamp(want,vel-ACC,vel+ACC);
    if((err>0)==(vel>0)&&absI(vel)>=absI(err)){pos=target;vel=0;}
    else pos+=vel;
  }
};
// Santiderece -> darbe (us). Sonuc her durumda SERVO_MIN_US..SERVO_MAX_US icindedir.
constexpr int pulse(int centi,int us10PerDeg,int trim,bool reverse){
  return clamp(Config::SERVO_CENTER_US+trim+(reverse?-centi:centi)*us10PerDeg/1000,Config::SERVO_MIN_US,Config::SERVO_MAX_US);
}
constexpr uint32_t duty(int us){return uint32_t(us)*((1u<<Config::PWM_BITS)-1)/(1000000u/Config::PWM_FREQ);}
constexpr bool validJog(int p,int y){return absI(p)<=Config::TILT_LIMIT&&absI(y)<=Config::PAN_LIMIT;}
}

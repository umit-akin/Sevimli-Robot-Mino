#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "config.h"
#include "net_config.h"
#ifndef MINO_FW_VERSION
#define MINO_FW_VERSION "0.9.7"
#define MINO_FW_CODE 9007u
#endif
namespace MinoOTA {
constexpr uint32_t MAX_IMAGE=0x1e0000, MIN_IMAGE=64*1024;
constexpr size_t MAX_FRAME=244, MAX_SIG=80;
constexpr uint32_t mix(uint32_t h,int x){return (h^uint32_t(x))*16777619u;}
constexpr uint32_t profile(){
  // Match all hardware wiring, calibration and motor-safety values; custom builds
  // cannot silently install a stock image with different GPIO/pulse limits.
  const int v[]={MINO_NECK_ARMED,MINO_OLED_SH1106,MINO_HAPTIC,MINO_WIDE_TILT,MINO_KAPAN_OZEL2,MINO_ENABLE_BLE,MINO_ENABLE_WIFI,MINO_ONLINE_SERVICES,Config::SDA,Config::SCL,Config::BCLK,Config::WS,Config::MIC,Config::AMP,Config::TOUCH,Config::PAN,Config::TILT,Config::HAPTIC,Config::OLED_ADDR,int(Config::I2C_HZ),Config::TOUCH_ACTIVE_HIGH,Config::ENABLE_MIC,Config::ENABLE_AMP,Config::MIC_LEFT,Config::MIC_GAIN,Config::PWM_FREQ,Config::PWM_BITS,Config::SERVO_CENTER_US,Config::SERVO_MIN_US,Config::SERVO_MAX_US,Config::PAN_TRIM_US,Config::TILT_TRIM_US,Config::PAN_REVERSE,Config::TILT_REVERSE,Config::PAN_US10_PER_DEG,Config::TILT_US10_PER_DEG,Config::PAN_LIMIT,Config::TILT_LIMIT,Config::SPEED_DEG_S,Config::RAMP_MS};
  uint32_t h=2166136261u;for(int n:v)h=mix(h,n);return h;
}
inline uint32_t u32(const uint8_t* p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
inline void hex(const uint8_t* p,size_t n,char* out){const char* h="0123456789abcdef";for(size_t i=0;i<n;i++){out[2*i]=h[p[i]>>4];out[2*i+1]=h[p[i]&15];}out[2*n]=0;}
struct Meta{uint32_t version=0,hw=0,size=0;uint8_t hash[32]{},sig[MAX_SIG]{},sigLen=0;
 bool parse(const uint8_t* b,size_t n,uint32_t installed,uint32_t hardware,uint32_t capacity){
   if(!b||n<46||b[0]!=1)return false;
   Meta m;m.version=u32(b+1);m.hw=u32(b+5);m.size=u32(b+9);memcpy(m.hash,b+13,32);m.sigLen=b[45];
   if(m.version<=installed||m.version>999999999u||m.hw!=hardware||m.size<MIN_IMAGE||m.size>MAX_IMAGE||m.size>capacity||m.sigLen<8||m.sigLen>MAX_SIG||n!=size_t(46+m.sigLen))return false;
   memcpy(m.sig,b+46,m.sigLen);*this=m;return true;
 }
 void canonical(char* out,size_t n)const{char h[65];hex(hash,32,h);snprintf(out,n,"MINO-C3 OTA 1\n%lu\n%08lx\n%lu\n%s\n",(unsigned long)version,(unsigned long)hw,(unsigned long)size,h);}
};
// Physical decision independent of normal 320ms touch gesture classifier.
// A fresh debounced press starts the 3000ms decision window; a second distinct
// press within the window accepts. Holding one press never accepts.
class TouchDecision {
  bool raw=false,stable=false,first=false,finished=false;uint32_t changed=0,firstAt=0;
 public:
  enum Result{WAIT,NO,YES};
  void reset(bool sample,uint32_t now){raw=stable=sample;first=finished=false;changed=firstAt=now;}
  bool awaitingSecond()const{return first&&!finished;}
  uint8_t remaining(uint32_t now)const{return !first?0:uint8_t((now-firstAt>=3000?0:3000-(now-firstAt))*100/3000);}
  Result tick(bool sample,uint32_t now){
    if(finished)return WAIT;
    if(sample!=raw){raw=sample;changed=now;}
    if(raw!=stable&&now-changed>=40){
      stable=raw;if(stable){if(!first){first=true;firstAt=changed;}else if(changed-firstAt<=3000){finished=true;return YES;}}
    }
    if(first&&now-firstAt>=3000&&!(raw&&!stable&&changed-firstAt<=3000)){finished=true;return NO;}
    return WAIT;
  }
};
inline bool chunk(const uint8_t* b,size_t n,uint32_t offset,uint32_t total){return b&&n>=6&&n<=MAX_FRAME&&b[0]==2&&u32(b+1)==offset&&offset<=total&&n-5<=total-offset;}
}

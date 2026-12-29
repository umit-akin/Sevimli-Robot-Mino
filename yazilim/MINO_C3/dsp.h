#pragma once
// Mikrofon on isleme. Arduino'ya bagli degil, bilgisayarda test edilir.
#include <stdint.h>
#include <math.h>
namespace Dsp {
// INMP441 cikisindaki sabit kaymayi (DC) atar. Kayma temizlenmezse rms hep yuksek gorunur,
// VAD "sessizlik" goremez ve hic dinlemeye gecmez. Kose frekansi yaklasik 20 Hz.
class DcBlock {
  int32_t acc=0;bool primed=false;
 public:
  void reset(){primed=false;}
  int32_t step(int32_t x){            // x: 24 bit isaretli ornek
    if(!primed){acc=x*128;primed=true;}
    const int32_t y=x-(acc>>7);
    acc+=y;
    return y;
  }
};
inline int16_t toPcm16(int32_t x24,int gain){
  const int32_t v=(x24*gain)>>8;
  return int16_t(v>32767?32767:v<-32768?-32768:v);
}
inline uint32_t rms(const int16_t* p,int n){
  uint64_t sum=0;for(int i=0;i<n;i++){const int32_t v=p[i];sum+=uint32_t(v*v);}
  return n>0?uint32_t(sqrtf(float(sum/uint32_t(n)))):0;
}
// Ortam gurultusunu izler. Esik = max(kullanici tabani, 2,5 x gurultu).
// Fan veya klima acikken sabit esikli VAD hic hazirlanamiyordu.
class NoiseFloor {
  uint32_t level16=0;                 // 16 kat olcekli
 public:
  static constexpr uint32_t CEIL=3000;
  void update(uint32_t blockRms){
    const uint32_t x=(blockRms>CEIL?CEIL:blockRms)*16;
    if(x<level16)level16-=(level16-x+3)/4;                // hizla iner
    else level16+=(x-level16)/64;                         // yavas cikar (~1 sn)
  }
  uint32_t level()const{return level16/16;}
  uint32_t threshold(uint32_t base)const{
    const uint32_t t=level16*5/32;
    return t<base?base:t>CEIL?CEIL:t;
  }
};
}

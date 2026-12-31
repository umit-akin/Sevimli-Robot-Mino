#pragma once
#include <stdint.h>
// Yerel saat, telefonun saatinden eslenir. NVS'ye yazilmaz; guc kesilince bilinmiyor.
class SleepClock {
  uint32_t last=0, ms=0;
  bool valid=false;
 public:
  void set(uint32_t sec,uint32_t now){ms=(sec%86400u)*1000u;last=now;valid=true;}
  void tick(uint32_t now){if(valid){ms=(ms+(now-last)%86400000u)%86400000u;last=now;}}
  bool known()const{return valid;}
  uint16_t minute()const{return uint16_t(ms/60000u);}
};

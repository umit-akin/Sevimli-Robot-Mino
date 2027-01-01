#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace Pairing {
constexpr uint32_t WINDOW=120000, CODE_MS=30000, GRACE_MS=10000;   // GRACE: kod degistikten sonra eski kod bu sure gecerli
constexpr uint8_t MAX_FAILURES=5;
class Window {
  uint32_t startAt=0, interval=0, current=0, previous=0;
  uint8_t failures=0;
  bool open=false, hasPrevious=false;
  template<class RNG> void rotate(RNG random){
    uint32_t x;
    // Rejection sampling avoids modulo bias; consecutive displayed codes differ.
    do{x=random();}while(x>=4294000000u);
    uint32_t next=x%1000000u;
    if(next==current){do{x=random();}while(x>=4294000000u||x%1000000u==current);next=x%1000000u;}
    previous=current;hasPrevious=true;current=next;
  }
 public:
  template<class RNG> void begin(uint32_t now,RNG random){startAt=now;interval=0;failures=0;open=true;rotate(random);hasPrevious=false;}
  template<class RNG> void tick(uint32_t now,RNG random){
    if(!open)return;
    const uint32_t elapsed=now-startAt;
    if(elapsed>=WINDOW){cancel();return;}
    const uint32_t next=elapsed/CODE_MS;
    if(next!=interval){interval=next;rotate(random);}
  }
  bool active()const{return open;}
  void cancel(){open=false;current=previous=0;hasPrevious=false;failures=0;}
  uint32_t code()const{return current;}
  unsigned codeSeconds(uint32_t now)const{return open?(CODE_MS-(now-startAt)%CODE_MS+999)/1000:0;}
  unsigned windowSeconds(uint32_t now)const{return open&&now-startAt<WINDOW?(WINDOW-(now-startAt)+999)/1000:0;}
  // Kullanici kodu degisimden hemen once okuyup girdiyse (BLE sifrelemesi eski kodla
  // kurulmus olabilir) eski kod GRACE_MS boyunca gecerli kalir. Deneme siniri ortaktir.
  bool matches(const char* input,uint32_t now){
    const uint32_t elapsed=now-startAt,slot=elapsed/CODE_MS;
    if(!open||elapsed>=WINDOW||failures>=MAX_FAILURES||!input||strlen(input)!=6)return false;
    unsigned code=0;for(unsigned i=0;i<6;i++){if(input[i]<'0'||input[i]>'9'){++failures;return false;}code=code*10+unsigned(input[i]-'0');}
    const uint32_t intoSlot=elapsed-slot*CODE_MS;bool ok=false;
    if(slot==interval)ok=code==current||(hasPrevious&&code==previous&&intoSlot<GRACE_MS);
    else if(slot==interval+1)ok=code==current&&intoSlot<GRACE_MS;   // tick henuz donmedi: mevcut kod eski sayilir
    if(!ok){++failures;return false;}return true;
  }
};
inline bool hex(const char* s,size_t n){if(!s||strlen(s)!=n)return false;for(size_t i=0;i<n;i++)if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')))return false;return true;}
inline bool equal(const char* a,const char* b,size_t n){unsigned diff=0;for(size_t i=0;i<n;i++)diff|=unsigned(a[i]^b[i]);return diff==0;}
inline void encode(const uint8_t* b,size_t n,char* out){static const char h[]="0123456789abcdef";for(size_t i=0;i<n;i++){out[i*2]=h[b[i]>>4];out[i*2+1]=h[b[i]&15];}out[n*2]=0;}
}

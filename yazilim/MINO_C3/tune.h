#pragma once
// Kisa melodiler. Kayit degil, hesapla uretilir; flaste yer tutmaz. Hepsi bu proje icin yazildi.
#include <stdint.h>
namespace Tune {
constexpr uint32_t RATE=16000;
struct Note{uint8_t midi,len;};                              // midi 0 = sus; len: yarim vurus sayisi
struct Song{const Note* n;uint8_t count;uint16_t half;bool beat;};   // half: yarim vurusun suresi (ms); beat: ritim sesi
template<int N> constexpr Song song(const Note (&n)[N],uint16_t half,bool beat){return {n,uint8_t(N),half,beat};}

constexpr Note N_BOOT[]={{72,1},{76,1},{79,1},{84,3}};
constexpr Note N_BYE[]={{79,2},{76,2},{74,2},{72,2},{69,2},{67,5}};
constexpr Note N_OK[]={{79,1},{84,2}};
constexpr Note N_ASK[]={{76,1},{0,1},{81,2}};
constexpr Note N_NO[]={{67,1},{62,2}};
constexpr Note N_LINK[]={{76,1},{79,1},{84,1},{0,1},{84,1},{88,3}};
constexpr Note N_LEVEL[]={{72,1},{76,1},{79,1},{84,1},{79,1},{84,1},{88,4}};
constexpr Note N_TICK[]={{84,1}};
constexpr Song BOOT=song(N_BOOT,110,false),BYE=song(N_BYE,170,false),OK=song(N_OK,80,false),ASK=song(N_ASK,90,false),
  NO=song(N_NO,130,false),LINK=song(N_LINK,75,false),LEVEL=song(N_LEVEL,100,false),TICK=song(N_TICK,40,false);

constexpr Note N_SWAY[]={{72,2},{76,1},{79,1},{76,2},{74,2},{71,2},{74,1},{77,1},{74,2},{72,2}};
constexpr Note N_ROBOT[]={{60,1},{0,1},{60,1},{67,1},{0,1},{63,1},{62,1},{0,1},{60,1},{0,1},{58,1},{60,1},{0,2},{72,1},{0,1}};
constexpr Note N_DISCO[]={{69,1},{69,1},{72,1},{69,1},{76,2},{74,1},{72,1},{67,1},{67,1},{71,1},{67,1},{74,2},{72,1},{71,1}};
constexpr Note N_WALTZ[]={{72,3},{76,1},{79,2},{77,3},{74,3},{71,3},{74,1},{77,2},{76,3},{72,3}};
constexpr Note N_HALAY[]={{69,1},{69,1},{71,1},{72,1},{71,1},{69,1},{68,2},{69,1},{71,1},{72,1},{74,1},{72,1},{71,1},{69,2}};
constexpr Note N_HORON[]={{76,1},{77,1},{76,1},{74,1},{76,1},{74,1},{72,1},{74,1},{72,1},{71,1},{72,1},{71,1},{69,1},{71,1}};
constexpr Note N_SNAKE[]={{69,2},{70,1},{73,1},{74,2},{73,1},{70,1},{69,2},{67,1},{70,1},{69,4}};
constexpr Note N_FREE[]={{72,1},{79,1},{76,1},{84,1},{79,1},{76,1},{74,1},{0,1},{71,1},{79,1},{74,1},{83,1},{79,1},{74,1},{72,1},{0,1}};

// Nota frekansi x 2^32 / 16000. Tek oktavlik tablo; digerleri kaydirmayla bulunur (C3'te kayan nokta yavas).
inline uint32_t step(uint8_t midi){
  constexpr uint32_t OCT5[12]={140459156,148811292,157660072,167035027,176967447,187490479,198639243,210450947,222965012,236223201,250269764,265151578};
  const int o=midi/12-6;const uint32_t s=OCT5[midi%12];
  return o>=0?s<<(o>1?1:o):s>>(-o>6?6:-o);
}
class Synth {
  Song s{nullptr,0,0,false};uint32_t left=0,notePos=0,noteLen=0,phase=0,inc=0,beatPos=0,noise=1;uint8_t idx=0;bool loop=false;
  uint32_t half()const{return s.half*(RATE/1000);}
  void load(){const Note n=s.n[idx];notePos=0;noteLen=n.len*half();inc=n.midi?step(n.midi):0;}
 public:
  static uint32_t lengthMs(const Song& g){uint32_t t=0;for(int i=0;i<g.count;i++)t+=g.n[i].len*g.half;return t;}
  // ms=0: bir kez cal. ms>0: o sure dolana kadar basa sar.
  void start(const Song& song,uint32_t ms=0){s=song;idx=0;phase=0;beatPos=0;loop=ms>0;left=(ms?ms:lengthMs(song))*(RATE/1000);if(left)load();}
  void stop(){left=0;}
  bool done()const{return !left;}
  int32_t next(){                                            // -12000..12000
    if(!left)return 0;
    left--;
    if(notePos>=noteLen){idx=uint8_t(idx+1);if(idx>=s.count){idx=0;if(!loop){left=0;return 0;}}load();}
    int32_t v=0;
    if(inc){
      phase+=inc;
      const int32_t p=int32_t(phase>>16),tri=p<32768?p*2-32768:98303-p*2,sq=p<32768?9000:-9000;
      const uint32_t fall=noteLen-notePos;                   // tiklama olmasin: yumusak basla ve bitir
      int32_t env=notePos<96?int32_t(notePos*256/96):256-int32_t((notePos-96)*110/noteLen);
      if(fall<320)env=env*int32_t(fall)/320;
      v=(tri*5/32+sq/3)*env/256;
    }
    notePos++;
    if(s.beat){
      const uint32_t h=half(),b=beatPos%h;const bool strong=(beatPos/h)%2==0;
      const uint32_t dur=strong?700:260;
      if(b<dur){noise=noise*1664525u+1013904223u;const int32_t n=int32_t(noise>>20)-2048;v+=(strong?n*3/2:n)*int32_t(dur-b)/int32_t(dur);}
      beatPos++;
    }
    const int32_t end=left<160?int32_t(left):160;v=v*end/160;
    return v>12000?12000:v<-12000?-12000:v;
  }
};
}

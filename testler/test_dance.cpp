// Danslar ve melodiler: sinirlar, boynun yetismesi, sure, nota dogrulugu.
#include "../yazilim/MINO_C3/dance.h"
#include "../yazilim/MINO_C3/neck.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::printf("HATA %s:%d  %s\n",__FILE__,__LINE__,#x);std::exit(1);}}while(0)
static double pitch(uint8_t midi){                            // uretilen sesin frekansi, sifir gecislerinden
  const Tune::Note n[]={{midi,8}};Tune::Synth s;s.start(Tune::song(n,250,false));int up=0;int32_t last=0;long i=0,first=-1,end=0;
  while(!s.done()){const int32_t v=s.next();if(last<0&&v>0){up++;if(first<0)first=i;end=i;}if(v)last=v;i++;}
  return (up-1)*double(Tune::RATE)/double(end-first);
}
int main(){
  CHECK(Dance::COUNT==8&&Dance::find("halay")==4&&Dance::find("yok")==-1);
  uint32_t longest=0;int tightest=9999;
  for(int id=0;id<Dance::COUNT;id++)for(uint32_t seed=0;seed<(id==Dance::FREE?400u:1u);seed++){
    const uint32_t d=Dance::duration(id);longest=std::max(longest,d);CHECK(d>=3000&&d<=12000);
    Neck::Axis pan,tilt;uint32_t t=0;
    for(int i=0;i<Dance::steps(id);i++){                     // gercek hareket izleyiciyle: adim bitmeden hedefe varilmali
      const Dance::Step s=Dance::stepAt(id,seed,i);const uint32_t ms=s.halves*uint32_t(Dance::MOVES[id].song.half);
      CHECK(Neck::absI(s.pan)<=Config::PAN_LIMIT-3&&Neck::absI(s.tilt)<=Config::TILT_LIMIT-2);
      const Dance::Pose p=Dance::at(id,seed,t+ms/2);CHECK(p.pan==s.pan&&p.tilt==s.tilt&&!p.done);
      int need=0;for(uint32_t e=0;e<ms;e+=Neck::TICK_MS){if(!pan.still(s.pan*100)||!tilt.still(s.tilt*100))need=int(e)+Neck::TICK_MS;pan.follow(s.pan*100);tilt.follow(s.tilt*100);}
      CHECK(pan.still(s.pan*100)&&tilt.still(s.tilt*100));tightest=std::min(tightest,int(ms)-need);t+=ms;
    }
    CHECK(t==d);const Dance::Pose e=Dance::at(id,seed,d+1);CHECK(!e.pan&&!e.tilt&&!e.done);CHECK(Dance::at(id,seed,d+Dance::REST_MS).done);
  }
  // Muzik: dogru sure, dogru nota, tasma ve tiklama yok.
  for(int id=0;id<Dance::COUNT;id++){
    Tune::Synth s;const uint32_t ms=Dance::duration(id);s.start(Dance::MOVES[id].song,ms);uint32_t n=0;int32_t top=0,v=0;
    while(!s.done()){v=s.next();top=std::max(top,std::abs(v));n++;}
    CHECK(n==ms*16&&top>5000&&top<=12000&&std::abs(v)<200);
  }
  for(const Tune::Song* g:{&Tune::BOOT,&Tune::BYE,&Tune::OK,&Tune::ASK,&Tune::NO,&Tune::LEVEL,&Tune::TICK}){
    Tune::Synth s;s.start(*g);uint32_t n=0;while(!s.done()){s.next();n++;}CHECK(n==Tune::Synth::lengthMs(*g)*16&&!s.next());}
  CHECK(Tune::Synth::lengthMs(Tune::BYE)+1200<Expr::BYE_MS);  // veda melodisi ekran kapanmadan biter
  double off=0;for(int m=57;m<=88;m++){const double f=440*std::pow(2,(m-69)/12.);off=std::max(off,std::fabs(1200*std::log2(pitch(uint8_t(m))/f)));}
  CHECK(off<6);
  std::printf("GECTI dans: %d dans, en uzunu %.1f sn, boyun her adima en az %d ms once yetisiyor; notalar en cok %.1f sent sapiyor\n",Dance::COUNT,longest/1000.,tightest,off);
}

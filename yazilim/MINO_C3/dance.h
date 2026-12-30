#pragma once
// Koreografiler. Zamani app.cpp tutar; servo kapaliyken de yuz ve muzik oynar.
// Adim sureleri boynun gercek hizina gore secildi: her hedefe adim bitmeden varilir (testler/test_dance.cpp).
#include <stdint.h>
#include <string.h>
#include "expr.h"
#include "tune.h"
namespace Dance {
struct Step{int8_t pan,tilt;uint8_t halves;Mood mood;};      // derece, derece, yarim vurus, yuz
struct Move{const char* name;const char* title;const Step* s;uint8_t n,loops;Tune::Song song;};
struct Pose{int pan=0,tilt=0;Mood mood=PLAYFUL;bool done=false;};
constexpr uint32_t REST_MS=500;                              // sonda bas ortaya doner

constexpr Step S_SWAY[]={{-14,-4,3,JOY},{14,4,3,JOY},{-14,4,3,MUSIC},{14,-4,3,MUSIC}};
constexpr Step S_ROBOT[]={{-16,0,3,NEUTRAL},{-16,8,2,NEUTRAL},{0,8,2,CURIOUS},{16,8,2,NEUTRAL},{16,-8,3,AMAZED},{0,0,3,WINK}};
constexpr Step S_DISCO[]={{-12,-6,2,COOL},{12,6,2,COOL},{-12,6,2,COOL},{12,-6,2,COOL},{0,8,2,STARRY},{0,-8,2,STARRY}};
constexpr Step S_WALTZ[]={{0,-7,3,LOVE},{13,0,3,LOVE},{0,7,3,PROUD},{-13,0,3,PROUD}};
constexpr Step S_HALAY[]={{8,0,2,LAUGH},{16,0,2,LAUGH},{8,8,2,LAUGH},{0,0,2,PLAYFUL},{-8,0,2,LAUGH},{-16,0,2,LAUGH},{-8,8,2,LAUGH},{0,0,2,PLAYFUL}};
constexpr Step S_HORON[]={{-5,-3,2,PLAYFUL},{5,3,2,PLAYFUL},{-5,3,2,PLAYFUL},{5,-3,2,PLAYFUL},{0,7,2,LAUGH},{0,-7,2,LAUGH}};
constexpr Step S_SNAKE[]={{-20,-6,3,SHY},{0,7,3,CURIOUS},{20,-6,3,SHY},{0,7,3,WINK}};
constexpr Step S_FREE[]={{0,0,3,STARRY}};                    // adimlar freeStep ile uretilir

template<int N> constexpr Move move(const char* a,const char* t,const Step (&s)[N],uint8_t loops,Tune::Song g){return {a,t,s,uint8_t(N),loops,g};}
constexpr Move MOVES[]={
  move("sallan","SALLAN",S_SWAY,2,Tune::song(Tune::N_SWAY,210,true)),
  move("robot","ROBOT",S_ROBOT,2,Tune::song(Tune::N_ROBOT,220,true)),
  move("disko","DİSKO",S_DISCO,2,Tune::song(Tune::N_DISCO,230,true)),
  move("vals","VALS",S_WALTZ,3,Tune::song(Tune::N_WALTZ,190,false)),
  move("halay","HALAY",S_HALAY,2,Tune::song(Tune::N_HALAY,210,true)),
  move("horon","HORON",S_HORON,3,Tune::song(Tune::N_HORON,170,true)),
  move("yilan","YILAN",S_SNAKE,2,Tune::song(Tune::N_SNAKE,220,true)),
  move("serbest","SERBEST",S_FREE,12,Tune::song(Tune::N_FREE,190,true)),
};
constexpr int COUNT=int(sizeof(MOVES)/sizeof(MOVES[0])),FREE=COUNT-1;
inline int find(const char* s){for(int i=0;i<COUNT;i++)if(!strcmp(s,MOVES[i].name))return i;return -1;}
inline uint32_t mix(uint32_t x){x^=x>>16;x*=0x45d9f3bu;x^=x>>16;x*=0x45d9f3bu;return x^(x>>16);}
// Serbest dans: her seferinde farkli, ama yon hep degisir ve sinirlar ayni kalir.
inline Step freeStep(uint32_t seed,int i){
  constexpr Mood M[]={STARRY,LAUGH,MUSIC,COOL,PLAYFUL,JOY};const uint32_t r=mix(seed+uint32_t(i)*7919u);
  const int p=6+int(r%9);return {int8_t(i%2?p:-p),int8_t(int((r>>8)%15)-7),3,M[(r>>16)%6]};
}
inline Step stepAt(int id,uint32_t seed,int i){return id==FREE?freeStep(seed,i):MOVES[id].s[i%MOVES[id].n];}
inline int steps(int id){return MOVES[id].n*MOVES[id].loops;}
inline uint32_t duration(int id){uint32_t t=0;for(int i=0;i<steps(id);i++)t+=stepAt(id,0,i).halves*uint32_t(MOVES[id].song.half);return t;}
inline Pose at(int id,uint32_t seed,uint32_t t){
  Pose p;
  for(int i=0,n=steps(id);i<n;i++){
    const Step s=stepAt(id,seed,i);const uint32_t d=s.halves*uint32_t(MOVES[id].song.half);
    if(t<d){p.pan=s.pan;p.tilt=s.tilt;p.mood=s.mood;return p;}
    t-=d;
  }
  p.mood=JOY;p.done=t>=REST_MS;return p;
}
}

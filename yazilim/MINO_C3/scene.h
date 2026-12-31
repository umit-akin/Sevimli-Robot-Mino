#pragma once
// Acilis ve kapanis sahnelerinin zaman cizelgesi. Cizim expr.h, ses ve servo app.cpp icinde.
#include <stdint.h>
#include "expr.h"
#include "config.h"
namespace Scene {
enum Id:uint8_t{NONE,HELLO,BYE};
enum Cue:uint8_t{NO_CUE,CHIME,VOICE,TUNE};
struct Key{uint16_t t;Mood mood;int8_t open,gaze,pan,tilt;Cue cue;};    // tilt +: one
// Uyanma: gozler kapali, aralanir, etrafa bakar, GOZ KIRPAR ve merhaba der.
constexpr Key OPENING[]={
  {0,   NEUTRAL,0,  0,  0, 5,NO_CUE},
  {600, NEUTRAL,40, 0,  0, 5,NO_CUE},
  {900, NEUTRAL,6,  0,  0, 5,NO_CUE},
  {1200,NEUTRAL,100,0,  0, 0,CHIME},
  {1600,NEUTRAL,100,-9,-12,0,NO_CUE},
  {2100,NEUTRAL,100,9, 12, 0,NO_CUE},
  {2600,NEUTRAL,100,0,  0, 0,NO_CUE},
  {2850,WINK,   100,0,  0,-6,VOICE},
  {3900,JOY,    100,0,  0, 0,NO_CUE},
};
constexpr uint32_t OPENING_MS=4700,WINK_AT=2850,WINK_END=3900;
// Veda: uzgun yuz, sallanan el, one egik bas yavasca iki yana gider.
constexpr int8_t BYE_BOW=MINO_WIDE_TILT?14:9;
constexpr Key CLOSING[]={
  {0,   SADNESS,100,0,-7,BYE_BOW,VOICE},
  {700, SADNESS,100,0, 7,BYE_BOW,NO_CUE},
  {1200,SADNESS,100,0, 7,BYE_BOW,TUNE},
  {1400,SADNESS,100,0,-7,BYE_BOW,NO_CUE},
  {2100,SADNESS,100,0, 7,BYE_BOW,NO_CUE},
  {2800,SADNESS,100,0,-7,BYE_BOW,NO_CUE},
  {3500,SADNESS,100,0, 7,BYE_BOW,NO_CUE},
  {4200,SLEEPY, 0,  0, 0,0,NO_CUE},
};
constexpr uint32_t CLOSING_MS=Expr::BYE_MS;
class Player {
  uint32_t start=0;uint8_t cued=0;
  static const Key* keys(Id i){return i==HELLO?OPENING:CLOSING;}
  static int count(Id i){return i==HELLO?int(sizeof(OPENING)/sizeof(Key)):int(sizeof(CLOSING)/sizeof(Key));}
 public:
  Id id=NONE;
  void begin(Id i,uint32_t now){id=i;start=now;cued=0;}
  void end(){id=NONE;}
  uint32_t time(uint32_t now)const{return now-start;}
  bool over(uint32_t now)const{return time(now)>=(id==HELLO?OPENING_MS:CLOSING_MS);}
  const Key& key(uint32_t now)const{const Key* k=keys(id);int i=0;while(i+1<count(id)&&time(now)>=k[i+1].t)i++;return k[i];}
  // Her ses isareti, kare atlansa bile sirayla ve bir kez verilir.
  Cue cue(uint32_t now){const Key* k=keys(id);while(cued<count(id)&&time(now)>=k[cued].t){const Cue c=k[cued++].cue;if(c!=NO_CUE)return c;}return NO_CUE;}
};
}

#pragma once
// Tek dokunma alaniyla kullanilan menu. Uc dokunus acar; tek dokunus sonraki, cift dokunus sec, uzun kapatir.
#include <stdint.h>
#include "dance.h"
class Menu {
 public:
  enum Item:uint8_t{LESSON,QUIZ,DANCES,FACES,SOUND,POWER,EXIT,ITEMS,NOTHING};
  struct Action{Item item=NOTHING;int dance=-1;};            // dance -1: Mino secer
  static constexpr uint32_t WAIT_MS=8000;
  bool open=false;
 private:
  bool sub=false;uint8_t idx=0;uint32_t at=0;
 public:
  int count()const{return sub?Dance::COUNT+2:int(ITEMS);}
  int index()const{return idx;}
  const char* caption()const{return sub?"HANGİ DANS?":"MENÜ";}
  const char* word(bool muted)const{
    if(sub)return idx<Dance::COUNT?Dance::MOVES[idx].title:idx==Dance::COUNT?"SEN SEÇ":"GERİ";
    static const char* const T[ITEMS]={"DERS","SINAV","DANS","YÜZLER","","KAPAT","ÇIK"};
    return idx==SOUND?(muted?"SESİ AÇ":"SESİ KIS"):T[idx];
  }
  int bar(uint32_t now)const{const uint32_t t=now-at;return t>=WAIT_MS?0:100-int(t/80);}
  void start(uint32_t now){open=true;sub=false;idx=0;at=now;}
  void close(){open=false;}
  void next(uint32_t now){at=now;idx=uint8_t((idx+1)%count());}
  Action select(uint32_t now){
    at=now;Action a;
    if(sub){
      if(idx>Dance::COUNT){sub=false;idx=DANCES;return a;}    // geri
      a.item=DANCES;a.dance=idx<Dance::COUNT?int(idx):-1;close();return a;
    }
    if(idx==DANCES){sub=true;idx=0;return a;}
    a.item=Item(idx);if(idx!=SOUND)close();                   // ses ayarindan sonra menu acik kalir, sonuc gorunur
    return a;
  }
  bool tick(uint32_t now){if(!open||now-at<WAIT_MS)return false;close();return true;}
};

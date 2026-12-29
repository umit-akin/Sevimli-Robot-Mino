#pragma once
#include <stdint.h>
#include <stdio.h>
// Virtual creature, not a clock or biological hunger tracker.
// Decay only counts powered-on time; never punishes a user for leaving it unplugged.
struct PetState {
  uint16_t version=3;
  uint8_t food=70,energy=80;
  uint16_t wins=0,rounds=0;
  uint32_t feeds=0,pets=0;
  uint8_t online=0;char robotName[21]="MINO";
};
class Pet {
 public:
  PetState s;
  uint32_t tickAt=0,lastAction=0;
  uint8_t target=0,lastResult=0; // 0 none, 1 hit, 2 miss, 3 waiting
  static uint8_t cap(int a){return a<0?0:a>100?100:a;}
  void begin(uint32_t now){tickAt=now;lastAction=now-3000;}
  bool update(uint32_t now,bool asleep){
    if(now-tickAt<300000u)return false;
    tickAt=now;
    s.food=cap(int(s.food)-2);
    s.energy=cap(int(s.energy)+(asleep?6:-2));
    return true;
  }
  bool accept(uint32_t now){if(now-lastAction<1100)return false;lastAction=now;return true;}
  bool feed(uint32_t now){if(!accept(now))return false;s.food=cap(int(s.food)+12);s.feeds++;return true;}
  bool pet(uint32_t now){if(!accept(now))return false;s.pets++;return true;}
  bool game(uint32_t now,uint8_t number){
    if(target||s.energy<5||number<1||number>3||!accept(now))return false;
    target=number;lastResult=3;return true;
  }
  int guess(uint32_t now,uint8_t number){
    if(!target||number<1||number>3||!accept(now))return -1;
    s.rounds=s.rounds<999?s.rounds+1:999;s.energy=cap(int(s.energy)-3);
    bool hit=number==target;target=0;
    if(hit&&s.wins<999)s.wins++;
    lastResult=hit?1:2;return hit?1:0;
  }
  // Her zaman 20 bayt (varsayilan BLE paketine sigar); bozuk kayit gelse bile deger sinirlanir.
  void status(char* b,size_t n,uint8_t bond,bool sleep)const{
    auto top=[](unsigned v,unsigned m){return v>m?m:v;};
    snprintf(b,n,"F%03uB%03uE%03uS%uG%uW%03u",top(s.food,100),top(bond,100),top(s.energy,100),sleep?1u:0u,top(lastResult,3),top(s.wins,999));
  }
};

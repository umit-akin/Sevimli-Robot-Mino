#pragma once
// v0.9: v2 portable profile (90 bytes -> 120 ASCII chars). Reads legacy v1 (78/104).
// Deliberately excludes microphone prototypes, calibration, passwords, PIN, and device identifiers.
#include "behavior.h"
#include "pet.h"
#include "learn.h"
#include "protocol.h"
namespace SyncProfile {
constexpr size_t LEGACY_BYTES=78,LEGACY_TEXT=104,BYTES=90,TEXT=120;
static_assert(Dance::COUNT==8&&KWS::CLASSES==16,"profile layout changed");
constexpr char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
inline void put(uint8_t*& p,uint32_t v,int n){while(n--){*p++=uint8_t(v);v>>=8;}}
inline uint32_t get(const uint8_t*& p,int n){uint32_t v=0;for(int i=0;i<n;i++)v|=uint32_t(*p++)<<(8*i);return v;}
inline int digit(char c){const char* k=c?strchr(alphabet,c):nullptr;return k?int(k-alphabet):-1;}
inline bool encode(const Profile& f,const PetState& s,const Learn::Brain& b,char (&out)[TEXT+1]){
  uint8_t raw[BYTES]={};uint8_t* p=raw;
  *p++=2;size_t length=strnlen(s.robotName,20);memcpy(p,s.robotName,length);p+=20;
  *p++=s.food;*p++=s.energy;*p++=f.bond;*p++=f.volume;
  *p++=uint8_t(f.playful|(s.online<<1)|(b.askOn<<2));
  put(p,s.wins,2);put(p,s.rounds,2);put(p,f.interactions,4);put(p,f.touches,4);put(p,s.feeds,4);put(p,s.pets,4);
  put(p,b.lessons,2);put(p,b.confirmed,2);for(auto v:b.like)*p++=v;
  // 32 five-bit quiz values (0..31) packed into 20 bytes, exact for normal firmware counters.
  unsigned bit=0;for(int i=0;i<16;i++){if(b.ok[i]>31||b.all[i]>31)return false;uint8_t pair[2]={b.ok[i],b.all[i]};for(uint8_t v:pair)for(int j=0;j<5;j++,bit++)if(v&(1<<j))p[bit/8]|=1<<(bit%8);}
  p+=20;put(p,b.activeSeconds,4);*p++=b.memoryFlags;*p++=b.peakBond;put(p,b.dayOrdinal,4);put(p,b.dailySeconds,2);
  size_t at=0;for(size_t i=0;i<BYTES;i+=3){uint32_t v=(uint32_t(raw[i])<<16)|(uint32_t(raw[i+1])<<8)|raw[i+2];for(int j=18;j>=0;j-=6)out[at++]=alphabet[(v>>j)&63];}
  out[at]=0;return true;
}
inline bool decode(const char* text,Profile& f,PetState& s,Learn::Brain& b){
  if(!text)return false;
  const size_t length=strlen(text);if(length!=TEXT&&length!=LEGACY_TEXT)return false;
  uint8_t raw[BYTES]={};size_t at=0;
  for(size_t i=0;i<length;i+=4){uint32_t v=0;for(int j=0;j<4;j++){int x=digit(text[i+j]);if(x<0)return false;v=(v<<6)|uint32_t(x);}raw[at++]=v>>16;raw[at++]=v>>8;raw[at++]=v;}
  const uint8_t* p=raw;const uint8_t v=*p++;if((length==TEXT&&v!=2)||(length==LEGACY_TEXT&&v!=1))return false;Profile nf=f;PetState ns=s;Learn::Brain nb=b;
  memcpy(ns.robotName,p,20);ns.robotName[20]=0;p+=20;
  // Canonical zero padding: no hidden bytes after the name.
  for(int i=0,zero=0;i<20;i++){if(!ns.robotName[i])zero=1;else if(zero)return false;}
  if(!ns.robotName[0]||!Protocol::validName(ns.robotName))return false;
  ns.food=*p++;ns.energy=*p++;nf.bond=*p++;nf.volume=*p++;const uint8_t flags=*p++;
  if(ns.food>100||ns.energy>100||nf.bond>100||nf.volume>100||flags>7)return false;
  nf.playful=flags&1;ns.online=(flags>>1)&1;nb.askOn=(flags>>2)&1;
  ns.wins=get(p,2);ns.rounds=get(p,2);if(ns.wins>ns.rounds||ns.rounds>999)return false;
  nf.interactions=get(p,4);nf.touches=get(p,4);ns.feeds=get(p,4);ns.pets=get(p,4);nb.lessons=get(p,2);nb.confirmed=get(p,2);
  for(auto& v:nb.like)v=*p++;
  unsigned bit=0;for(int i=0;i<16;i++){uint8_t v[2]={};for(int k=0;k<2;k++)for(int j=0;j<5;j++,bit++)if(p[bit/8]&(1<<(bit%8)))v[k]|=1<<j;nb.ok[i]=v[0];nb.all[i]=v[1];}
  if(v==2){
    p+=20;nb.activeSeconds=get(p,4);nb.memoryFlags=*p++;nb.peakBond=*p++;nb.dayOrdinal=get(p,4);nb.dailySeconds=uint16_t(get(p,2));
  }else{
    // Had no active time: keep existing v2 age if the destination already has one.
    if(nf.touches||ns.pets)nb.memoryFlags|=Learn::M_TOUCH;
    if(ns.feeds)nb.memoryFlags|=Learn::M_FEED;
    if(ns.rounds)nb.memoryFlags|=Learn::M_GAME;
    for(auto taste:nb.like)if(taste!=50)nb.memoryFlags|=Learn::M_DANCE;
    if(nb.lessons)nb.memoryFlags|=Learn::M_LESSON;
    if(nb.confirmed)nb.memoryFlags|=Learn::M_QUESTION;
    if(nf.bond>nb.peakBond)nb.peakBond=nf.bond;
  }
  nb.level=Learn::stageOf(nb.activeSeconds);
  if(!nb.valid())return false;
  // Preserve already earned age, memories and current-day quota when syncing another copy.
  if(nb.activeSeconds<b.activeSeconds)nb.activeSeconds=b.activeSeconds;
  nb.memoryFlags|=b.memoryFlags;if(nb.peakBond<b.peakBond)nb.peakBond=b.peakBond;
  if(nb.dayOrdinal<b.dayOrdinal){nb.dayOrdinal=b.dayOrdinal;nb.dailySeconds=b.dailySeconds;}
  else if(nb.dayOrdinal==b.dayOrdinal&&nb.dailySeconds<b.dailySeconds)nb.dailySeconds=b.dailySeconds;
  nb.level=Learn::stageOf(nb.activeSeconds);
  f=nf;s=ns;b=nb;return true;
}
}

#pragma once
// v0.9.1: coherent state journal. Two alternating NVS blobs; each has a generation and CRC32.
// Older keys are read only during migration. Voice prototypes, Wi-Fi data remain separate.
#include <Preferences.h>
#include <stddef.h>
#include "behavior.h"
#include "pet.h"
#include "learn.h"
#include "protocol.h"
namespace StateStore {
inline bool validProfile(const Profile& f){
  return f.version==1&&f.bond<=100&&f.volume<=100&&f.vad>=20&&f.vad<=3000&&f.playful<=1&&
    f.extra1>=1&&f.extra1<=KWS::STOP&&f.extra2>=1&&f.extra2<=KWS::STOP&&
    memchr(f.name,0,sizeof(f.name))&&Protocol::validName(f.name);
}
inline bool validPet(const PetState& p){
  return p.version==3&&p.food<=100&&p.energy<=100&&p.wins<=p.rounds&&p.rounds<=999&&p.online<=1&&
    memchr(p.robotName,0,sizeof(p.robotName))&&p.robotName[0]&&Protocol::validName(p.robotName);
}
inline bool validBrain(const Learn::Brain& b){
  if(!b.valid())return false;
  for(int i=0;i<KWS::CLASSES;i++)if(b.all[i]>31)return false;
  return true;
}
inline void legacyMemories(const Profile& f,const PetState& p,Learn::Brain& b){
  if(f.touches||p.pets)b.memoryFlags|=Learn::M_TOUCH;
  if(p.feeds)b.memoryFlags|=Learn::M_FEED;
  if(p.rounds)b.memoryFlags|=Learn::M_GAME;
  for(auto v:b.like)if(v!=50)b.memoryFlags|=Learn::M_DANCE;
  if(b.lessons)b.memoryFlags|=Learn::M_LESSON;
  if(b.confirmed)b.memoryFlags|=Learn::M_QUESTION;
  if(f.bond>b.peakBond)b.peakBond=f.bond;
}
struct LegacyRecord{
  uint32_t magic=0x4d4e3931u,generation=0;
  Profile profile;PetState pet;Learn::LegacyBrain brain;
  uint32_t checksum=0;
};
struct Record{
  uint32_t magic=0x4d4e3931u,generation=0;
  Profile profile;PetState pet;Learn::Brain brain;
  uint32_t checksum=0;
};
template<class R> inline uint32_t crc(const R& r){
  uint32_t c=0xffffffffu;const auto* p=reinterpret_cast<const uint8_t*>(&r);
  for(size_t i=0;i<offsetof(R,checksum);i++){c^=p[i];for(int j=0;j<8;j++)c=(c>>1)^((c&1)?0xedb88320u:0u);}
  return c^0xffffffffu;
}
inline bool valid(const Record& r){
  return r.magic==0x4d4e3931u&&r.checksum==crc(r)&&validProfile(r.profile)&&validPet(r.pet)&&validBrain(r.brain);
}
inline bool newer(uint32_t a,uint32_t b){return a!=b&&uint32_t(a-b)<0x80000000u;}
class Journal{
  int slot=-1;uint32_t generation=0;bool damaged=false;
  static const char* key(int i){return i?"stateB":"stateA";}
  static bool read(Preferences& p,int i,Record& out){
    const size_t length=p.getBytesLength(key(i));
    if(length==sizeof(out))return p.getBytes(key(i),&out,sizeof(out))==sizeof(out)&&valid(out);
    LegacyRecord old{};
    if(length!=sizeof(old)||p.getBytes(key(i),&old,sizeof(old))!=sizeof(old)||old.magic!=0x4d4e3931u||
       old.checksum!=crc(old)||!validProfile(old.profile)||!validPet(old.pet)||!old.brain.valid())return false;
    out.generation=old.generation;out.profile=old.profile;out.pet=old.pet;out.brain.migrate(old.brain);
    legacyMemories(out.profile,out.pet,out.brain);out.checksum=crc(out);return true;
  }
public:
  void reset(){slot=-1;generation=0;damaged=false;}
  bool loaded()const{return slot>=0;}
  bool corrupt()const{return damaged;}
  bool load(Preferences& p,Profile& f,PetState& s,Learn::Brain& b){
    reset();Record x{},y{};const bool a=read(p,0,x),c=read(p,1,y);
    if(!a&&!c){
      // Neither slot is usable. Distinguish first install from data loss; do not
      // overwrite unreadable records with defaults. A valid remaining slot wins.
      damaged=p.isKey(key(0))||p.isKey(key(1));
      return false;
    }
    slot=c&&(!a||newer(y.generation,x.generation))?1:0;
    const Record& r=slot?y:x;generation=r.generation;f=r.profile;s=r.pet;b=r.brain;return true;
  }
  bool save(Preferences& p,const Profile& f,const PetState& s,const Learn::Brain& b){
    if(damaged||!validProfile(f)||!validPet(s)||!validBrain(b))return false;
    Record r{};r.generation=generation+1;r.profile=f;r.pet=s;r.brain=b;r.checksum=crc(r);
    const int next=slot==0?1:0;
    if(p.putBytes(key(next),&r,sizeof(r))!=sizeof(r))return false;
    Record check{};if(!read(p,next,check)||memcmp(&r,&check,sizeof(r)))return false;
    slot=next;generation=r.generation;return true;
  }
};
}

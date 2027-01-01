// v0.9.1 journal: legacy upgrade, fail/tear injection, CRC recovery, unchanged RAM.
#include "../yazilim/MINO_C3/app.cpp"
#include <cassert>
#include <cstdio>
static void reboot(){
  profile=Profile();pet.s=PetState();brain=Learn::Brain();
  profileDirty=petDirty=brainDirty=portablePending=false;
  loadData();
}
static std::string encode(){char wire[SyncProfile::TEXT+1];assert(SyncProfile::encode(profile,pet.s,brain,wire));return wire;}
static std::string nextWire(int i){
  Profile f=profile;PetState p=pet.s;Learn::Brain b=brain;
  f.bond=uint8_t((i*31)%101);p.food=uint8_t((i*43)%101);
  b.lessons=uint16_t(i*11);p.feeds=uint32_t(i*9999);
  char wire[SyncProfile::TEXT+1];assert(SyncProfile::encode(f,p,b,wire));return wire;
}
static const char* latest(){
  StateStore::Record a{},b{};
  const bool x=prefs.getBytesLength("stateA")==sizeof(a)&&prefs.getBytes("stateA",&a,sizeof(a))==sizeof(a)&&StateStore::valid(a);
  const bool y=prefs.getBytesLength("stateB")==sizeof(b)&&prefs.getBytes("stateB",&b,sizeof(b))==sizeof(b)&&StateStore::valid(b);
  assert(x||y);return y&&(!x||StateStore::newer(b.generation,a.generation))?"stateB":"stateA";
}
int main(){
  Profile legacy;legacy.bond=29;strcpy(legacy.name,"Eski");legacy.vad=142;
  PetState old;old.food=61;strcpy(old.robotName,"ESKI");
  Learn::LegacyBrain learned;learned.lessons=9;
  board.flash["mino1/profile"]=std::string(reinterpret_cast<char*>(&legacy),sizeof(legacy));
  board.flash["mino1/pet"]=std::string(reinterpret_cast<char*>(&old),sizeof(old));
  board.flash["mino1/brain"]=std::string(reinterpret_cast<char*>(&learned),sizeof(learned));
  setup();assert(profile.bond==29&&pet.s.food==61&&brain.lessons==9&&!strcmp(profile.name,"Eski"));
  const auto first=encode();profileDirty=petDirty=brainDirty=true;saveProfile();
  assert(board.flash.count("mino1/stateA"));reboot();assert(encode()==first);
  unsigned failed=0,torn=0,success=0;
  for(int i=1;i<=100;i++){
    const auto before=encode(),proposed=nextWire(i);
    // write failure, and a torn candidate that must not replace the previous generation
    board.flashFailNext=true;assert(!importPortable(proposed.c_str())&&encode()==before&&portablePending);failed++;
    reboot();assert(encode()==before);
    board.flashTornNext=true;assert(!importPortable(proposed.c_str())&&encode()==before&&portablePending);torn++;
    reboot();assert(encode()==before);
    assert(importPortable(proposed.c_str())&&encode()==proposed&&!portablePending);success++;
    reboot();assert(encode()==proposed&&!strcmp(profile.name,"Eski")&&profile.vad==142);
  }
  const auto previous=encode(),newValue=nextWire(101);assert(importPortable(newValue.c_str()));
  std::string k=std::string("mino1/")+latest();
  board.flash[k][offsetof(StateStore::Record,pet)+3]^=1; // same-length corrupt latest record
  reboot();assert(encode()==previous);
  assert(StateStore::newer(0,0xffffffffu)&&!StateStore::newer(0xffffffffu,0));
  assert(nvsOK);const auto before=encode();nvsOK=false;
  assert(!importPortable(nextWire(102).c_str())&&encode()==before);nvsOK=true;
  // Both journal slots corrupt: refuse to overwrite them with default profile
  // or an imported profile. Keep raw bytes for recovery.
  board.flash["mino1/stateA"]="invalidA";board.flash["mino1/stateB"]="invalidB";
  const auto raw=board.flash;reboot();
  assert(profileJournal.corrupt()&&!profileJournal.loaded());
  assert(!importPortable(nextWire(103).c_str()));profileDirty=true;saveProfile();
  assert(board.flash==raw);
  printf("GECTI NVS: eski 3 anahtar gocu, %u reddedilen yazim, %u yarim yazim, %u basarili yazim+reset, CRC geri donus, nesil tasmasi, NVS acilamadi; iki bozuk kayit korunur\n",failed,torn,success);
}

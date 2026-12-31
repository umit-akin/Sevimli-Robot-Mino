// v0.9.3: 360 days x 6 active hours, actual gated milestones, two-generation storage migration.
#include "../yazilim/MINO_C3/app.cpp"
#include <cassert>
#include <cstdio>
#include <string>
static void run(uint32_t ms){const uint32_t start=millis();while(millis()-start<ms)loop();}
static void age(Learn::Brain& b,uint32_t seconds,uint16_t daily=0,uint32_t day=20821){
  b.activeSeconds=seconds;b.level=Learn::stageOf(seconds);b.dayOrdinal=day;b.dailySeconds=daily;
}
static void clockTests(){
  using namespace Learn;
  static_assert(MAX_ACTIVE_SECONDS==7776000&&MAX_DAILY_SECONDS==21600,"360 x 6 saat");
  for(uint8_t i=0;i<8;i++){
    assert(stageOf(STAGE_SECONDS[i])==i+1);
    if(i)assert(stageOf(STAGE_SECONDS[i]-1)==i);
  }
  Brain b;GrowthClock c;
  assert(growthProgress(0)==1&&growthProgress(MAX_ACTIVE_SECONDS)==101);
  c.interact(0);c.tick(0,true,b);
  for(uint32_t t=1000;t<=3000;t+=1000)c.tick(t,true,b);
  assert(b.activeSeconds==0); // No authenticated calendar yet.
  b.dayOrdinal=20821;c.reset();c.interact(100);c.tick(100,true,b);
  for(uint32_t t=1100;t<=180100;t+=1000)c.tick(t,true,b);
  assert(b.activeSeconds==120&&b.dailySeconds==120); // Idle cannot accumulate beyond two minutes.
  c.tick(500000,true,b);assert(b.activeSeconds==120); // Clock jump not counted.
  c.interact(500000);c.tick(500000,true,b);
  for(int i=0;i<1000;i++)c.interact(500000); // Burst has no duration.
  c.tick(500000,true,b);assert(b.activeSeconds==120);
  c.tick(501000,false,b);c.tick(502000,true,b);c.tick(503000,true,b);
  assert(b.activeSeconds==120); // Sleep invalidated that interaction.
  c.reset();c.interact(0xfffffff0u);c.tick(0xfffffff0u,true,b);
  c.tick(0xfffffff0u+1000u,true,b);assert(b.activeSeconds==121);
  age(b,MAX_DAILY_SECONDS-1,MAX_DAILY_SECONDS-1);c.reset();c.interact(100);c.tick(100,true,b);
  c.tick(2100,true,b);assert(b.dailySeconds==MAX_DAILY_SECONDS&&b.activeSeconds==MAX_DAILY_SECONDS);
  c.tick(3100,true,b);assert(b.activeSeconds==MAX_DAILY_SECONDS);
  age(b,STAGE_SECONDS[1]-2);c.reset();c.interact(100);c.tick(100,true,b);
  assert(!milestoneReady(b,0,0));c.tick(2100,true,b,false);
  assert(b.activeSeconds==STAGE_SECONDS[1]-1&&b.level==1);
  c.tick(3100,true,b,false);assert(b.activeSeconds==STAGE_SECONDS[1]-1);
  b.memoryFlags=M_TOUCH|M_FEED;c.tick(4100,true,b,milestoneReady(b,0,0));assert(b.level==2);
  assert(!milestoneReady(b,3,0));b.memoryFlags|=M_LESSON;assert(milestoneReady(b,3,0));
  age(b,STAGE_SECONDS[2]);b.memoryFlags|=M_DANCE;assert(!milestoneReady(b,5,0)&&milestoneReady(b,5,1));
  age(b,STAGE_SECONDS[3]);b.lessons=1;assert(!milestoneReady(b,5,1));b.lessons=2;assert(!milestoneReady(b,4,1)&&milestoneReady(b,5,1));
  age(b,STAGE_SECONDS[4]);assert(!milestoneReady(b,5,1));b.confirmed=1;assert(milestoneReady(b,5,1));
  age(b,STAGE_SECONDS[5]);b.peakBond=39;assert(!milestoneReady(b,5,1));b.peakBond=40;assert(milestoneReady(b,5,1));
  age(b,STAGE_SECONDS[6]);b.memoryFlags|=M_GAME;b.peakBond=59;assert(!milestoneReady(b,5,1));b.peakBond=60;assert(milestoneReady(b,5,1));
  age(b,MAX_ACTIVE_SECONDS-1);c.reset();c.interact(100);c.tick(100,true,b);c.tick(2100,true,b);
  assert(b.activeSeconds==MAX_ACTIVE_SECONDS&&b.level==8&&b.valid());
  c.tick(3100,true,b);assert(b.activeSeconds==MAX_ACTIVE_SECONDS);
}
static void wireTests(){
  using namespace Learn;
  Profile f;PetState p;Brain src;age(src,STAGE_SECONDS[3],12345);src.memoryFlags=M_TOUCH;src.peakBond=60;
  char wire[SyncProfile::TEXT+1];assert(SyncProfile::encode(f,p,src,wire));
  Brain target;age(target,STAGE_SECONDS[4],20000);target.memoryFlags=M_FEED;target.peakBond=75;
  Profile nf;PetState np;assert(SyncProfile::decode(wire,nf,np,target));
  assert(target.level==5&&target.activeSeconds==STAGE_SECONDS[4]&&target.dailySeconds==20000&&target.memoryFlags==3&&target.peakBond==75);
  // Older day cannot roll back the cap; newer day may bring a new (bounded) allowance.
  src.dayOrdinal--;assert(SyncProfile::encode(f,p,src,wire));assert(SyncProfile::decode(wire,nf,np,target));
  assert(target.dayOrdinal==20821&&target.dailySeconds==20000);
  src.dayOrdinal=20822;assert(SyncProfile::encode(f,p,src,wire));assert(SyncProfile::decode(wire,nf,np,target));
  assert(target.dayOrdinal==20822&&target.dailySeconds==12345);
  // Legacy v1: exact prefix (78 bytes), change version first byte from 2→1. No age fields.
  std::string old(wire,SyncProfile::LEGACY_TEXT);
  const int second=SyncProfile::digit(old[1]);old[1]=SyncProfile::alphabet[(second&15)|16];
  assert(SyncProfile::decode(old.c_str(),nf,np,target)&&target.level==5&&target.dayOrdinal==20822&&target.dailySeconds==12345&&target.memoryFlags==3);
  Brain migrated;assert(SyncProfile::decode(old.c_str(),nf,np,migrated)&&migrated.level==1&&migrated.activeSeconds==0);
  src.dailySeconds=21601;assert(SyncProfile::encode(f,p,src,wire));assert(!SyncProfile::decode(wire,nf,np,target));
  uint32_t d;assert(Protocol::day("day 20821",d)&&d==20821&&Protocol::webAllowed("day 20821"));
  for(const auto* bad:{"day 00000","day 99999","day 2082","day 208210","day +2082","day 2082x","day 20821 x"})assert(!Protocol::day(bad,d)&&!Protocol::webAllowed(bad));
  const std::string demoPin=std::to_string(100000u+((20821u*37u)%900000u));
  std::string frame=demoPin+"|"+std::string(133,'a');const char* cmd=nullptr;size_t len=0;
  assert(Protocol::extractCommand(frame.data(),frame.size(),demoPin.c_str(),cmd,len)&&len==133);
  frame+='b';assert(!Protocol::extractCommand(frame.data(),frame.size(),demoPin.c_str(),cmd,len));
}
static void firmwareTests(){
  using namespace Learn;
  // Legacy journal, not only old individual keys: original profile, words and bonds survive.
  StateStore::LegacyRecord old;old.generation=17;old.profile.bond=65;old.profile.touches=5;old.pet.feeds=2;old.brain.lessons=4;old.brain.level=4;
  old.brain.like[1]=75;old.checksum=StateStore::crc(old);
  board.flash["mino1/stateA"]=std::string(reinterpret_cast<char*>(&old),sizeof(old));
  KWS::Prototype a{};a.count=3;a.v[0]=9;board.flash["mino1/p01"]=std::string(reinterpret_cast<char*>(&a),sizeof(a));
  setup();scene.end();assert(brain.level==1&&brain.activeSeconds==0&&brain.lessons==4&&brain.like[1]==75&&profile.bond==65&&proto[1].count==3&&proto[1].v[0]==9);
  assert((brain.memoryFlags&(M_TOUCH|M_FEED|M_DANCE|M_LESSON))==(M_TOUCH|M_FEED|M_DANCE|M_LESSON)&&brain.peakBond==65);
  // A baby can still express a fear chirp and receive care; no voice/dance/game/lesson path.
  react(KWS::SURPRISE);assert(mood==SCARED&&audio.playing()&&!audio.speaking());
  bool babble=false,human=false;
  live.poll(-1,0,[&](const uint8_t* packet,int n){if(n==Live::EVENT_LEN&&packet[0]=='E'&&packet[2]==Live::E_SAY){babble|=packet[3]>=17&&packet[3]<=19;human|=packet[3]<17;}return true;});
  assert(babble&&!human);
  phoneCommand("dance",false);assert(dance<0&&danceWait<0);
  phoneCommand("game",false);assert(pet.target==0);
  phoneCommand("lesson",true);assert(!lesson.active());
  phoneCommand("teach 1",true);assert(teaching<0);
  // Calendar requires a live authenticated session. Backwards/same day cannot reset allowance.
  phoneCommand("day 20821",true);assert(!brain.dayOrdinal);
  phoneCommand("link",true);phoneCommand("day 20821",true);assert(brain.dayOrdinal==20821);
  age(brain,STAGE_SECONDS[1]-1,100);brain.memoryFlags=0;growth.reset();phoneCommand("stroke",false);
  run(2200);assert(brain.level==1&&brain.activeSeconds==STAGE_SECONDS[1]-1);
  phoneCommand("feed",false);run(2200);assert(brain.level==2&&brain.activeSeconds>=STAGE_SECONDS[1]);
  assert((brain.memoryFlags&(M_TOUCH|M_FEED))==(M_TOUCH|M_FEED));
  const uint16_t quota=brain.dailySeconds;phoneCommand("day 20821",true);assert(brain.dailySeconds==quota);
  phoneCommand("day 20820",true);assert(brain.dayOrdinal==20821&&brain.dailySeconds==quota);
  phoneCommand("day 20822",true);assert(brain.dayOrdinal==20822&&!brain.dailySeconds);
  profile=Profile();pet.s=PetState();brain=Brain();loadData();
  assert(brain.dayOrdinal==20822&&brain.dailySeconds==0&&brain.level==2&&brain.valid());
  phoneCommand("sleep",false);const uint32_t before=brain.activeSeconds;run(1500);assert(brain.activeSeconds==before);
  // Long, ongoing activity cannot defer a growth checkpoint until the menu/lesson ends.
  phoneCommand("wake",false);audio.cancel();saveProfile();
  const auto start=brain.activeSeconds;const auto dailyStart=brain.dailySeconds;
  const int writes=board.flashWrites;menu.start(millis());
  for(int i=0;i<16;i++){menu.next(millis());phone.seen(millis());run(4000);}
  assert(menu.open&&brain.activeSeconds>=start+60&&board.flashWrites==writes+1);
  StateStore::Journal fresh;Profile savedProfile;PetState savedPet;Brain saved;
  assert(fresh.load(prefs,savedProfile,savedPet,saved));
  assert(saved.activeSeconds>=start+59&&saved.activeSeconds<brain.activeSeconds);
  assert(uint32_t(saved.dailySeconds)-dailyStart==saved.activeSeconds-start);
  // A due checkpoint never writes during playback. Unlink stops playback and saves once.
  assert(growthDirty);lastSave=millis()-Config::SAVE_INTERVAL;audio.tune(Tune::OK);
  assert(audio.playing());loop();assert(board.flashWrites==writes+1);
  const uint32_t finalSeconds=brain.activeSeconds;const uint16_t finalDaily=brain.dailySeconds;
  phoneCommand("unlink",true);
  assert(!phone.on()&&!audio.playing()&&sleeping&&!growthDirty&&board.flashWrites==writes+2);
  assert(fresh.load(prefs,savedProfile,savedPet,saved)&&saved.activeSeconds==finalSeconds&&saved.dailySeconds==finalDaily);
  phoneCommand("unlink",true);assert(board.flashWrites==writes+2);
  profile=Profile();pet.s=PetState();brain=Brain();loadData();
  assert(brain.activeSeconds==finalSeconds&&brain.dailySeconds==finalDaily);
}
int main(){clockTests();wireTests();firmwareTests();puts("GECTI gelisim: 360x6h, 8 evre ve deneyim esikleri, 120sn pencere, gunluk kota, millis tasmasi, uyku, eski NVS ve profil, bebeksilik, canli gecis, mesgulken kayit, ses ve ayrilma guvenligi");}

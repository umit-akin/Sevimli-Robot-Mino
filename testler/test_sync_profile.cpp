// v0.9 portable profile: lossless chosen fields, authenticated write, persistent NVS and loading display.
#include "../yazilim/MINO_C3/app.cpp"
#include <cstdio>
#include <cassert>
#include <string>
static void run(uint32_t ms){const uint32_t start=millis();while(millis()-start<ms)loop();}
int main(){
  setup();run(6500);
  Profile want=profile;PetState state=pet.s;Learn::Brain learned=brain;
  strcpy(state.robotName,"MİNO");state.food=93;state.energy=69;state.wins=7;state.rounds=11;state.feeds=123456;state.pets=98765;state.online=1;
  want.bond=85;want.volume=42;want.playful=0;want.interactions=4294967290u;want.touches=45678;
  learned.activeSeconds=Learn::STAGE_SECONDS[5];learned.level=Learn::stageOf(learned.activeSeconds);learned.dayOrdinal=20821;learned.dailySeconds=1200;learned.memoryFlags=63;learned.peakBond=85;learned.lessons=400;learned.confirmed=390;learned.askOn=0;for(int i=0;i<16;i++){learned.ok[i]=i;learned.all[i]=i+15;}for(int i=0;i<8;i++)learned.like[i]=10+i*11;
  char wire[SyncProfile::TEXT+1],actual[SyncProfile::TEXT+1];assert(SyncProfile::encode(want,state,learned,wire)&&strlen(wire)==SyncProfile::TEXT);
  Profile f;PetState p;Learn::Brain b;assert(SyncProfile::decode(wire,f,p,b)&&SyncProfile::encode(f,p,b,actual)&&!strcmp(wire,actual));
  assert(f.interactions==want.interactions&&p.feeds==state.feeds&&b.all[15]==30&&b.ok[15]==15);
  // Nonportable state stays on the robot; commands from HTTP must never sync it.
  strcpy(profile.name,"LocalOwner");profile.vad=142;proto[KWS::HEY].count=7;const auto original=proto[KWS::HEY];
  std::string cmd=std::string("sync ")+wire;auto before=profile.bond;
  phoneCommand(cmd.c_str(),false);assert(profile.bond==before&&!Protocol::webAllowed(cmd.c_str()));
  phoneCommand("syncshow",false);assert(!syncUntil);
  phoneCommand(cmd.c_str(),true);assert(profile.bond==85&&pet.s.food==93&&brain.lessons==400&&!memcmp(&original,&proto[KWS::HEY],sizeof(original)));
  assert(!strcmp(profile.name,"LocalOwner")&&profile.vad==142&&!portablePending);
  assert(SyncProfile::encode(profile,pet.s,brain,actual)&&!strcmp(actual,wire));
  profile=Profile();pet.s=PetState();brain=Learn::Brain();loadData();
  assert(SyncProfile::encode(profile,pet.s,brain,actual)&&!strcmp(actual,wire));
  // Wrong version, invalid chars, incomplete values and over-range fields never alter the state.
  std::string bad=wire;bad[0]='B';assert(!importPortable(bad.c_str()));bad=wire;bad[33]='!';assert(!importPortable(bad.c_str()));
  assert(!importPortable("A")&&!importPortable(nullptr));
  auto invalid=state;invalid.food=101;assert(SyncProfile::encode(want,invalid,learned,actual)&&!importPortable(actual));
  invalid=state;invalid.wins=12;assert(SyncProfile::encode(want,invalid,learned,actual)&&!importPortable(actual));
  assert(SyncProfile::encode(profile,pet.s,brain,actual)&&!strcmp(actual,wire));
  // Loading card changes OLED frames over time. Success activates wake sequence; abort and timeout clear effect.
  scene.end();sleeping=false;phoneCommand("syncshow",true);assert(syncUntil);run(300);const auto first=board.screen;run(500);assert(board.screen.lit(0,0,128,64)!=first.lit(0,0,128,64));
  phoneCommand("syncdone",true);assert(!syncUntil&&syncWakeUntil&&!sleeping);
  phoneCommand("syncshow",true);phoneCommand("syncabort",true);assert(!syncUntil);
  phoneCommand("syncshow",true);run(12300);assert(!syncUntil);
  printf("GECTI profil: 120 karakter, tam alanlar, NVS geri yukleme, izin, gecersiz veriyi reddetme, OLED animasyon ve uyanis\n");
}

// Full main-loop integration on a fake board; each scenario runs in a fresh process.
#include "../yazilim/MINO_C3/app.cpp"
#include <cassert>
#include <cstdio>
int main(int argc,char** argv){
  assert(argc==2);
  const std::string scenario=argv[1];
  Preferences seed;assert(seed.begin("mino1"));
  Profile before;before.bond=72;PetState p;p.feeds=33;Learn::Brain b;b.lessons=19;
  StateStore::Journal j;
  if(scenario!="missing")assert(j.save(seed,before,p,b));
  const uint32_t version=scenario=="stale"?MINO_FW_CODE+1:MINO_FW_CODE;
  if(scenario=="bad-marker")board.flash["mino1/otaBoot"]="x";
  else if(scenario!="corrupt")assert(seed.putBytes("otaBoot",&version,sizeof(version))==sizeof(version));
  if(scenario=="corrupt"){
    const auto old=board.flash["mino1/stateA"];
    board.flash["mino1/stateA"][0]^=1;
    board.flash["mino1/stateB"]=old;board.flash["mino1/stateB"][0]^=1;
  }
  if(scenario=="success")board.now=0xfffffd00u; // probation crosses millis wrap
  if(scenario=="no-audio")board.rx=true; // injected I2S init failure persists through retry
  if(scenario=="no-oled")board.oledFail=true;
  if(scenario=="nvs-fail")board.flashOpenFail=true;
  const auto journal=board.flash;
  setup();
  if(scenario=="stale"){
    assert(!bootBlocked&&!updatedBoot&&!seed.isKey("otaBoot"));
    assert(scene.id==Scene::HELLO&&board.pulses>0&&profile.bond==72);
  }else {
    assert(scene.id==Scene::NONE&&board.pulses==0&&!updatedBoot);
    if(scenario=="success"){
      const uint32_t start=millis();while(millis()-start<1800){loop();assert(board.pulses==0&&!updatedBoot&&seed.isKey("otaBoot"));}
      while(!updatedBoot&&millis()-start<4000)loop();
      assert(!bootBlocked&&updatedBoot&&scene.id==Scene::HELLO&&board.pulses>0&&!seed.isKey("otaBoot"));
      assert(profile.bond==72&&pet.s.feeds==33&&brain.lessons==19);
    }else {
      const uint32_t start=millis();while(millis()-start<9000)loop();
      assert(bootBlocked&&!updatedBoot&&scene.id==Scene::NONE&&board.pulses==0);
      assert(board.flash==journal); // never erase/replace failed update evidence
    }
  }
  printf("GECTI OTA robot acilis simulasyonu: %s\n",scenario.c_str());
}

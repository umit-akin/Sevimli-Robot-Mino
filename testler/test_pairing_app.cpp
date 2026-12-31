#define MINO_SECURITY_HOST_TEST 1
#include "../yazilim/MINO_C3/app.cpp"
#include <cassert>
#include <iostream>
static void runFor(uint32_t ms){uint32_t start=millis();while(millis()-start<ms)loop();}
static void hold(uint32_t ms){board.touch=HIGH;runFor(ms);board.touch=LOW;runFor(180);}
int main(){
  setup();runFor(6000);assert(!network.pairing()&&!radio.on);
  phoneCommand("t6",true);runFor(200);assert(!network.pairing());
  hold(5200);assert(network.pairing()&&radio.on&&board.screenOn&&!off);
  const uint32_t code=network.pairCode();runFor(31000);assert(network.pairing()&&code!=network.pairCode());
  runFor(90000);assert(!network.pairing()&&!radio.on);
  board.touch=HIGH;runFor(8300);assert(scene.id==Scene::BYE||off);board.touch=LOW;runFor(8000);assert(off&&!board.screenOn);
  std::cout<<"GECTI gercek app.cpp + guvenli radyo: fiziksel 5 sn, sanal t6 reddi, kod donusumu, 2 dk, 8 sn kapanma\n";
}

#include "../MINO_C3/behavior.h"
#include <cassert>
#include <iostream>

static void advance(Motion& motion, uint32_t duration){
  for(uint32_t elapsed=0;elapsed<duration;elapsed+=20){
    arduino.now+=20;
    motion.tick();
  }
}

static void checkLocked(int failedPin, int expectedAttachCount){
  arduino={};
  arduino.failedPin=failedPin;
  Motion motion;
  motion.begin();
  assert(!motion.ready());
  assert(arduino.attachCount==expectedAttachCount);
  assert(!arduino.attached[Config::PAN]&&!arduino.attached[Config::TILT]);
  assert(!motion.jog(1,1)&&!motion.center());
  motion.gesture(DANCE_MOVE);
  assert(!motion.noisy());
  advance(motion,20);
  assert(!motion.noisy()&&arduino.positiveWrites==0);
}

int main(){
  static_assert(Config::DIFFERENTIAL);
  if constexpr(!Config::ENABLE_SERVOS){
    checkLocked(-1,0);
    std::cout<<"PASS disarmed neck: no servo attach, output or microphone suppression\n";
  }else{
    checkLocked(Config::PAN,2);
    checkLocked(Config::TILT,2);

    arduino={};
    Motion motion;
    motion.begin();
    assert(motion.ready());
    const uint32_t leftCenter=arduino.duty[Config::PAN];
    const uint32_t rightCenter=arduino.duty[Config::TILT];
    assert(leftCenter>0&&rightCenter>0);
    advance(motion,900);
    assert(arduino.duty[Config::PAN]==0&&arduino.duty[Config::TILT]==0);
    assert(motion.center());
    assert(arduino.duty[Config::PAN]==leftCenter&&arduino.duty[Config::TILT]==rightCenter);
    advance(motion,400);
    assert(arduino.duty[Config::PAN]==0&&arduino.duty[Config::TILT]==0);

    assert(!motion.jog(9,0)&&!motion.jog(0,16));
    assert(motion.jog(7,0));
    advance(motion,200);
    assert(arduino.duty[Config::PAN]>leftCenter&&arduino.duty[Config::TILT]<rightCenter);
    advance(motion,920);
    assert(arduino.duty[Config::PAN]==leftCenter&&arduino.duty[Config::TILT]==rightCenter);
    advance(motion,600);
    assert(arduino.duty[Config::PAN]==0&&arduino.duty[Config::TILT]==0);
    std::cout<<"PASS armed neck: partial attach interlock, idle center and jog return\n";
  }
}

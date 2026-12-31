// Independent full-duration mathematical simulation of the actual production GrowthClock.
// 360 calendar dates, six active hours each, 18h unattended; UINT32 millis wraps.
// Milestones are assumed completed (separately gated in end-to-end lifecycle tests).
#include "../../yazilim/MINO_C3/learn.h"
#include <cassert>
#include <cstdio>
int main(){
  using namespace Learn;
  Brain b;GrowthClock c;
  b.memoryFlags=63;b.peakBond=80;b.lessons=3;b.confirmed=1;
  uint64_t timeMs=0xffffff00u;unsigned transitions=0;uint8_t prev=1;
  for(uint32_t d=0;d<360;d++){
    b.dayOrdinal=20821+d;b.dailySeconds=0;
    const uint32_t start=uint32_t(timeMs);c.interact(start);c.tick(start,true,b,true);
    for(uint32_t sec=1;sec<=MAX_DAILY_SECONDS;sec++){
      const uint32_t now=uint32_t(timeMs+uint64_t(sec)*1000u);
      c.tick(now,true,b,milestoneReady(b,5,1));
      if(sec%90==0)c.interact(now);
      if(b.level!=prev){assert(b.level==prev+1);prev=b.level;transitions++;}
    }
    assert(b.dailySeconds==MAX_DAILY_SECONDS);
    assert(b.activeSeconds==(d+1)*MAX_DAILY_SECONDS);
    assert(b.level==stageOf(b.activeSeconds)&&b.valid());
    const uint32_t a=b.activeSeconds;
    c.interact(uint32_t(timeMs+21601000));c.tick(uint32_t(timeMs+21601000),true,b,true);
    c.tick(uint32_t(timeMs+21602000),true,b,true);assert(b.activeSeconds==a);
    c.tick(uint32_t(timeMs+21603000),false,b,true);
    timeMs+=86400000ull; // no growth for remaining 18 hours.
    c.tick(uint32_t(timeMs-1),false,b,true);assert(b.activeSeconds==a);
  }
  assert(transitions==7&&b.activeSeconds==MAX_ACTIVE_SECONDS&&b.level==8&&b.dailySeconds==MAX_DAILY_SECONDS);
  std::printf("GECTI 360 gun tam sanal GrowthClock: %lu aktif saniye, %u evre gecisi, gunluk 21600 sn kota ve 18h bekleme, 32-bit millis tasmasi\n",(unsigned long)b.activeSeconds,transitions);
}

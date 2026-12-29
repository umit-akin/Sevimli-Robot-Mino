// Mikrofon on isleme: DC atma, kazanc, gurultu tabani, VAD'in gurultude hazirlanabilmesi.
#include "../yazilim/MINO_C3/config.h"
#include "../yazilim/MINO_C3/dsp.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::printf("HATA %s:%d  %s\n",__FILE__,__LINE__,#x);std::exit(1);}}while(0)
static int16_t blk[Config::BLOCK];
static uint32_t feed(Dsp::DcBlock& d,double hz,double amp,int32_t offset,int blocks){
  static uint64_t n=0;uint32_t r=0;
  for(int b=0;b<blocks;b++){for(int i=0;i<Config::BLOCK;i++,n++)blk[i]=Dsp::toPcm16(d.step(int32_t(amp*sin(6.283185307*hz*n/16000))+offset),Config::MIC_GAIN);r=Dsp::rms(blk,Config::BLOCK);}
  return r;
}
int main(){
  Dsp::DcBlock d;
  // 24 bitte 40000'lik kayma eskiden rms = 40000/256*4 = 625 verirdi; esik 180 hic asagi inmezdi.
  CHECK(feed(d,0,0,40000,20)<=1);
  d.reset();const uint32_t speech=feed(d,500,30000,40000,20);   // 30000 tepe -> 30000/256*4/1.414 = 331
  CHECK(speech>315&&speech<345);
  d.reset();CHECK(feed(d,125,30000,-90000,40)>300);             // en alt KWS bandi korunur
  d.reset();CHECK(feed(d,500,8388607,0,4)<=32768);              // tam olcek tasmaz
  CHECK(Dsp::toPcm16(8388607,4)==32767&&Dsp::toPcm16(-8388608,4)==-32768&&Dsp::toPcm16(64,4)==1);
  CHECK(Dsp::rms(blk,0)==0);

  Dsp::NoiseFloor n;CHECK(n.threshold(180)==180);
  for(int i=0;i<200;i++)n.update(40);
  CHECK(n.threshold(180)==180);                                             // sessiz oda: taban esik
  int blocks=0;while(n.threshold(180)<=400&&blocks<1000){n.update(400);blocks++;}
  CHECK(blocks<200);                                                        // fan acildi: 3,2 sn icinde uyum
  for(int i=0;i<2000;i++)n.update(400);
  CHECK(n.threshold(180)>900&&n.threshold(180)<=1000);
  int down=0;while(n.threshold(180)>180&&down<1000){n.update(40);down++;}
  CHECK(down<20);
  for(int i=0;i<5000;i++)n.update(60000);
  CHECK(n.threshold(180)<=Dsp::NoiseFloor::CEIL);
  std::printf("GECTI dsp: DC atma, kazanc, konusma rms=%lu, gurultuye uyum %d blok (%.1f sn), donus %d blok\n",(unsigned long)speech,blocks,blocks*.016,down);
}

#include "../yazilim/MINO_C3/protocol.h"
#include "../yazilim/MINO_C3/sleep_clock.h"
#include "../yazilim/MINO_C3/pet.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#define CHECK(x) do{if(!(x)){std::printf("HATA %s:%d  %s\n",__FILE__,__LINE__,#x);std::exit(1);}}while(0)
static void protocol(){
  using namespace Protocol;
  CHECK(!pinValid("")&&!pinValid("482731")&&!pinValid("123456")&&!pinValid("12a456")&&!pinValid(nullptr));
  const char* pin="739418";
  CHECK(pinValid(pin)&&pinMatches(pin,pin)&&!pinMatches("739419",pin)&&!pinMatches("",pin)&&!pinMatches("73941",pin));
  CHECK(!pinMatches("",""));                                   // bos PIN hicbir seyi acmaz
  const char* cmd=nullptr;size_t n=0;
  CHECK(extractCommand("739418|feed",11,pin,cmd,n)&&std::string(cmd,n)=="feed");
  CHECK(!extractCommand("739419|feed",11,pin,cmd,n)&&!extractCommand("739418|",7,pin,cmd,n)&&!extractCommand("739418feed",10,pin,cmd,n));
  const char bad[]={'7','3','9','4','1','8','|','f',0,'x'};CHECK(!extractCommand(bad,sizeof(bad),pin,cmd,n));
  for(const char* s:{"config MINO|25|35|1|1","ai dance","wx 250 1","join TEST","wififorget","teachhey","lesson","quiz","dance0","dance9","dance1x","off ","reset YES",""})CHECK(!webAllowed(s));
  for(const char* s:{"pet","stop","dance","dance1","dance8","faces","off","wake"})CHECK(webAllowed(s));
  uint32_t secs=0;CHECK(clock("clock 235959",secs)&&secs==86399&&webAllowed("clock 235959"));
  for(const char* bad:{"clock 240000","clock 126000","clock 125960","clock 12345","clock 1234ab","clock 1234567","clock  12345"})CHECK(!clock(bad,secs)&&!webAllowed(bad));
  CHECK(extractCommand("739418|clock 235959",19,pin,cmd,n)&&n==12);
  SleepClock clk;CHECK(!clk.known());clk.set(86399,0xffffff00u);CHECK(clk.minute()==1439);clk.tick(744);CHECK(clk.known()&&clk.minute()==0);clk.tick(60744);CHECK(clk.minute()==1);
  Settings s{};
  CHECK(parseSettings("MINO|100|0|1|0",s)&&s.bond==100&&s.volume==0&&s.playful==1&&s.online==0);
  for(const char* b:{"MINO|101|0|1|0","MINO|0|0|1|2","MINO|0|0|1|0extra","bad\nname|0|0|1|0","MINO|0|0|1","123456789012345678901|0|0|1|0","MINO"})CHECK(!parseSettings(b,s));
  CHECK(parseSettings("|0|0|1|1",s)&&std::string(s.name)=="MINO");
  // PIN deneme-yanilma siniri
  PinGuard g;uint32_t t=4294960000u;                           // millis() tasmasi yakininda da calismali
  for(int i=0;i<4;i++){g.fail(t);CHECK(!g.locked(t));}
  g.fail(t);CHECK(g.locked(t)&&g.locked(t+29999)&&!g.locked(t+30000));
  t+=30000;g.fail(t);CHECK(g.locked(t+59999)&&!g.locked(t+60000));
  t+=60000;g.ok();CHECK(!g.locked(t));
  uint32_t now=0;int tries=0;while(now<24u*3600000){if(!g.locked(now)){g.fail(now);tries++;}now+=20;}
  CHECK(tries<200);
  std::printf("GECTI protokol: PIN, izin listesi, ayarlar; 24 saatte en cok %d PIN denemesi\n",tries);
}
static void pet(){
  Pet p;p.begin(0);CHECK(p.feed(0)&&p.s.food==82&&!p.feed(100));
  CHECK(p.pet(1200)&&p.s.pets==1&&p.game(2400,2)&&!p.game(3500,1)&&p.guess(2500,2)==-1);
  CHECK(p.guess(3600,2)==1&&p.s.wins==1&&p.s.energy==77);
  CHECK(p.update(301000,true)&&p.s.energy==83&&p.s.food==80);
  char b[24];p.status(b,sizeof(b),25,false);CHECK(!strcmp(b,"F080B025E083S0G1W001"));
  Pet bozuk;bozuk.s.food=255;bozuk.s.energy=255;bozuk.s.wins=65535;bozuk.lastResult=255;bozuk.status(b,sizeof(b),255,true);CHECK(!strcmp(b,"F100B100E100S1G3W999")); // bozuk kayit
  p.s.food=p.s.energy=100;p.s.wins=999;p.lastResult=3;p.status(b,sizeof(b),100,true);CHECK(strlen(b)==20);
  std::printf("GECTI evcil hayvan: besleme, bekleme, oyun, durum metni 20 bayt\n");
}
int main(){protocol();pet();}

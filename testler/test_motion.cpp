// Boyun davranisi. MINO_NECK_ARMED = 0, 1 ve 2 icin ayri ayri derlenir.
#include "../yazilim/MINO_C3/behavior.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::printf("HATA %s:%d  %s\n",__FILE__,__LINE__,#x);std::exit(1);}}while(0)

static int us(int pin){return int(uint64_t(arduino.duty[pin])*20000/((1u<<Config::PWM_BITS)-1)+1);}
static void advance(Motion& m,uint32_t ms){for(uint32_t e=0;e<ms;e+=20){arduino.now+=20;m.tick();}}

static void axisTests(){
  // Rastgele hedeflerle: hiz/ivme siniri, sinir asmama ve hedefe varis.
  uint32_t seed=7;Neck::Axis a;const int lim=Config::PAN_LIMIT*100;int maxV=0;
  for(int k=0;k<20000;k++){
    seed=seed*1664525u+1013904223u;const int target=int((seed>>8)%(2*lim+1))-lim,steps=1+int((seed>>4)%60);
    for(int i=0;i<steps;i++){
      const int p=a.pos,v=a.vel;a.follow(target);
      CHECK(Neck::absI(a.pos)<=lim);
      CHECK(Neck::absI(a.pos-p)<=Neck::VMAX+Neck::ACC);
      CHECK(a.vel==0||Neck::absI(a.vel-v)<=Neck::ACC);
      maxV=std::max(maxV,Neck::absI(a.vel));
    }
  }
  CHECK(maxV==Neck::VMAX);
  for(int t=-lim;t<=lim;t+=37){a={};int n=0;while(!a.still(t)){a.follow(t);CHECK(++n<100);CHECK(Neck::absI(a.pos)<=Neck::absI(t));}}
  // Darbe her durumda guvenli aralikta ve isaret dogru.
  for(int c=-20000;c<=20000;c+=50)for(int u:{50,56,100,120})for(bool r:{false,true}){
    const int p=Neck::pulse(c,u,0,r);CHECK(p>=Config::SERVO_MIN_US&&p<=Config::SERVO_MAX_US);
  }
  CHECK(Neck::pulse(1000,100,0,false)==1600&&Neck::pulse(1000,100,0,true)==1400&&Neck::pulse(0,56,15,false)==1515);
  CHECK(Neck::duty(1500)==1228);
  std::printf("GECTI eksen izleyici: hiz %d, ivme %d santiderece/adim; darbe siniri\n",Neck::VMAX,Neck::ACC);
}
static void locked(int failed,int attaches){
  arduino={};arduino.failedPin=failed;Motion m;m.begin();
  CHECK(!m.ready()&&arduino.attachCount==attaches);
  CHECK(!arduino.attached[Config::PAN]&&!arduino.attached[Config::TILT]);
  CHECK(arduino.duty[Config::PAN]==0&&arduino.duty[Config::TILT]==0);
  const int before=arduino.positiveWrites;
  CHECK(!m.jog(1,1)&&!m.jog(0,5)&&!m.center());
  for(Gesture g:{NOD,SHAKE,LOOK,TILT_MOVE,NECK_JOG,POSE}){m.gesture(g);m.pose(20,8);CHECK(!m.noisy());advance(m,3000);}
  CHECK(arduino.positiveWrites==before);
}
static void touchTests(){
  arduino={};Touch t;t.begin();CHECK(arduino.mode[Config::TOUCH]==INPUT_PULLDOWN);
  auto run=[&](int level,uint32_t ms){int r=0;arduino.touchLevel=level;for(uint32_t e=0;e<ms;e+=5){arduino.now+=5;if(int v=t.tick())r=v;}return r;};
  CHECK(run(LOW,500)==0);
  run(HIGH,100);CHECK(run(LOW,500)==1);
  run(HIGH,100);run(LOW,120);run(HIGH,100);CHECK(run(LOW,500)==2);
  for(int n:{3,4,6}){for(int i=0;i<n;i++){run(HIGH,100);if(i<n-1)CHECK(run(LOW,120)==0);}CHECK(run(LOW,500)==4);}   // uc ve fazlasi: menu
  CHECK(run(HIGH,1000)==0&&t.held(arduino.now)>=Config::HOLD_SLEEP_MS);CHECK(run(LOW,600)==3&&!t.held(arduino.now));   // uzun: parmak kalkinca
  CHECK(run(HIGH,Config::HOLD_PAIR_MS+100)==0);CHECK(run(LOW,600)==6);
  CHECK(run(HIGH,Config::HOLD_OFF_MS-100)==0&&t.held(arduino.now));CHECK(run(HIGH,300)==5&&!t.held(arduino.now));       // cok uzun: basiliyken
  CHECK(run(HIGH,3000)==0&&run(LOW,600)==0);                   // kapanistan sonra birakmak uyku sayilmaz
  run(HIGH,100);run(LOW,120);CHECK(run(HIGH,1000)==0&&run(LOW,600)==3);   // kisa + uzun: yalniz uzun
  run(HIGH,20);CHECK(run(LOW,600)==0);                         // 40 ms alti parazit
  arduino={};arduino.touchLevel=HIGH;Touch s;s.begin();int r=0;  // acilista basili kalmis sensor
  for(int e=0;e<9000;e+=5){arduino.now+=5;if(int v=s.tick())r=v;}CHECK(r==0);
  std::printf("GECTI dokunma: tek, cift, uc, uzun, 5 sn eslestirme, 8 sn kapanis, parazit, acilista takili\n");
}
static void hapticTests(){
  arduino={};Motion m;m.begin();
  advance(m,950);
  m.buzzPattern(9,300,50); // max 3 x 250 ms, min 100 ms off
  if(!Config::ENABLE_HAPTIC){CHECK(!arduino.level[Config::HAPTIC]);return;}
  CHECK(arduino.level[Config::HAPTIC]&&m.noisy());
  int on=0,starts=1;bool prev=true;
  for(int i=0;i<1500;i+=10){
    if(arduino.level[Config::HAPTIC])on+=10;
    arduino.now+=10;m.tick();
    const bool high=arduino.level[Config::HAPTIC];
    if(high&&!prev)starts++;
    prev=high;
    if(i<1200)m.buzzPattern(3,250);
  }
  CHECK(starts==3&&on==750&&!arduino.level[Config::HAPTIC]&&!m.noisy());
  advance(m,200);m.buzzPattern(2,85);CHECK(arduino.level[Config::HAPTIC]);m.stop();
  CHECK(!arduino.level[Config::HAPTIC]);advance(m,2000);CHECK(!arduino.level[Config::HAPTIC]);
  arduino.now=0xFFFFFFE0u;m.buzzPattern(2,80,100);advance(m,80);CHECK(!arduino.level[Config::HAPTIC]);advance(m,100);CHECK(arduino.level[Config::HAPTIC]);advance(m,80);CHECK(!arduino.level[Config::HAPTIC]);
  std::printf("GECTI titresim: darbe, bosluk, bekleme, iptal, millis tasmasi\n");
}
int main(){
  hapticTests();touchTests();
  if(MINO_NECK_ARMED==0){
    axisTests();locked(-1,0);
    std::printf("GECTI asama 0: hicbir servo darbesi yok\n");return 0;
  }
  locked(Config::PAN,1);
  if(MINO_NECK_ARMED==2)locked(Config::TILT,2);
  arduino={};Motion m;m.begin();
  CHECK(m.panReady()&&m.tiltReady()==(MINO_NECK_ARMED==2));
  if(MINO_NECK_ARMED==2)CHECK(arduino.attachAt[Config::TILT]-arduino.attachAt[Config::PAN]>=300);
  const uint32_t c=Neck::duty(1500);
  CHECK(arduino.duty[Config::PAN]==c);
  advance(m,900);CHECK(arduino.duty[Config::PAN]==0&&arduino.duty[Config::TILT]==0);
  CHECK(m.center()&&arduino.duty[Config::PAN]==c);advance(m,500);CHECK(arduino.duty[Config::PAN]==0);
  // Jog: sinirlar, dogru eksen, merkeze donus
  CHECK(!m.jog(Config::TILT_LIMIT+1,0)&&!m.jog(0,Config::PAN_LIMIT+1)&&!m.jog(0,0));
  CHECK(m.jog(0,20));advance(m,1200);
  CHECK(us(Config::PAN)>=1500+20*Config::PAN_US10_PER_DEG/10-3);
  advance(m,800);CHECK(arduino.duty[Config::PAN]==c||arduino.duty[Config::PAN]==0);
  advance(m,800);CHECK(arduino.duty[Config::PAN]==0&&!m.noisy());
  if(MINO_NECK_ARMED==2){CHECK(m.jog(-6,0));advance(m,1000);CHECK(us(Config::TILT)<1500-6*Config::TILT_US10_PER_DEG/10+4);advance(m,1800);}
  else {CHECK(!m.jog(5,0));m.gesture(NOD);CHECK(!m.noisy());}
  // Her hareket yazilim sinirinda kalir, biter ve servoyu birakir. Rastgele kesintiler dahil.
  uint32_t seed=99;int loP=9999,hiP=0,loT=9999,hiT=0;
  for(int k=0;k<4000;k++){
    seed=seed*1664525u+1013904223u;
    const bool dance=(seed>>24)%3==0;if(!dance)m.gesture(Gesture(1+(seed>>9)%5));if((seed>>20)%7==0)m.stop();
    const uint32_t ms=20*(1+(seed>>12)%130);
    for(uint32_t e=0;e<ms;e+=20){arduino.now+=20;if(dance)m.pose(int(seed>>8)%90-45,int(seed>>18)%50-25);m.tick();   // sinir disi dans pozu
      if(arduino.duty[Config::PAN]){loP=std::min(loP,us(Config::PAN));hiP=std::max(hiP,us(Config::PAN));}
      if(arduino.duty[Config::TILT]){loT=std::min(loT,us(Config::TILT));hiT=std::max(hiT,us(Config::TILT));}
    }
  }
  const int dp=Config::PAN_LIMIT*Config::PAN_US10_PER_DEG/10+2,dt=Config::TILT_LIMIT*Config::TILT_US10_PER_DEG/10+2;
  CHECK(loP>=1500-dp&&hiP<=1500+dp);
  if(MINO_NECK_ARMED==2)CHECK(loT>=1500-dt&&hiT<=1500+dt);
  advance(m,3500);CHECK(!m.noisy()&&arduino.duty[Config::PAN]==0&&arduino.duty[Config::TILT]==0);
  // Dans pozu: cagrildikca tutulur; cagri kesilirse 1 sn sonra bas kendiliginden ortaya doner ve servo birakilir
  for(int i=0;i<60;i++){m.pose(20,0);advance(m,20);}CHECK(us(Config::PAN)>=1500+20*Config::PAN_US10_PER_DEG/10-3&&m.noisy());
  advance(m,900);CHECK(us(Config::PAN)>1550);advance(m,2500);CHECK(arduino.duty[Config::PAN]==0&&!m.noisy());
  // Yavas dongu (ekran cizimi 60 ms): kacan adimlar telafi edilir, bas ayni surede varir ve sinirda kalir
  int slow=0;for(;slow<2000&&(!arduino.duty[Config::PAN]||us(Config::PAN)<1500+20*Config::PAN_US10_PER_DEG/10-3);slow+=60){m.pose(20,0);arduino.now+=60;m.tick();}
  CHECK(slow<=720);advance(m,4000);CHECK(arduino.duty[Config::PAN]==0);
  std::printf("GECTI asama %d: kilit, jog, dans pozu, 4000 rastgele hareket; pan %d-%d us, tilt %d-%d us\n",MINO_NECK_ARMED,loP,hiP,loT==9999?0:loT,hiT);
}

// Butun program (app.cpp), sahte kart uzerinde: acilis, menu, ders, soru, dans, uyku, kapanis, rastgele kullanim.
// Kullanim: test_app [baslangic_ms]   -> uzun sure acik kalmayi (millis tasmasi) denemek icin
#include "../yazilim/MINO_C3/app.cpp"
#include <string>
#define CHECK(x) do{if(!(x)){std::printf("HATA %s:%d  %s  (t=%u)\n%s\n",__FILE__,__LINE__,#x,unsigned(board.now),board.out.substr(board.out.size()>600?board.out.size()-600:0).c_str());std::exit(1);}}while(0)
static void limits(){
  auto us=[](int pin){return int(uint64_t(board.duty[pin])*20000/((1u<<Config::PWM_BITS)-1)+1);};
  const int dp=Config::PAN_LIMIT*Config::PAN_US10_PER_DEG/10+2,dt=Config::TILT_LIMIT*Config::TILT_US10_PER_DEG/10+2;
  if(board.duty[Config::PAN])CHECK(abs(us(Config::PAN)-1500)<=dp);
  if(board.duty[Config::TILT])CHECK(abs(us(Config::TILT)-1500)<=dt);
}
static void run(uint32_t ms){const uint32_t t=board.now;while(board.now-t<ms){loop();limits();}}
template<class F> static bool until(F f,uint32_t ms){const uint32_t t=board.now;while(!f()){if(board.now-t>ms)return false;loop();limits();}return true;}
static void hold(uint32_t ms){board.touch=HIGH;run(ms);board.touch=LOW;}
static void tap(int n){for(int i=0;i<n;i++){hold(110);run(110);}run(380);}
static void type(const char* s){board.in+=s;board.in+='\n';loop();}
static bool said(const char* s){const bool k=board.out.find(s)!=std::string::npos;return k;}
static double hz(int label){return 350*pow(1.17,label);}     // her "kelime" ayri bir ton
static void speak(double f){nextIdle=millis()+20000;run(700);until([]{return !motion.noisy()&&!audio.playing();},4000);run(300);board.heard=f;board.heardFrom=board.now;board.heardTo=board.now+800;run(1800);}   // 1 sn kayit + cizim gecikmesi
static int eye(int x0,int x1){return board.screen.lit(x0,8,x1,48);}
static bool winking(){return eye(20,60)<230&&eye(70,110)>900;}
static bool quietNow(){return !board.duty[Config::PAN]&&!board.duty[Config::TILT];}

int main(int n,char** a){
  board.now=n>1?uint32_t(strtoul(a[1],nullptr,0)):0;seedValue+=board.now;
  // v0.6'dan kalan kayit: yeni yazilim onu silmemeli
  Profile oldProfile;oldProfile.bond=60;strcpy(oldProfile.name,"Eski");board.flash["mino1/profile"]=std::string(reinterpret_cast<char*>(&oldProfile),sizeof(oldProfile));
  setup();CHECK(said("MINO v0.9")&&profile.bond==60&&!strcmp(profile.name,"Eski")&&brain.valid()&&scene.id==Scene::HELLO);
  CHECK(brain.level==1&&brain.activeSeconds==0);
  // Explicit mature-stage fixture: retain older functional regression coverage.
  brain.activeSeconds=Learn::STAGE_SECONDS[4];brain.level=5;brainDirty=true;saveProfile();

  // Acilis: once kapali goz, sonra goz kirpma ve "Merhaba"
  const uint32_t t0=board.now;CHECK(until([]{return board.frames>=2;},500)&&eye(20,60)<200&&eye(70,110)<200);
  CHECK(until(winking,4000)&&board.now-t0>=2700&&board.loud>0);
  CHECK(until([]{return scene.id==Scene::NONE;},3000));run(1500);CHECK(audio.listening());
  // Dokunma kodlari ve menu
  tap(1);CHECK(profile.touches==1);run(3000);tap(3);CHECK(menu.open);tap(1);CHECK(menu.index()==1);run(8500);CHECK(!menu.open);
  // Menuden ders: ekran ister, "kelimeler" soylenir
  tap(3);tap(2);CHECK(lesson.active());int say=0;double other=5200;
  while(lesson.active()&&say<40){
    CHECK(until([]{return lesson.listening()||!lesson.active();},6000));if(!lesson.active())break;
    const int l=lesson.label();speak(l==KWS::UNKNOWN?(other+=260):hz(l));say++;
  }
  run(600);CHECK(said("Ders bitti: 6/6")&&Learn::known(proto)==3&&brain.level==5&&proto[0].count==5&&brain.lessons==1);
  CHECK(board.flash.count("mino1/p00")&&board.flash.count("mino1/p01")&&(board.flash.count("mino1/stateA")||board.flash.count("mino1/stateB")));
  CHECK(!lesson.active());{const int p=board.pulses;run(4500);CHECK(board.pulses==p);}   // dersten sonra bas kipirdamaz, dinler
  // Ogretilen kelime taninir
  board.out.clear();speak(hz(KWS::HELLO));CHECK(said("Eylem: merhaba"));run(4000);
  // Emin olamayinca sorar: dokunmak "evet", iki dokunus "hayir", susmak "ogrenme"
  brain.askOn=1;ask.resetTimer();double f=hz(KWS::HELLO);auto unsure=[&]{for(int i=0;i<60&&!ask.active();i++){ask.resetTimer();speak(f*=1.012);if(!ask.active()){run(3500);if(f>hz(KWS::HELLO)*1.6)f=hz(KWS::HELLO);}}return ask.active();};
  CHECK(unsure());int l=ask.label;int c=proto[l].count;run(800);tap(1);CHECK(said("Onaylandi")&&proto[l].count==c+1);run(4000);
  type("undo");CHECK(proto[l].count==c);undoLast();CHECK(proto[l].count==c);
  CHECK(unsure());l=ask.label;c=proto[l].count;const KWS::Prototype same=proto[l];run(800);tap(2);if(ask.active()){run(800);tap(2);}CHECK(!ask.active()&&proto[l].count==c&&!memcmp(&same,&proto[l],sizeof(same)));run(3000);
  CHECK(unsure());l=ask.label;const KWS::Prototype silent=proto[l];run(6500);CHECK(!ask.active()&&!memcmp(&silent,&proto[l],sizeof(silent)));run(1000);
  // Dans: once ses, sonra muzik ve hareket; ardindan oksamak "sevdim" sayilir
  const long loud=board.loud;const int pulses=board.pulses;type("dance halay");CHECK(danceWait==4);CHECK(until([]{return dance==4;},3000));run(2500);
  CHECK(board.pulses>pulses+50&&board.loud>loud+20000);CHECK(until([]{return dance<0;},14000)&&liking(board.now));tap(1);CHECK(brain.like[4]==62&&said("Bu dansi sevdin: halay"));
  type("dance disko");CHECK(until([]{return dance==2;},3000));run(1500);tap(1);CHECK(dance<0&&!board.tx&&brain.like[2]==46);run(2500);CHECK(quietNow());   // dokunma dansi durdurur
  type("dance");CHECK(danceWait>=0||dance>=0);tap(1);run(2500);type("dance yok");CHECK(said("Bilinmeyen komut")&&dance<0&&danceWait<0);
  // Yuz gosterisi
  type("face kizgin");run(600);CHECK(mood==ANGRY);type("face tour");run(1500*MOODS+4000);CHECK(tour<0);
  // Uzun dokunma: parmak kalkinca uyur; dokununca uyanir
  board.touch=HIGH;run(1500);CHECK(!sleeping);board.touch=LOW;run(300);CHECK(sleeping&&!off);phoneCommand("clock 235959",true);run(5000);
  CHECK(sleeping&&sleepClock.known()&&sleepClock.minute()==0&&board.screenOn&&quietNow());
  Oled clockFrame=board.screen;phoneCommand("clock 123456",false);run(300);
  CHECK(sleeping&&sleepClock.minute()==754&&board.screen.diff(clockFrame)>20);
  run(610000);CHECK(sleeping&&board.screenOn&&quietNow());
  tap(1);CHECK(!sleeping);run(3000);
  // Cok uzun dokunma: uyumadan vedaya gecer, el sallar, kapanir
  board.out.clear();board.touch=HIGH;CHECK(until([]{return scene.id==Scene::BYE;},4600)&&!sleeping&&said("Hosca kal"));
  run(1500);board.touch=LOW;int moved=0;Oled before=board.screen;for(int i=0;i<6;i++){run(240);moved+=board.screen.diff(before)>60;before=board.screen;}CHECK(moved>=5&&board.screen.lit(74,20,128,64)>300);
  CHECK(until([]{return off;},5000));run(1500);CHECK(!board.screenOn&&!board.rx&&!board.tx&&quietNow()&&said("Mino kapandi"));
  // Kapaliyken sessiz: ses, servo, ekran, ogrenme yok; telefon yalniz uyandirabilir
  {const long q=board.loud;const int p=board.pulses,fr=board.frames;const uint8_t food=pet.s.food;for(const char* s:{"dance","feed","faces","sad","g1","lesson"})phoneCommand(s,true);type("cmd kalp");type("teach dans");type("quiz");type("menu");type("face mutlu");run(700000);
   CHECK(off&&board.loud==q&&board.pulses==p&&board.frames==fr&&!board.rx&&pet.s.food==food&&!lesson.active()&&teaching<0);}
  phoneCommand("wake",true);CHECK(!off&&scene.id==Scene::HELLO&&board.screenOn);CHECK(until(winking,4000));run(4000);CHECK(audio.listening());
  // Vedadan vazgecme, komutla kapama ve acma
  type("off");CHECK(scene.id==Scene::BYE);run(1500);tap(1);CHECK(scene.id==Scene::NONE&&!off&&mood==LAUGH);run(3000);
  type("off");CHECK(until([]{return off;},7000));run(500);tap(1);CHECK(!off&&scene.id==Scene::HELLO);run(6000);
  // Yeniden baslatinca ogrenilenler durur
  {const uint8_t like=brain.like[4],k=proto[KWS::HELLO].count;saveProfile();brain=Learn::Brain();memset(proto,0,sizeof(proto));loadData();CHECK(brain.like[4]==like&&brain.level==5&&proto[KWS::HELLO].count==k);}
  // Ogretme sirasinda kapanis yarim kelimeyi saklar
  type("lesson kalp");CHECK(until([]{return lesson.listening();},4000));speak(hz(KWS::HEART));CHECK(proto[KWS::HEART].count==1);board.flash.erase("mino1/p09");type("off");CHECK(board.flash.count("mino1/p09"));CHECK(until([]{return off;},7000));type("on");run(6000);

  // Rastgele kullanim: 25 dakika boyunca her sey karisik; hicbir durumda takilma, sinir asimi veya cift I2S yok
  const char* const cmds[]={"dance","dance vals","dance serbest","face sersem","face tour","lesson","quiz","lesson dans","cancel","menu","undo","off","on","mute","unmute","teach unknown","stats","cmd uyu","cmd dur","cmd kalp","ask on","ask off","neck jog 5 10","help","face list","dance list","forget kalp"};
  const char* const phone[]={"feed","pet","game","g1","g2","sleep","wake","dance3","dance9","faces","off","stop","cancelteach","teachhey","quiz"};
  uint32_t r=99+board.now;auto dice=[&](uint32_t k){r=r*1664525u+1013904223u;return (r>>10)%k;};int offs=0,lessons=0,dances=0;
  for(int i=0;i<900;i++){
    switch(dice(6)){case 0:tap(1+int(dice(4)));break;case 1:hold(200+dice(5000));break;case 2:type(cmds[dice(sizeof(cmds)/sizeof(*cmds))]);break;case 3:phoneCommand(phone[dice(sizeof(phone)/sizeof(*phone))],dice(2));break;case 4:speak(hz(int(dice(16))));break;default:run(dice(3000));}
    offs+=off;lessons+=lesson.active();dances+=dance>=0;CHECK(brain.valid()&&!(board.rx&&board.tx));if(board.out.size()>200000){CHECK(!said("HATA"));board.out.clear();}
  }
  CHECK(!said("HATA")&&offs>10&&lessons>10&&dances>10);
  if(off)tap(1);
  type("cancel");type("unmute");type("cmd uyan");run(12000);CHECK(!off&&scene.id==Scene::NONE&&!lesson.active()&&dance<0&&audio.listening()&&board.screenOn);
  // Bildirilen mimik, yalniz fiziksel OLED'e yeni kare sunuldugunda degisir.
  Expr::Card probe;probe.word="MINO";probe.eyes=SADNESS;board.now+=Config::FRAME_MS;
  face.card(probe);CHECK(face.shownMood()==SADNESS);const int prevFrame=board.frames;
  probe.eyes=JOY;face.card(probe);CHECK(board.frames==prevFrame&&face.shownMood()==SADNESS);
  board.now+=Config::FRAME_MS;face.card(probe);CHECK(board.frames==prevFrame+1&&face.shownMood()==JOY);
  std::printf("GECTI butun program (baslangic %u ms): goz kirparak acilis, dokunmatik ders 6/6, soru, dans, veda ve kapanis; %d rastgele islem\n",n>1?unsigned(strtoul(a[1],nullptr,0)):0u,900);
}

// Yuz ifadeleri, kartlar, acilis ve veda cizimi. Gercek expr.h kodu, bellekteki 128x64 ekrana cizer.
#include "mocks/oled.h"
#include "../yazilim/MINO_C3/expr.h"
#include "../yazilim/MINO_C3/scene.h"
#include <cstdio>
#include <vector>
#define CHECK(x) do{if(!(x)){std::printf("HATA %s:%d  %s\n",__FILE__,__LINE__,#x);std::exit(1);}}while(0)
static Oled shot(Mood m,uint32_t at=1500){Expr::Animator f;Expr::Opts p;p.gaze=0;for(uint32_t t=60;t<=at;t+=60)f.step(t,m,p);Oled o;f.render(o,at,p);return o;}
static int left(const Oled& o){return o.lit(20,8,60,48);}
static int right(const Oled& o){return o.lit(70,8,110,48);}
int main(){
  // Virtual OLED must draw distinguishable bitmap letters, not identical placeholder boxes.
  {Oled a,b;a.drawChar(0,0,'M',1,1,1);b.drawChar(0,0,'I',1,1,1);CHECK(a.diff(b)>0&&a.lit(0,0,5,8)>0);}

  // Her ifade dolu, ekranda ve digerlerinden ayirt edilir.
  std::vector<Oled> all;int closest=9999;
  for(int m=0;m<MOODS;m++){all.push_back(shot(Mood(m)));CHECK(all[m].lit()>100&&all[m].lit()<4000);CHECK(Expr::find(Expr::LOOKS[m].name)==m);CHECK(Expr::textLen(Expr::LOOKS[m].title)>0);}
  for(int a=0;a<MOODS;a++)for(int b=a+1;b<MOODS;b++){const int d=all[a].diff(all[b]);if(d<closest)closest=d;CHECK(d>=18);}
  CHECK(Expr::find("yok")==-1&&MOODS==26);
  // Agzi olan ifadelerde agiz gercekten gorunur (alt kapak onu siliyordu).
  for(int m=0;m<MOODS;m++)if(Expr::LOOKS[m].mouth!=Expr::NO_MOUTH)CHECK(all[m].lit(54,48,75,64)>=10);
  // Uzun sure ve rastgele gecislerde kontrolsuz tasma yok; gozler hep geri gelir.
  Expr::Animator f;Expr::Opts p;uint32_t seed=5,t=4294900000u;Oled o;long worst=0;   // millis() tasmasindan gecer
  for(int k=0;k<4000;k++){
    seed=seed*1664525u+1013904223u;const Mood m=Mood((seed>>9)%MOODS);p.speaking=(seed>>20)&1;p.bond=int((seed>>12)%101);const int n=1+int((seed>>16)%12);
    for(int i=0;i<n;i++){t+=40+(seed>>i)%90;f.step(t,m,p);o.clearDisplay();o.outside=0;f.render(o,t,p);if(f.mood()!=COOL)worst=std::max(worst,o.outside);CHECK(o.lit()>15);}
  }
  CHECK(worst<60);                                           // gozluk bilerek ekranin ustunden iner; digerleri tasmaz
  for(int i=0;i<60;i++){t+=60;f.step(t,NEUTRAL,p);}CHECK(f.mood()==NEUTRAL);
  // Goz kirpma: sol goz cizgi, sag goz acik. Kirpistirma ikisini de kapatir.
  CHECK(left(all[WINK])<200&&right(all[WINK])>900&&left(all[NEUTRAL])>900);
  int blinks=0;Expr::Animator g;p=Expr::Opts();for(uint32_t k=60;k<20000;k+=30){g.step(k,NEUTRAL,p);o.clearDisplay();g.render(o,k,p);if(left(o)<200&&right(o)<200)blinks++;}
  CHECK(blinks>8&&blinks<120);
  // Acilis: kapali gozle baslar, acilir, goz kirpar, gulumser.
  Scene::Player s;s.begin(Scene::HELLO,1000);Expr::Animator a;int phase=0,cues=0;bool wink=false;
  for(uint32_t k=1000;!s.over(k);k+=60){
    const Scene::Key& q=s.key(k);Expr::Opts z;z.gaze=q.gaze;z.open=q.open;a.step(k,q.mood,z);o.clearDisplay();a.render(o,k,z);while(s.cue(k)!=Scene::NO_CUE)cues++;
    if(phase==0){CHECK(k>1000||(left(o)<200&&right(o)<200));if(left(o)>900&&right(o)>900)phase=1;}
    else if(phase==1&&k-1000>=Scene::WINK_AT&&left(o)<220&&right(o)>900){wink=true;phase=2;}
  }
  CHECK(wink&&cues==2&&a.mood()==JOY);
  // Veda: el gercekten iki yana gider, yuz uzgun kalir, sonunda ekran bosalir.
  auto centre=[&](uint32_t k){o.clearDisplay();o.outside=0;Expr::bye(o,k);long sx=0,n=0;for(int y=22;y<45;y++)for(int x=74;x<128;x++)if(o.px[y][x]){sx+=x;n++;}CHECK(n>150);CHECK(o.outside<140);return double(sx)/n;};
  double lo=999,hi=0;int turns=0,dir=0;double prev=centre(500);
  for(uint32_t k=540;k<4200;k+=40){const double c=centre(k);lo=std::min(lo,c);hi=std::max(hi,c);const int d=c>prev+.2?1:c<prev-.2?-1:dir;if(dir&&d!=dir)turns++;dir=d;prev=c;}
  CHECK(hi-lo>10&&turns>=8);
  o.clearDisplay();Expr::bye(o,2000);const int face1=o.lit(5,8,72,48);CHECK(face1>500);
  o.clearDisplay();Expr::bye(o,Expr::BYE_MS-1);CHECK(o.lit()<20);o.clearDisplay();Expr::bye(o,Expr::BYE_MS);CHECK(o.lit()==0);
  s.begin(Scene::BYE,0);cues=0;for(uint32_t k=0;!s.over(k);k+=300)while(s.cue(k)!=Scene::NO_CUE)cues++;CHECK(cues==2);   // seyrek karede bile ses isareti kacmaz
  // Turkce harfler: isaretli harf tek yer tutar ve temel harften farkli gorunur.
  CHECK(Expr::textLen("ÖĞRENDİM")==8&&Expr::textLen("ışçü")==4);
  const char* const pairs[][2]={{"Ş","S"},{"Ğ","G"},{"İ","I"},{"Ö","O"},{"Ü","U"},{"Ç","C"},{"ş","s"},{"ğ","g"},{"ö","o"},{"ü","u"},{"ç","c"},{"ı","i"}};
  for(auto& q:pairs){Oled x,y;Expr::text(x,20,20,q[0],2);Expr::text(y,20,20,q[1],2);CHECK(x.diff(y)>0);}
  Expr::text(o,0,0,"\xC5",1);                                 // yarim UTF-8 okumayi tasirmaz
  Expr::Card c;c.cap="BUNU MU DEDİN?";c.word="NASILSIN";c.foot="1:EVET 2:HAYIR";c.bar=127;o.clearDisplay();o.outside=0;Expr::card(o,c,500);CHECK(o.outside==0&&o.lit()>300);
  for(int n=1;n<=6;n++)for(int bar:{-1,0,100}){c.total=uint8_t(n);c.done=1;c.bar=int8_t(bar);o.clearDisplay();o.outside=0;Expr::card(o,c,500);CHECK(o.outside==0&&o.lit(14,44,115,51)>=12);}   // ders noktalari ve sure cubugu
  // Animasyonun gecen zamani kare sayisina bagli olmamali (30/60/80/120 ms ve millis tasmasi).
  for(uint32_t base:{100u,0xFFFFFF80u}){
    Oled reference;Expr::Opts start;start.gaze=0;start.open=100;
    for(uint32_t interval:{60u,30u,80u,120u}){
      Expr::Animator timed;timed.step(base,NEUTRAL,start);
      Expr::Opts target;target.gaze=9;target.open=0;
      for(uint32_t elapsed=interval;elapsed<=240;elapsed+=interval)timed.step(base+elapsed,NEUTRAL,target);
      Oled actual;timed.render(actual,base+240,target);
      if(interval==60)reference=actual;else CHECK(actual.diff(reference)==0);
    }
  }
  // Uzun Turkce yazi, baslik gozleri ve baglanti simgesinin alanini ezmez.
  c.cap="ÇOK UZUN TÜRKÇE BAŞLIK";c.word="ĞÜŞİÖÇ ĞÜŞİÖÇ ĞÜŞİÖÇ ĞÜŞİÖÇ";c.foot="UZUN TÜRKÇE AÇIKLAMA DEVAM EDER";c.total=0;c.bar=-1;
  o.clearDisplay();o.outside=0;Expr::card(o,c,500,true);
  CHECK(o.outside==0&&o.lit(114,53,128,64)==0&&o.lit(0,53,114,64)>10);
  Expr::linkIcon(o,500);CHECK(o.lit(114,53,128,64)>0);
  std::printf("GECTI yuz: %d ifade (en benzer ikisi %d piksel farkli), acilista goz kirpma, vedada el %.0f piksel sallaniyor (%d donus)\n",MOODS,closest,hi-lo,turns);
}

// Robottaki expr.h ve scene.h ile gercek kareleri uretir. yuz_gorsel.py kullanir.
// Kullanim: yuz_ciz SENARYO  -> stdout'a kare basina 1024 bayt (satir satir, soldan saga, en yuksek bit solda)
#include "../testler/mocks/oled.h"
#include "../yazilim/MINO_C3/expr.h"
#include "../yazilim/MINO_C3/scene.h"
#include "../yazilim/MINO_C3/dance.h"
#include <cstdio>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
static void put(const Oled& o){uint8_t b[1024]={};for(int y=0;y<64;y++)for(int x=0;x<128;x++)if(o.px[y][x])b[y*16+x/8]|=uint8_t(0x80>>(x%8));fwrite(b,1,sizeof(b),stdout);}
int main(int n,char** a){
#ifdef _WIN32
  _setmode(_fileno(stdout),_O_BINARY);
#endif
  const char* s=n>1?a[1]:"";Oled o;
  if(!strcmp(s,"ifadeler"))for(int m=0;m<MOODS;m++){Expr::Animator f;Expr::Opts p;p.gaze=0;for(uint32_t t=60;t<=1500;t+=60)f.step(t,Mood(m),p);o.clearDisplay();f.render(o,1500,p);put(o);}
  else if(!strcmp(s,"acilis")){Scene::Player p;p.begin(Scene::HELLO,0);Expr::Animator f;for(uint32_t t=0;t<Scene::OPENING_MS+500;t+=60){Expr::Opts q;const Scene::Key& k=p.key(t);q.gaze=k.gaze;q.open=k.open;q.speaking=t>2850&&t<4540;f.step(t,k.mood,q);o.clearDisplay();f.render(o,t,q);put(o);}}
  else if(!strcmp(s,"kapanis"))for(uint32_t t=0;t<Expr::BYE_MS+300;t+=60){o.clearDisplay();Expr::bye(o,t);put(o);}
  else if(!strncmp(s,"dans:",5)){const int id=Dance::find(s+5);if(id<0)return 1;Expr::Animator f;for(uint32_t t=0;t<4000;t+=60){Expr::Opts q;const Dance::Pose p=Dance::at(id,7,t);q.gaze=p.pan/2;f.step(t,p.mood,q);o.clearDisplay();f.render(o,t,q);put(o);}}
  else if(!strcmp(s,"kartlar")){
    Expr::Card c[6];
    c[0].cap="MENÜ";c[0].word="DERS";c[0].foot="1:SONRAKİ 2:SEÇ";c[0].bar=80;c[0].eyes=JOY;
    c[1].cap="BUNU SÖYLE";c[1].word="GÜLÜMSE";c[1].foot="1:GEÇ 2:GERİ AL";c[1].done=1;c[1].total=3;c[1].bar=70;
    c[2].cap="ÖĞRENDİM!";c[2].word="GÜLÜMSE";c[2].done=2;c[2].total=3;c[2].eyes=JOY;
    c[3].cap="BUNU MU DEDİN?";c[3].word="ŞAŞIR";c[3].foot="1:EVET 2:HAYIR";c[3].bar=60;
    c[4].cap="DERS BİTTİ";c[4].word="%83";c[4].foot="SEVİYE: ÇOCUK";c[4].eyes=JOY;
    c[5].cap="BIRAK: UYUR";c[5].word="KAPAT";c[5].foot="TUTMAYA DEVAM ET";c[5].bar=45;c[5].eyes=SADNESS;
    for(const Expr::Card& k:c){o.clearDisplay();Expr::card(o,k,1000);put(o);}
  }else return 1;
  return 0;
}

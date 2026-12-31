// Ders, sinav, "bunu mu dedin?", dans begenisi, seviye ve menu.
#include "../yazilim/MINO_C3/learn.h"
#include "../yazilim/MINO_C3/menu.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#define CHECK(x) do{if(!(x)){std::printf("HATA %s:%d  %s\n",__FILE__,__LINE__,#x);std::exit(1);}}while(0)
using namespace Learn;
using L=Lesson;
static KWS::Prototype p[KWS::CLASSES];static uint32_t seed=11;
static uint32_t rnd(){seed=seed*1664525u+1013904223u;return seed>>8;}
// Her kelimenin sabit bir izi var; noise yuzde olarak karisan rastgele kisim.
static void word(int l,int noise,int8_t* v){uint32_t s=uint32_t(l)*7919u+3;for(int i=0;i<KWS::DIM;i++){s=s*1664525u+1013904223u;const int a=int((s>>12)%61)-30,b=int(rnd()%61)-30;v[i]=int8_t((a*(100-noise)+b*noise)/100);}}
static void teach(int l,int n){int8_t v[KWS::DIM];for(int i=0;i<n;i++){word(l,25,v);KWS::learn(p[l],v);}}

static void lessons(){
  Brain b;L d;int8_t v[KWS::DIM];uint32_t now=1000;int save,saves=0;memset(p,0,sizeof(p));
  d.start(now,5,p,b);CHECK(d.active()&&!d.listening());
  std::set<int> taught;int quiz=0,samples=0;
  for(int guard=0;d.active()&&guard<4000;guard++){
    now+=50;d.tick(now,save);
    if(d.phase==L::SAY&&!taught.size())CHECK(d.label()==KWS::UNKNOWN&&d.need==L::WARMUP);     // once "komut olmayan" kelimeler
    if(d.listening()){const int l=d.label();quiz+=d.phase==L::QUIZ;taught.insert(l);word(l==KWS::UNKNOWN?100+samples:l,25,v);samples++;const L::Result r=d.sample(now,v,p,b,.72f,.055f);saves+=r.save;CHECK(!d.listening());}
  }
  CHECK(!d.active()&&p[KWS::UNKNOWN].count==5&&taught.size()==4&&known(p)==3);
  CHECK(p[KWS::HELLO].count>=3&&p[KWS::STOP].count>=3);                                      // en gerekli kelimeler ilk derste
  CHECK(quiz==L::QUIZ_MAX&&d.right==quiz&&d.score()==100&&b.accuracy()==100&&levelOf(p,b)==1);
  CHECK(saves==4);                                                                           // kelime basina tek flas yazimi (14 ornek)
  d.start(now,6,p,b);CHECK(L::needOf(KWS::HELLO,p,b)<L::needOf(KWS::HEART,p,b));             // sonraki ders yeni kelimelere gecer
  now+=2000;d.tick(now,save);CHECK(d.phase==L::SAY&&!taught.count(d.label()));
  // Farkli ses bir kez geri cevrilir, israr edilirse kabul edilir.
  const int l=d.label();word(l,20,v);d.sample(now,v,p,b,.72f,.055f);CHECK(d.got==1);now+=1000;d.tick(now,save);
  word(77,0,v);CHECK(d.sample(now,v,p,b,.72f,.055f).phase==L::AGAIN&&d.got==1&&p[l].count==1&&d.hint==L::DIFFERENT);now+=1400;d.tick(now,save);
  CHECK(d.sample(now,v,p,b,.72f,.055f).phase==L::GOOD&&p[l].count==2);
  // Yarida birakilan kelime kaydedilecek diye bildirilir; iki sessiz bekleyis dersi bitirir.
  CHECK(d.skip(now)==l&&d.phase==L::SAY&&d.label()!=l&&d.skip(now)==-1);
  now+=L::SAY_MS;CHECK(d.tick(now,save)&&d.phase==L::SAY);now+=L::SAY_MS;CHECK(d.tick(now,save)&&d.phase==L::REPORT);
  now+=4000;d.tick(now,save);CHECK(!d.active());
  // Tek kelime ve sinav kipi. Yanlis cevap sinirli agirlikla ogretilir ve gelecek derste one alinir.
  d.start(now,7,p,b,KWS::DANCE);now+=2000;d.tick(now,save);CHECK(d.label()==KWS::DANCE);d.abort();
  d.start(now,8,p,b,-1,true);now+=2000;d.tick(now,save);CHECK(d.phase==L::QUIZ);const int q=d.label();const KWS::Prototype before=p[q];
  word(99,0,v);CHECK(d.sample(now,v,p,b,.72f,.055f).phase==L::WRONG&&d.right==0&&b.ok[q]<b.all[q]);CHECK(KWS::cosine(before.v,p[q].v)>.9f);
  d.finish(now);CHECK(d.asked==1&&d.score()==0);d.abort();
  int8_t other=-1;for(int i=1;i<KWS::CLASSES;i++)if(i!=q&&p[i].count==p[q].count-1&&b.all[i])other=int8_t(i);if(other>0)CHECK(L::needOf(q,p,b)>L::needOf(other,p,b));
  KWS::Prototype none[KWS::CLASSES]={};d.start(now,9,none,b,-1,true);now+=2000;d.tick(now,save);CHECK(d.phase==L::SAY);   // bilinen kelime yoksa sinav derse doner
  std::printf("GECTI ders: ilk derste 4 baslik, %d ornek, %d flas yazimi, sinav 6/6; aykiri ses ve yarim kelime dogru isleniyor\n",samples,saves);
}
static void asking(){
  memset(p,0,sizeof(p));teach(KWS::UNKNOWN,5);teach(KWS::DANCE,5);teach(KWS::HEART,5);
  Ask a;int8_t v[KWS::DIM];KWS::Match m;int tries=0;uint32_t now=500000;
  do{word(KWS::DANCE,48+tries%6,v);m=KWS::predict(p,v,.72f,.055f,3);}while(!Ask::near(m)&&++tries<500);
  CHECK(Ask::near(m)&&m.label<0&&m.best==KWS::DANCE);
  word(KWS::DANCE,10,v);CHECK(!Ask::near(KWS::predict(p,v,.72f,.055f,3)));                  // emin olunca sormaz
  word(123,0,v);CHECK(!Ask::near(KWS::predict(p,v,.72f,.055f,3)));                          // alakasiz seste sormaz
  CHECK(a.begin(now,m,v)&&a.active()&&!a.ready(now+300)&&a.ready(now+800)&&!a.begin(now,m,v));
  CHECK(a.yes(now+900)==KWS::DANCE&&!a.active()&&!a.begin(now+2000,m,v)&&a.begin(now+50000,m,v));   // en sik 45 sn'de bir
  CHECK(!a.tick(now+55000)&&a.tick(now+56001)&&!a.active());                                 // cevap yoksa kapanir
  now+=200000;CHECK(a.begin(now,m,v)&&a.tick(now+6000));CHECK(!a.begin(now+300000,m,v)&&a.begin(now+700000,m,v));a.close(now+700000); // iki cevapsizdan sonra 10 dk susar
  KWS::Match two{-1,.70f,.03f,KWS::DANCE,KWS::HEART};now+=2000000;CHECK(a.begin(now,two,v)&&a.no(now+1000)&&a.label==KWS::HEART&&!a.no(now+2000)&&!a.active());
  int asked=0;for(int i=0;i<20;i++){now+=1000000;if(a.begin(now,m,v)){asked++;a.yes(now+1000);}}CHECK(asked<=Ask::PER_LABEL);  // etiket basina sinir
  Ask w;CHECK(w.begin(0x80000010u,m,v));w.close(0xFFFFFF00u);CHECK(!w.begin(0x100u,m,v)&&w.begin(60000,m,v));                  // aylarca acik kalinca da calisir
  // Bes yanlis onay bile prototipi bozmaz: yumusak ogrenme.
  KWS::Prototype q=p[KWS::HEART],hard=q;const KWS::Prototype before=q;
  int8_t x[KWS::DIM];word(200,0,x);                            // sorulabilecek en kotu ses: benzerligi 0,60 sinirinda baska bir kelime
  int k=0;float c=0;for(;k<=100;k++){for(int i=0;i<KWS::DIM;i++)v[i]=int8_t((before.v[i]*k+x[i]*(100-k))/100);c=KWS::cosine(before.v,v);if(c>=ASK_SCORE)break;}
  CHECK(c>=ASK_SCORE&&c<.65f);
  for(int i=0;i<Ask::PER_LABEL;i++){KWS::learn(q,v,SOFT);KWS::learn(hard,v);}
  const float soft=KWS::cosine(before.v,q.v),full=KWS::cosine(before.v,hard.v);CHECK(soft>full&&soft>.85f);
  std::printf("GECTI soru: yalniz sinira yakin seste sorar, susmak ogretmez; 5 yanlis onaydan sonra benzerlik %.2f (yumusak olmasa %.2f)\n",double(soft),double(full));
}
static void taste(){
  Brain b;CHECK(b.valid());int n[Dance::COUNT]={};int last=-1;
  for(int i=0;i<4;i++)b.feel(3,12);
  for(int i=0;i<8000;i++){const int d=b.pick(rnd(),last);CHECK(d!=last&&d>=0&&d<Dance::COUNT);n[d]++;last=d;}
  for(int i=0;i<Dance::COUNT;i++)CHECK(n[i]>300&&(i==3||n[3]>n[i]));
  CHECK(b.favourite()==3);  // sevilen one gecer, digerleri kaybolmaz
  for(int i=0;i<50;i++){b.feel(3,12);b.feel(1,-4);}CHECK(b.like[3]==100&&b.like[1]==10&&b.valid());b.feel(-1,5);b.feel(99,5);
  Brain bad;bad.like[2]=0;CHECK(!bad.valid());bad=Brain();bad.ok[1]=5;CHECK(!bad.valid());bad=Brain();bad.level=9;CHECK(!bad.valid());
  for(int i=0;i<200;i++)b.quiz(1,i%4!=0);
  CHECK(b.all[1]<=30&&b.ok[1]<=b.all[1]&&b.accuracy()>60&&b.accuracy()<90&&b.valid());
  memset(p,0,sizeof(p));Brain c;CHECK(levelOf(p,c)==1);for(int i=1;i<=7;i++)p[i].count=3;CHECK(levelOf(p,c)==1);for(int i=1;i<=12;i++)p[i].count=3;CHECK(levelOf(p,c)==1);for(int i=0;i<10;i++)c.quiz(2,true);CHECK(levelOf(p,c)==1);
  std::printf("GECTI dans zevki ve seviye: sevilen dans %d/8000 secildi, en az sevilen %d/8000\n",n[3],*std::min_element(n,n+Dance::COUNT));
}
static void menu(){
  Menu m;m.start(100);CHECK(m.open&&m.count()==Menu::ITEMS);std::set<std::string> seen;
  for(int i=0;i<Menu::ITEMS;i++){seen.insert(m.word(false));m.next(200);}CHECK(seen.size()==Menu::ITEMS&&m.index()==0);
  m.next(1);m.next(2);CHECK(m.select(3).item==Menu::NOTHING&&m.open&&m.count()==Dance::COUNT+2);m.next(4);Menu::Action a=m.select(5);CHECK(a.item==Menu::DANCES&&a.dance==1&&!m.open);
  m.start(0);m.next(0);m.next(0);m.select(0);for(int i=0;i<Dance::COUNT;i++)m.next(0);a=m.select(0);CHECK(a.item==Menu::DANCES&&a.dance==-1);
  m.start(0);m.next(0);m.next(0);m.select(0);for(int i=0;i<=Dance::COUNT;i++)m.next(0);CHECK(m.select(0).item==Menu::NOTHING&&m.open&&m.index()==Menu::DANCES);
  m.start(0);for(int i=0;i<Menu::SOUND;i++)m.next(0);CHECK(m.select(0).item==Menu::SOUND&&m.open);
  CHECK(!m.tick(7999)&&m.tick(8000)&&!m.open);
  std::printf("GECTI menu: %d baslik, %d dans secenegi, 8 sn'de kapanir\n",int(Menu::ITEMS),Dance::COUNT+1);
}
int main(){lessons();asking();taste();menu();}

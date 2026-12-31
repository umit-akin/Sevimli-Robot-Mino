// Canli yayin (live.h): sikistirma, olay halkasi, tikali hat, oturum saati. Donanimsiz.
#include "../yazilim/MINO_C3/live.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#define CHECK(x) do{if(!(x)){std::printf("HATA %s:%d  %s\n",__FILE__,__LINE__,#x);std::exit(1);}}while(0)
using namespace Live;
typedef std::vector<uint8_t> Bytes;
static uint32_t seed=5;static uint32_t rnd(uint32_t n){seed=seed*1664525u+1013904223u;return (seed>>9)%n;}
static bool unpack(const uint8_t* p,int n,uint8_t* out){int o=0;for(int i=0;i<n;){const int h=p[i++];if(h<128){if(i+h+1>n||o+h+1>SCREEN)return false;for(int k=0;k<=h;k++)out[o++]=p[i++];}else{if(i>=n||o+h-126>SCREEN)return false;for(int k=0;k<h-126;k++)out[o++]=p[i];i++;}}return o==SCREEN;}
struct Phone{std::vector<Bytes> got;int room=1000;bool operator()(const uint8_t* b,int n){if(room--<=0)return false;got.push_back(Bytes(b,b+n));return true;}};
static int count(const Phone& p,char t){int n=0;for(auto& b:p.got)n+=b[0]==t;return n;}
int main(){
  int longest=0;uint8_t s[SCREEN],d[PACKED+64],u[SCREEN];
  for(int k=0;k<4000;k++){                                    // rastgele, tekrarli, en kotu desenler
    const int kind=k%5;for(int i=0;i<SCREEN;i++)s[i]=uint8_t(kind==0?rnd(256):kind==1?rnd(2)*255:kind==2?(i/(1+k%7))&1?170:rnd(3):kind==3?i%3?7:rnd(256):i%(2+k%9)<2?1:i);
    const int n=pack(s,SCREEN,d);CHECK(n<=PACKED);if(n>longest)longest=n;CHECK(unpack(d,n,u)&&!memcmp(s,u,SCREEN));
  }
  // Goruntu parcalari birlesince ayni; tikali hatta sira bozulmaz, tur basina en cok BURST paket
  for(int packet:{20,23,61,120,500}){
    Sender a;Phone p;uint32_t now=0xFFFFFF00u;for(int i=0;i<SCREEN;i++)s[i]=uint8_t(rnd(3)?0:rnd(256));a.capture(now,s);a.event(E_HEARD,1,90);
    {Phone q;a.pump(now,packet,[&](const uint8_t* b,int n){return q(b,n);});for(auto& b:q.got)CHECK(b[0]);}   // bilgi hazir degilken bos paket gitmez
    const uint8_t words[16]={1,2,3};a.setInfo(words,2,1,7,80);a.replay(0);a.again();
    for(int i=0;i<900;i++,now+=7){const size_t before=p.got.size();p.room=int(rnd(7))-2;a.pump(now,packet,[&](const uint8_t* b,int n){return p(b,n);});CHECK(p.got.size()-before<=size_t(BURST));}
    Bytes all;int next=0;for(auto& b:p.got){CHECK(int(b.size())<=(packet<20?20:packet>120?120:packet));if(b[0]!='P')continue;CHECK(b[2]==next);next++;all.insert(all.end(),b.begin()+HEAD,b.end());if(b[2]+1==b[3])break;}
    CHECK(unpack(all.data(),int(all.size()),u)&&!memcmp(s,u,SCREEN)&&count(p,'E')==1&&count(p,'I')>=1&&count(p,'S')>=5);
  }
  // Iki tasiyici bagimsiz: BLE eski donuk kareyi aktarirken Wi-Fi yeni kareyi alir.
  // Eski firmware yeni yakalamayi engelliyor, poll() ise BLE aktarimini iptal ediyordu.
  {
    Sender a;Phone ble,wifi;uint8_t first[SCREEN],latest[SCREEN];
    for(int i=0;i<SCREEN;i++){first[i]=uint8_t(i);latest[i]=uint8_t(i^0xA5);}
    a.capture(0,first);const uint8_t oldId=a.pictureId();
    a.pump(0,20,[&](const uint8_t* b,int n){return ble(b,n);});
    CHECK(count(ble,'P')>0);
    a.capture(100,latest);const uint8_t newId=a.pictureId();CHECK(oldId!=newId);
    a.poll(-1,0,[&](const uint8_t* b,int n){return wifi(b,n);});
    CHECK(count(wifi,'P')==1);
    for(const auto& b:wifi.got){
      if(b[0]=='S')CHECK(b[16]==newId);
      if(b[0]=='P')CHECK(b[1]==newId&&b[2]==0&&b[3]==1&&unpack(b.data()+HEAD,int(b.size())-HEAD,u)&&!memcmp(u,latest,SCREEN));
    }
    for(uint32_t now=110;now<1000;now+=10)a.pump(now,20,[&](const uint8_t* b,int n){return ble(b,n);});
    Bytes all;int completed=0,next=0;
    for(const auto& b:ble.got)if(b[0]=='P'){
      CHECK(b[2]==next&&b[1]==(completed==0?oldId:newId));
      all.insert(all.end(),b.begin()+HEAD,b.end());next++;
      if(b[2]+1==b[3]){
        CHECK(unpack(all.data(),int(all.size()),u)&&check(u,SCREEN)==b[4]&&!memcmp(u,completed==0?first:latest,SCREEN));
        completed++;next=0;all.clear();
      }
    }
    CHECK(completed==2&&all.empty());
  }
  // MTU ortada degisirse ayni kare yeni parca sayisiyla bastan baslar; tekrar istenebilir.
  {
    Sender a;Phone p;for(int i=0;i<SCREEN;i++)s[i]=uint8_t(i);
    a.capture(1,s);const uint8_t id=a.pictureId();
    a.pump(1,20,[&](const uint8_t* b,int n){return p(b,n);});CHECK(count(p,'P')>0);p.got.clear();
    for(uint32_t now=20;now<400;now+=20)a.pump(now,120,[&](const uint8_t* b,int n){return p(b,n);});
    Bytes all;int next=0,parts=0;
    for(const auto& b:p.got)if(b[0]=='P'){if(next==0)parts=b[3];CHECK(b[1]==id&&b[2]==next&&b[3]==parts&&b.size()<=120);all.insert(all.end(),b.begin()+HEAD,b.end());next++;}
    CHECK(next==parts&&unpack(all.data(),int(all.size()),u)&&!memcmp(u,s,SCREEN));
    a.again();p.got.clear();a.pump(500,61,[&](const uint8_t* b,int n){return p(b,n);});
    for(const auto& b:p.got)if(b[0]=='P'){CHECK(b[1]==id&&b[2]==0);break;}
    CHECK(count(p,'P')>0);
  }
  // Olay halkasi: numara sirali, en eski 16'dan onceki dusurulur, istenen yerden yinelenir
  {Sender a;Phone p;for(int i=0;i<300;i++){a.event(E_ACTION,i%12,i&255);}CHECK(a.eventSeq()==(300&255));
   for(int i=0;i<20;i++)a.pump(1000+i,120,[&](const uint8_t* b,int n){return p(b,n);});
   std::vector<int> seq;
   for(auto& b:p.got)if(b[0]=='E'){CHECK(check(b.data(),6)==b[6]);seq.push_back(b[1]);}
   CHECK(seq.size()==RING);for(size_t i=1;i<seq.size();i++)CHECK(((seq[i]-seq[i-1])&255)==1);CHECK(seq.back()==(300&255));
   p.got.clear();a.replay(uint8_t(300-3));for(int i=0;i<5;i++)a.pump(2000+i,120,[&](const uint8_t* b,int n){return p(b,n);});CHECK(count(p,'E')==3);
   p.got.clear();a.replay(uint8_t(300-200));for(int i=0;i<9;i++)a.pump(3000+i,120,[&](const uint8_t* b,int n){return p(b,n);});CHECK(count(p,'E')==RING);}   // cok geride kalan yalniz son 16'yi alir
  // Yeni acilmis robot: hic olusmamis olaylar yinelenmez
  {Sender a;Phone p;a.event(E_ON);a.replay(250);for(int i=0;i<9;i++)a.pump(10+i,120,[&](const uint8_t* b,int n){return p(b,n);});CHECK(count(p,'E')==1);}
  // Degisim yokken saniyede bir nabiz, degisince en gec 100 ms
  {Sender a;Phone p;State st;const uint8_t none[16]={};a.setInfo(none,1,0,0,0);a.set(st);for(uint32_t t=0;t<10000;t+=10)a.pump(t,120,[&](const uint8_t* b,int n){return p(b,n);});CHECK(count(p,'S')>=10&&count(p,'S')<=11&&count(p,'I')==2);
   p.got.clear();for(uint32_t t=10000;t<11000;t+=10){st.pan=int8_t(t/50);a.set(st);a.pump(t,120,[&](const uint8_t* b,int n){return p(b,n);});}CHECK(count(p,'S')>=9&&count(p,'S')<=11);}
  // Wi-Fi yoklamasi: eksik olaylar ve goruntu tek yanitta; ikincide yalniz durum
  {Sender a;Phone p;a.event(E_ON);a.resync();a.event(E_LINK);a.capture(5,s);a.poll(-1,0,[&](const uint8_t* b,int n){return p(b,n);});CHECK(count(p,'E')==1&&count(p,'P')==1&&count(p,'S')==1);
   p.got.clear();a.poll(a.eventSeq(),a.pictureId(),[&](const uint8_t* b,int n){return p(b,n);});CHECK(count(p,'E')==0&&count(p,'P')==0&&count(p,'S')==1);}
  // Oturum: yoklama kesilirse 9 sn, hat koparsa 4 sn; donen telefon robotu uyutmaz; saat tasmasi etkilemez
  for(uint32_t t0:{0u,0x7FFFF000u,0xFFFFF000u}){Link l;CHECK(l.tick(t0)==Link::SAME&&l.close()==Link::SAME);CHECK(l.open(t0)==Link::JOINED&&l.open(t0+5)==Link::SAME);
    l.seen(t0+2500);CHECK(l.tick(t0+11499)==Link::SAME&&l.on());CHECK(l.tick(t0+11500)==Link::LOST&&!l.on());
    CHECK(l.open(t0+20000)==Link::JOINED);l.dropped(t0+20100);CHECK(l.fading());l.seen(t0+21000);CHECK(l.open(t0+23000)==Link::SAME&&!l.fading());l.dropped(t0+24000);CHECK(l.tick(t0+27999)==Link::SAME&&l.tick(t0+28000)==Link::LOST);
    CHECK(l.open(t0+30000)==Link::JOINED&&l.close()==Link::LEFT&&l.tick(t0+90000)==Link::SAME);}
  std::printf("GECTI canli yayin: 4000 goruntu sikistirma (en uzun %d bayt), 5 paket boyu, eszamanli BLE/Wi-Fi ve MTU gecisi, olay halkasi, oturum saati\n",longest);
}

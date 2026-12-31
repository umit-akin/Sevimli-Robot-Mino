#pragma once
// Canli yayin: robotun durumu, olaylari ve EKRANININ KENDISI uygulamaya tasinir; uygulama yuzu yeniden cizmez.
// BLE ve Wi-Fi ayni paketleri kullanir. Arduino'ya bagli degil. Cozen taraf: android/app/src/main/assets/mino.js
#include <stdint.h>
#include <string.h>
namespace Live {
constexpr int STATE_LEN=20,EVENT_LEN=7,INFO_LEN=20,SCREEN=1024,RING=16,MIN_PACKET=20,MAX_PACKET=120,HEAD=5,BURST=4;
constexpr uint32_t STATE_MS=100,BEAT_MS=1000,PIC_MS=100,INFO_MS=5000;
enum Flag:uint8_t{F_SLEEP=1,F_OFF=2,F_SPEAK=4,F_HEAR=8,F_MUTE=16,F_STANDBY=32,F_NECK=64,F_LINK=128};
enum Activity:uint8_t{A_FREE,A_HELLO,A_BYE,A_DANCE,A_LESSON,A_ASK,A_MENU,A_TOUR,A_TEACH,A_WEATHER};
enum Type:uint8_t{E_NONE,E_HEARD,E_UNSURE,E_UNKNOWN,E_QUIET,E_LOUD,E_SAY,E_ACTION,E_TOUCH,E_LEARNED,E_REPEAT,E_QUIZ,E_LESSON,E_DANCE,E_LIKED,E_ANSWER,E_LINK,E_UNLINK,E_SLEEP,E_WAKE,E_OFF,E_ON,E_GROWTH};
struct State{
  uint8_t mood=0;int8_t pan=0,tilt=0;                        // yarim derece; basin o anki GERCEK konumu
  uint8_t flags=0,activity=0,detail=0,label=0,food=0,bond=0,energy=0,game=0,level=1,growth=0;uint16_t wins=0;
};
inline uint8_t check(const uint8_t* b,int n){uint8_t c=0x5A;for(int i=0;i<n;i++)c=uint8_t((c<<1|c>>7)^b[i]);return c;}
// PackBits: 0..127 = n+1 bayt aynen, 128..255 = sonraki baytin (n-126) tekrari. En kotu durumda 1032 bayt.
constexpr int PACKED=SCREEN+SCREEN/128+8;
inline int pack(const uint8_t* s,int n,uint8_t* d){
  int o=0;
  for(int i=0;i<n;){
    int r=1;while(i+r<n&&r<129&&s[i+r]==s[i])r++;
    if(r>=2){d[o++]=uint8_t(126+r);d[o++]=s[i];i+=r;continue;}
    const int at=o++;int k=0;
    while(i<n&&k<128&&!(i+2<n&&s[i]==s[i+1]&&s[i]==s[i+2])){d[o++]=s[i++];k++;}
    d[at]=uint8_t(k-1);
  }
  return o;
}
class Sender {
  uint8_t ring[RING][EVENT_LEN]={},head=0,sent=0;
  uint8_t last[STATE_LEN]={},seq=0;uint32_t stateAt=0;bool stateDue=true;
  uint8_t info[INFO_LEN]={};bool infoDue=true;uint32_t infoAt=0;
  // En yeni OLED karesi ile BLE'nin devam eden karesi birbirinden bagimsiz.
  // Wi-Fi yoklamasi BLE parcalarini iptal etmez; yavas BLE hattinda arada kalan kareler kuyruga girmez.
  uint8_t screen[SCREEN]={},packed[PACKED]={},txPacked[PACKED]={};
  uint8_t picId=0,picDone=0,picCheck=0,txId=0,txCheck=0,part=0,parts=0;
  int packedLen=0,txLen=0,offset=-1,txRoom=0;
  uint32_t picAt=0,generation=0,txGeneration=0,doneGeneration=0;
  bool any=false,retryPicture=false;
  void startPicture(int room){
    txGeneration=generation;txId=picId;txCheck=picCheck;txLen=packedLen;
    memcpy(txPacked,packed,packedLen);offset=0;part=0;txRoom=room;
    parts=uint8_t((txLen+room-1)/room);retryPicture=false;
  }
  State now_;                                                  // son bildirilen hal
  void build(uint8_t* b,uint8_t picture)const{
    const State& s=now_;b[0]='S';b[1]=seq;b[2]=s.mood;b[3]=uint8_t(s.pan);b[4]=uint8_t(s.tilt);b[5]=s.flags;b[6]=s.activity;b[7]=s.detail;b[8]=s.label;
    b[9]=s.food;b[10]=s.bond;b[11]=s.energy;b[12]=s.game;b[13]=uint8_t(s.wins);b[14]=uint8_t(s.wins>>8);b[15]=s.level;b[16]=picture;b[17]=head;b[18]=s.growth;b[19]=check(b,19);
  }
  static uint8_t behind(uint8_t from,uint8_t to){return uint8_t(to-from);}
 public:
  uint8_t eventSeq()const{return head;}
  uint8_t pictureId()const{return picId;}
  const uint8_t* picture()const{return screen;}
  const uint8_t* infoBytes()const{return info;}
  void event(Type t,int label=0,int a=0,int b=0){
    head++;uint8_t* e=ring[head%RING];e[0]='E';e[1]=head;e[2]=t;e[3]=uint8_t(label);e[4]=uint8_t(a);e[5]=uint8_t(b);e[6]=check(e,6);
    if(behind(sent,head)>RING)sent=uint8_t(head-RING);
  }
  void set(const State& s){now_=s;}
  const State& now()const{return now_;}
  void setInfo(const uint8_t* counts,int level,int favourite,int lessons,int accuracy){
    uint8_t b[INFO_LEN];b[0]='I';memcpy(b+1,counts,16);b[17]=uint8_t(level|favourite<<4);b[18]=uint8_t(lessons>255?255:lessons);b[19]=uint8_t(accuracy);
    if(memcmp(b,info,INFO_LEN)){memcpy(info,b,INFO_LEN);infoDue=true;}
  }
  // En yeni ekrani en cok 10 Hz al. BLE once basladigi kareyi tamamlar,
  // sonra dogrudan en yeni kareye gecer; Wi-Fi her zaman en yeni tam kareyi gorur.
  void capture(uint32_t now,const uint8_t* buf){
    if(any&&(now-picAt<PIC_MS||!memcmp(screen,buf,SCREEN)))return;
    any=true;picAt=now;memcpy(screen,buf,SCREEN);packedLen=pack(screen,SCREEN,packed);picCheck=check(screen,SCREEN);
    picId++;if(!picId)picId=1;generation++;
  }
  void resync(){sent=head;stateDue=infoDue=true;again();}              // yeni oturum: eski olaylar degil, su anki hal
  void again(){if(any){offset=-1;retryPicture=true;}}                  // bir sonraki turda en yeni kareyi bastan yolla
  void replay(uint8_t after){const uint8_t n=behind(after,head);sent=n<=RING?after:uint8_t(head-RING);}     // uygulama "bunu almadim" dedi
  // BLE: send(veri, uzunluk) false donerse tampon dolu demektir; kalan sonraki turda gider. Sira hic bozulmaz.
  // Tur basina en cok BURST paket: radyonun ortak bellegi bitmesin, gelen komutlara da yer kalsin.
  template<class F> void pump(uint32_t now,int packet,F raw){
    int burst=BURST;auto send=[&](const uint8_t* p,int n){return burst-->0&&raw(p,n);};
    packet=packet<MIN_PACKET?MIN_PACKET:packet>MAX_PACKET?MAX_PACKET:packet;
    while(sent!=head){const uint8_t* e=ring[uint8_t(sent+1)%RING];if(e[0]&&e[1]==uint8_t(sent+1)&&!send(e,EVENT_LEN))return;sent++;}
    uint8_t b[MAX_PACKET];build(b,picDone);
    const bool changed=memcmp(b+2,last+2,STATE_LEN-3)!=0;
    if(stateDue||now-stateAt>=BEAT_MS||(changed&&now-stateAt>=STATE_MS)){
      b[1]=uint8_t(seq+1);b[19]=check(b,19);if(!send(b,STATE_LEN))return;
      seq++;memcpy(last,b,STATE_LEN);stateAt=now;stateDue=false;
    }
    if(info[0]&&(infoDue||now-infoAt>=INFO_MS)){if(!send(info,INFO_LEN))return;infoDue=false;infoAt=now;}   // yinelenir: kaybolursa telefon istemeden gelsin
    if(!any)return;
    const int room=packet-HEAD;
    if(offset<0&&(retryPicture||doneGeneration!=generation))startPicture(room);
    if(offset<0)return;
    // MTU degisirse onceki parca sayisi artik gecerli degil. Ayni donuk kareyi
    // yeni parca boyuyla bastan gonder, yoksa alici eksik/fazla parca bekler.
    if(room!=txRoom){offset=0;part=0;txRoom=room;parts=uint8_t((txLen+room-1)/room);}
    while(offset<txLen){
      const int n=txLen-offset<room?txLen-offset:room;b[0]='P';b[1]=txId;b[2]=part;b[3]=parts;b[4]=txCheck;memcpy(b+HEAD,txPacked+offset,n);
      if(!send(b,HEAD+n))return;
      offset+=n;part++;
    }
    offset=-1;picDone=txId;doneGeneration=txGeneration;
  }
  // Wi-Fi: telefon sorar, eksigi ne ise hepsi tek yanitta gider.
  // haveEvent -1: telefon daha hic olay almadi; yalniz bu oturumun olaylari gider.
  template<class F> void poll(int haveEvent,uint8_t havePic,F send){
    uint8_t n=behind(haveEvent<0?sent:uint8_t(haveEvent),head);if(n>RING)n=RING;
    for(uint8_t i=uint8_t(head-n);i!=head;i++){const uint8_t* e=ring[uint8_t(i+1)%RING];if(e[0]&&e[1]==uint8_t(i+1))send(e,EVENT_LEN);}
    // Wi-Fi yanitinda bildirilen kimlik bu yanitta sunulan guncel kareye aittir.
    // BLE'nin picDone/offset/parts degerleri degistirilmez.
    uint8_t b[HEAD+PACKED];seq++;build(b,any?picId:0);send(b,STATE_LEN);if(info[0])send(info,INFO_LEN);
    if(any&&havePic!=picId){b[0]='P';b[1]=picId;b[2]=0;b[3]=1;b[4]=picCheck;memcpy(b+HEAD,packed,packedLen);send(b,HEAD+packedLen);}
  }
};
// Uygulama oturumu: bagli mi, ayrildi mi, yoksa sinyal mi kesildi?
class Link {
  uint32_t seenAt=0;bool on_=false,fading_=false;
 public:
  static constexpr uint32_t QUIET_MS=9000,DROP_MS=4000;       // yoklama 2,5 sn'de bir; kopunca donmesi icin 4 sn
  enum Change:uint8_t{SAME,JOINED,LEFT,LOST};
  bool on()const{return on_;}
  bool fading()const{return on_&&fading_;}                     // baglanti koptu, donmesi bekleniyor
  Change open(uint32_t now){seenAt=now;fading_=false;if(on_)return SAME;on_=true;return JOINED;}
  void seen(uint32_t now){if(on_&&!fading_)seenAt=now;}
  void dropped(uint32_t now){if(on_&&!fading_){fading_=true;seenAt=now;}}
  Change close(){if(!on_)return SAME;on_=fading_=false;return LEFT;}
  Change tick(uint32_t now){if(on_&&now-seenAt>=(fading_?DROP_MS:QUIET_MS)){on_=fading_=false;return LOST;}return SAME;}
};
}

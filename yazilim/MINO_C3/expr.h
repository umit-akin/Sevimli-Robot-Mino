#pragma once
// Yuz ifadeleri: tablo, yumusak gecisler, kart ekranlari ve veda cizimi.
// Arduino'ya bagli degil; G, Adafruit_GFX cizim islevlerini tasiyan herhangi bir ekrandir. Bilgisayarda test edilir.
#include <stdint.h>
#include <string.h>
#include <math.h>

// Ilk 11 ifade v0.6 ile ayni sirada. Yenileri sona eklenir.
enum Mood:uint8_t{NEUTRAL,JOY,WINK,SADNESS,AMAZED,SLEEPY,LOVE,CURIOUS,PLAYFUL,LISTEN,SHY,
  ANGRY,CRY,LAUGH,DIZZY,COOL,STARRY,THINK,CONFUSED,PROUD,YAWN,MUSIC,BORED,SCARED,HUNGRY,OUCH,MOODS};

namespace Expr {
constexpr int W=128,H=64,EYE_L=39,EYE_R=89,EYE_Y=29;
constexpr uint16_t ON=1,OFF=0;
enum Shape:uint8_t{BOX,SMILE_ARC,SLEEP_ARC,HEARTS,STARS,SPIRALS,CROSSES,SHADES};
enum Mouth:uint8_t{NO_MOUTH,SMILE,FROWN,OPEN,SMALL_O,BIG_O,WAVY,TONGUE,SMIRK,FLAT};
enum Extra:uint8_t{NO_EXTRA,ZZZ,TEARS,BLUSH,ANGER,DOTS,QUESTION,SPARKLE,NOTES,SWEAT,DROOL,BARS};
// Goz: genislik, yukseklik, kose, dikey kayma, ust kapak (ic, dis kenar), alt kapak. Hepsi piksel.
struct Eye{int8_t w,h,r,y,in,out,low;};
struct Look{const char* name;const char* title;Shape shape;Eye l,r;Mouth mouth;Extra extra;};
constexpr Eye STD{32,33,10,0,0,0,0};
constexpr Look LOOKS[MOODS]={
  {"notr","NÖTR",BOX,      STD,STD,NO_MOUTH,NO_EXTRA},
  {"mutlu","MUTLU",SMILE_ARC,STD,STD,SMILE,NO_EXTRA},
  {"gozkirp","GÖZ KIRPAR",BOX,      {32,5,2,2,0,0,0},{32,34,10,0,0,0,0},SMIRK,SPARKLE},
  {"uzgun","ÜZGÜN",BOX,      {32,29,10,3,0,14,0},{32,29,10,3,0,14,0},FROWN,NO_EXTRA},
  {"saskin","ŞAŞKIN",BOX,      {38,38,12,-3,0,0,0},{38,38,12,-3,0,0,0},SMALL_O,NO_EXTRA},
  {"uykulu","UYKULU",SLEEP_ARC,STD,STD,NO_MOUTH,ZZZ},
  {"asik","AŞIK",HEARTS,   STD,STD,SMILE,NO_EXTRA},
  {"merakli","MERAKLI",BOX,      {32,23,9,1,0,0,0},{34,38,11,-2,0,0,0},NO_MOUTH,NO_EXTRA},
  {"oyuncu","OYUNCU",SMILE_ARC,STD,STD,TONGUE,NO_EXTRA},
  {"dinler","DİNLER",BOX,      {32,34,10,-1,0,0,0},{32,34,10,-1,0,0,0},NO_MOUTH,BARS},
  {"utangac","UTANGAÇ",BOX,      {28,18,8,1,0,0,0},{28,18,8,1,0,0,0},SMILE,BLUSH},
  {"kizgin","KIZGIN",BOX,      {32,29,9,2,15,0,0},{32,29,9,2,15,0,0},FROWN,ANGER},
  {"aglar","AĞLAR",BOX,      {32,26,10,1,0,13,0},{32,26,10,1,0,13,0},WAVY,TEARS},
  {"kahkaha","KAHKAHA",SMILE_ARC,STD,STD,OPEN,NO_EXTRA},
  {"sersem","SERSEM",SPIRALS,  STD,STD,WAVY,NO_EXTRA},
  {"havali","HAVALI",SHADES,   STD,STD,SMIRK,NO_EXTRA},
  {"yildiz","HAYRAN",STARS,    STD,STD,OPEN,NO_EXTRA},
  {"dusunur","DÜŞÜNÜR",BOX,      {30,24,9,-6,0,0,0},{30,28,9,-7,0,0,0},FLAT,DOTS},
  {"karisik","KAFASI KARIŞIK",BOX,      {30,20,8,3,0,0,0},{34,38,11,-3,0,0,0},WAVY,QUESTION},
  {"gururlu","GURURLU",BOX,      {32,28,10,-1,0,0,12},{32,28,10,-1,0,0,12},SMILE,SPARKLE},
  {"esner","ESNER",BOX,      {32,6,3,-4,0,0,0},{32,6,3,-4,0,0,0},BIG_O,NO_EXTRA},
  {"muzik","MÜZİK",BOX,      {32,30,10,0,0,0,14},{32,30,10,0,0,0,14},SMILE,NOTES},
  {"sikilmis","SIKILMIŞ",BOX,      {32,30,9,2,15,15,0},{32,30,9,2,15,15,0},FLAT,NO_EXTRA},
  {"korkmus","KORKMUŞ",BOX,      {24,34,11,-1,0,0,0},{24,34,11,-1,0,0,0},WAVY,SWEAT},
  {"ac","ACIKMIŞ",BOX,      {30,30,10,0,0,8,0},{30,30,10,0,0,8,0},TONGUE,DROOL},
  {"eyvah","EYVAH",CROSSES,  STD,STD,WAVY,NO_EXTRA},
};
inline int find(const char* s){for(int i=0;i<MOODS;i++)if(!strcmp(s,LOOKS[i].name))return i;return -1;}

// --- Yazi: Adafruit'in yerlesik yazi tipinde Turkce harf yok; isaretler elle eklenir. ---
struct Glyph{char base;uint8_t mark;};                       // isaret: 1 iki nokta, 2 yumusak g, 3 tek nokta, 4 cengel, 5 noktasiz i
inline Glyph decode(const char*& s){
  const uint8_t a=uint8_t(*s++);if(a<0x80||!*s)return {char(a<0x80?a:'?'),0};
  const uint8_t b=uint8_t(*s++);
  switch((a<<8)|b){
    case 0xC387:return {'C',4};case 0xC3A7:return {'c',4};case 0xC396:return {'O',1};case 0xC3B6:return {'o',1};
    case 0xC39C:return {'U',1};case 0xC3BC:return {'u',1};case 0xC49E:return {'G',2};case 0xC49F:return {'g',2};
    case 0xC4B0:return {'I',3};case 0xC4B1:return {'i',5};case 0xC59E:return {'S',4};case 0xC59F:return {'s',4};
  }
  return {'?',0};
}
inline int textLen(const char* s){int n=0;while(*s){decode(s);n++;}return n;}
template<class G> void text(G& g,int x,int y,const char* s,int k,int limit=-1){
  for(;*s&&limit!=0;x+=6*k){
    if(limit>0)limit--;
    const Glyph c=decode(s);const bool low=c.base>='a'&&c.base<='z';
    g.drawChar(x,y,uint8_t(c.base),ON,ON,k);
    const int top=low?y:y-2*k;                                // kucuk harfin ustu bos, buyuk harfinki degil
    if(c.mark==1){g.fillRect(x+k,top,k,k,ON);g.fillRect(x+3*k,top,k,k,ON);}
    else if(c.mark==2){g.fillRect(x+k,top-(low?0:k),k,k,ON);g.fillRect(x+3*k,top-(low?0:k),k,k,ON);g.fillRect(x+2*k,top+(low?k:0),k,k,ON);}
    else if(c.mark==3)g.fillRect(x+2*k,top,k,k,ON);
    else if(c.mark==4){g.fillRect(x+2*k,y+7*k,k,k,ON);g.fillRect(x+k,y+8*k,k,k,ON);}
    else if(c.mark==5)g.fillRect(x,y,5*k,k+k/2,OFF);
  }
}
template<class G> void centered(G& g,int cx,int y,const char* s,int k){text(g,cx-(textLen(s)*6*k-k)/2,y,s,k);}
// Turkce UTF-8 harfini ortadan bolmeden ayrilan piksel bolgesine sigdir.
template<class G> void fitCentered(G& g,int x,int width,int y,const char* s,int k){
  const int n=textLen(s),maxChars=(width+k)/(6*k),shown=n<maxChars?n:maxChars;
  if(shown<=0)return;
  const int left=x+(width-(shown*6*k-k))/2;
  if(n<=maxChars)text(g,left,y,s,k);
  else {const int dots=shown<3?shown:3,keep=shown-dots;text(g,left,y,s,k,keep);text(g,left+keep*6*k,y,"...",k,dots);}
}

// --- Kucuk sekiller ---
template<class G> void thick(G& g,float x0,float y0,float x1,float y1,int r){
  const int n=int((fabsf(x1-x0)+fabsf(y1-y0))/(r>1?r:1))+1;
  for(int i=0;i<=n;i++)g.fillCircle(int(lroundf(x0+(x1-x0)*i/n)),int(lroundf(y0+(y1-y0)*i/n)),r,ON);
}
template<class G> void drop(G& g,int x,int y,int r){g.fillCircle(x,y,r,ON);g.fillTriangle(x-r,y-1,x+r,y-1,x,y-2*r-1,ON);}
template<class G> void sparkle(G& g,int x,int y,int r){if(r<1)return;g.fillTriangle(x-r,y,x,y-1,x,y+1,ON);g.fillTriangle(x+r,y,x,y-1,x,y+1,ON);g.fillTriangle(x,y-r,x-1,y,x+1,y,ON);g.fillTriangle(x,y+r,x-1,y,x+1,y,ON);}
template<class G> void note(G& g,int x,int y){g.fillCircle(x,y,2,ON);g.drawFastVLine(x+2,y-8,8,ON);g.drawLine(x+2,y-8,x+5,y-6,ON);}
template<class G> void star(G& g,int cx,int cy,int r,int open){
  int px[10],py[10];
  for(int i=0;i<10;i++){const float a=(i*36-90)*0.0174533f,q=i%2?r*.45f:float(r);px[i]=cx+int(lroundf(q*cosf(a)));py[i]=cy+int(lroundf(q*sinf(a)*open/100));}
  for(int i=0;i<10;i++)g.fillTriangle(cx,cy,px[i],py[i],px[(i+1)%10],py[(i+1)%10],ON);
}

struct Opts{bool speaking=false;int bond=0;int gaze=127;int open=-1;};   // gaze 127 ve open -1: kendi kendine

class Animator {
  uint32_t rng=0x4D494E4F,last=0,blinkAt=0,blinkEnd=0,gazeAt=0,swapAt=0;
  Mood shown=NEUTRAL,want=NEUTRAL;
  int16_t cur[2][7]={};                                      // 16 kat olcekli goz olculeri
  int16_t gaze16=0,open16=1600;
  int autoGaze=0;uint8_t stepRemainder=0;bool swapping=false,primed=false;
  static constexpr uint32_t CLOSE_MS=90,OPEN_MS=130;
  uint32_t rnd(uint32_t a,uint32_t b){rng=rng*1664525u+1013904223u;return a+(rng>>8)%(b-a);}
  static int field(const Eye& e,int i){const int8_t v[7]={e.w,e.h,e.r,e.y,e.in,e.out,e.low};return v[i];}
  static int16_t slide(int16_t c,int t){const int d=t*16-c;if(d>-6&&d<6)return int16_t(t*16);return int16_t(c+d*3/8+(d>0?1:-1));}
  void snap(){for(int i=0;i<7;i++){cur[0][i]=int16_t(field(LOOKS[shown].l,i)*16);cur[1][i]=int16_t(field(LOOKS[shown].r,i)*16);}}
  int px(int e,int i)const{return (cur[e][i]+(cur[e][i]<0?-8:8))/16;}
 public:
  Mood mood()const{return shown;}
  int openness(uint32_t now)const{
    int o=open16/16;
    if(swapping){const uint32_t t=now-swapAt;const int s=t<CLOSE_MS?100-int(t*92/CLOSE_MS):t<CLOSE_MS+OPEN_MS?8+int((t-CLOSE_MS)*92/OPEN_MS):100;o=o*s/100;}
    if(int32_t(blinkEnd-now)>0&&LOOKS[shown].shape==BOX&&shown!=WINK)o=o*8/100;
    return o<0?0:o>100?100:o;
  }
  void step(uint32_t now,Mood m,const Opts& op){
    if(m>=MOODS)m=NEUTRAL;
    if(!primed){primed=true;shown=want=m;snap();blinkAt=now+2300;gazeAt=now+1500;last=now;if(op.open>=0)open16=int16_t(op.open*16);}
    if(m!=want){
      want=m;
      if(LOOKS[shown].shape==BOX&&LOOKS[m].shape==BOX)shown=m;       // ayni tur goz: dogrudan sekil degistirir
      else if(!swapping){swapping=true;swapAt=now;}                  // farkli tur: kapan, degis, acil
    }
    if(swapping&&now-swapAt>=CLOSE_MS&&shown!=want){shown=want;snap();}
    if(swapping&&now-swapAt>=CLOSE_MS+OPEN_MS)swapping=false;
    if(int32_t(now-blinkAt)>=0){blinkEnd=now+130;blinkAt=now+(rnd(0,6)==0?320:rnd(2400,6200));}
    if(int32_t(now-gazeAt)>=0){autoGaze=int(rnd(0,15))-7;gazeAt=now+rnd(900,3800);}
    // 60 ms'lik animasyon adimlarini gercek gecen zamana gore biriktir.
    // 30/60/80 ms araliklarinda ayni hiz; uzun duraklama en cok 4 adim.
    const uint32_t elapsed=now-last;last=now;
    const uint32_t total=(elapsed>240?240:elapsed)+stepRemainder;
    const int n=int(total/60);stepRemainder=uint8_t(total%60);
    for(int k=0;k<n;k++){
      for(int i=0;i<7;i++){cur[0][i]=slide(cur[0][i],field(LOOKS[shown].l,i));cur[1][i]=slide(cur[1][i],field(LOOKS[shown].r,i));}
      gaze16=slide(gaze16,op.gaze==127?autoGaze:op.gaze);
      open16=slide(open16,op.open<0?100:op.open);
    }
  }
 private:
  template<class G> void boxEye(G& g,int e,int gx,int gy,int open){
    const int w=px(e,0),h0=px(e,1),cx=(e?EYE_R:EYE_L)+gx,cy=EYE_Y+px(e,3)+gy;
    int h=h0*open/100;if(h<3)h=3;
    const int x=cx-w/2,y=cy-h/2,r=px(e,2)<h/2?px(e,2):h/2;
    g.fillRoundRect(x,y,w,h,r,ON);
    const int in=px(e,4)*open/100,out=px(e,5)*open/100,low=px(e,6)*open/100;
    const int a=e?in:out,b=e?out:in;                          // sol kenar, sag kenar kesigi
    if(a>0||b>0){g.fillTriangle(x-1,y-1,x+w,y-1,x-1,y+a,OFF);g.fillTriangle(x+w,y-1,x-1,y+a,x+w,y+b,OFF);}
    if(low>0)g.fillCircle(cx,y+h-low+w,w,OFF);                // yanak: alttan yuvarlak keser
  }
  template<class G> void shapeEye(G& g,Shape s,int e,int gx,int gy,int open,uint32_t now){
    const int cx=(e?EYE_R:EYE_L)+gx,cy=EYE_Y+gy;
    switch(s){
      case SMILE_ARC:for(int i=-14;i<=14;i++)g.fillCircle(cx+i,cy-5+i*i*open/1900,2,ON);break;
      case SLEEP_ARC:for(int i=-14;i<=14;i++)g.fillCircle(cx+i,cy+8-i*i*open/2400,1,ON);break;
      case HEARTS:{
        const int s0=12+(now/300%2),r=s0/2,v=open*(s0+5)/100;
        g.fillCircle(cx-r,cy-4,r*open/100+1,ON);g.fillCircle(cx+r,cy-4,r*open/100+1,ON);
        g.fillTriangle(cx-s0,cy-3,cx+s0,cy-3,cx,cy-3+v,ON);break;}
      case STARS:star(g,cx,cy,15+int(now/200%2)*2,open);break;
      case SPIRALS:{
        const float turn=(now%1200)*0.00523599f*(e?-1:1);int ox=cx,oy=cy;
        for(int i=1;i<=30;i++){const float a=turn+i*.6f*(e?-1:1),q=i*.52f;const int nx=cx+int(lroundf(q*cosf(a))),ny=cy+int(lroundf(q*sinf(a)*open/100));
          g.drawLine(ox,oy,nx,ny,ON);g.drawLine(ox+1,oy,nx+1,ny,ON);ox=nx;oy=ny;}
        break;}
      case CROSSES:{const int d=e?-1:1,v=10*open/100;thick(g,cx-11*d,cy-v,cx+8*d,cy,2);thick(g,cx+8*d,cy,cx-11*d,cy+v,2);break;}
      case SHADES:{
        const int y=cy-10-(100-open)/3;
        g.fillRoundRect(cx-20,y,40,22,8,ON);g.fillRect(cx-20,y,40,6,ON);
        if(!e)g.fillRect(cx+18,y+1,EYE_R-EYE_L-36,4,ON);
        const int k=int(now/40%60)-20;                        // camdan gecen parilti
        for(int i=0;i<3;i++){const int a=cx+k+i;if(a-cx>-14&&a-cx<12)g.drawLine(a+5,y+4,a-3,y+18,OFF);}
        break;}
      default:break;
    }
  }
  template<class G> static void mouth(G& g,Mouth m,int dy,uint32_t now){
    const int y=54+dy;
    switch(m){
      case SMILE:for(int i=-7;i<=7;i++)g.fillCircle(64+i,y+2-i*i/11,1,ON);break;
      case FROWN:for(int i=-7;i<=7;i++)g.fillCircle(64+i,y-1+i*i/11,1,ON);break;
      case OPEN:g.fillCircle(64,y-3,9,ON);g.fillRect(55,y-13,19,11,OFF);break;
      case SMALL_O:g.drawCircle(64,y,4,ON);g.drawCircle(64,y,3,ON);break;
      case BIG_O:{const int r=5+int(now/160%8<4?now/160%8:7-now/160%8);g.fillCircle(64,y-3,r,ON);g.fillCircle(64,y-3,r-2,OFF);break;}
      case WAVY:for(int i=0;i<16;i++){const int a=(i+int(now/120))%8;g.fillCircle(56+i,y+(a<4?a:8-a)-2,1,ON);}break;
      case TONGUE:for(int i=-7;i<=7;i++)g.fillCircle(64+i,y-i*i/14,1,ON);g.fillRoundRect(64,y+1,7,7+int(now/250%2),3,ON);g.drawFastVLine(67,y+2,4,OFF);break;
      case SMIRK:for(int i=0;i<=13;i++)g.fillCircle(58+i,y+1-(i>6?(i-6)*(i-6)/9:0),1,ON);break;
      case FLAT:g.fillRoundRect(57,y,14,3,1,ON);break;
      default:break;
    }
  }
  template<class G> static void extra(G& g,Extra x,int gx,uint32_t now){
    const int s=int(now/60000%5)-2;                           // uzun duran sekiller her dakika 1 piksel kayar (OLED yanmasi)
    switch(x){
      case ZZZ:for(int i=0;i<3;i++){const int k=int((now/60+i*20)%60),z=2+k/15,a=100+k/3+s,b=26-k/3;if(b>0){g.drawFastHLine(a,b,z+1,ON);g.drawLine(a+z,b,a,b+z,ON);g.drawFastHLine(a,b+z,z+1,ON);}}break;
      case TEARS:for(int e=0;e<2;e++){const int k=int((now/45+e*8)%16);drop(g,(e?EYE_R+9:EYE_L-9),47+k,2);}break;
      case BLUSH:for(int i=0;i<3;i++){g.drawLine(9+i*5,43,6+i*5,48,ON);g.drawLine(112+i*5,43,109+i*5,48,ON);}break;
      case ANGER:{const int r=4+int(now/250%2);g.drawLine(110,8-r,110,5,ON);g.drawLine(110,5,107-r,5,ON);g.drawLine(114,8-r,114,5,ON);g.drawLine(114,5,117+r,5,ON);g.drawLine(110,8+r,110,10,ON);g.drawLine(110,10,107-r,10,ON);g.drawLine(114,8+r,114,10,ON);g.drawLine(114,10,117+r,10,ON);break;}
      case DOTS:for(int i=0;i<=int(now/350%4)&&i<3;i++)g.fillCircle(110+i*7,3,2,ON);break;
      case QUESTION:g.drawChar(114,2+int(now/300%2),'?',ON,ON,2);break;
      case SPARKLE:sparkle(g,117,9,3+int(now/130%4));break;
      case NOTES:for(int i=0;i<2;i++){const int k=int((now/45+i*22)%44);note(g,(i?116:7)+(k/6%2),52-k);}break;
      case SWEAT:drop(g,117,10+int(now/70%14),3);break;
      case DROOL:drop(g,54,58+int(now/300%3),2);break;
      case BARS:for(int i=0;i<7;i++){const int h=3+int((now/80+i*3)%8);g.fillRect(50+i*4+gx/3,61-h,2,h,ON);}break;
      default:break;
    }
  }
 public:
  template<class G> void render(G& g,uint32_t now,const Opts& op){
    const Look& k=LOOKS[shown];const int open=openness(now);
    int gx=gaze16/16,gy=0;
    if(shown==LAUGH)gy=int(now/90%2)*2;
    if(shown==MUSIC||shown==PLAYFUL)gy=int(now/220%2)*2;
    if(shown==SCARED)gx+=int(now/60%2)*2-1;
    if(shown==SLEEPY){gx=int(now/60000%5)-2;gy=int(now/900%2);}
    for(int e=0;e<2;e++)if(k.shape==BOX)boxEye(g,e,gx,gy,open);else shapeEye(g,k.shape,e,gx,gy,open,now);
    if(op.speaking){const int h=4+int(now/90%4)*2;g.fillRoundRect(55,53-h/2,18,h,3,ON);}   // agiz gozlerden sonra: alt kapak onu silmesin
    else mouth(g,k.mouth,shown==LAUGH?gy/2:0,now);
    extra(g,k.extra,gx,now);
    if(shown!=SLEEPY)for(int i=0;i<3;i++)if(op.bond>=(i+1)*25)g.fillCircle(3+i*5,61,1,ON);   // ogrenilen bag
  }
};

// Ders, soru ve menu ekrani: ustte kucuk gozler, ortada buyuk kelime.
struct Card{const char* cap="";const char* word="";const char* foot="";uint8_t done=0,total=0;int8_t bar=-1;Mood eyes=NEUTRAL;};
template<class G> void card(G& g,const Card& c,uint32_t now,bool linked=false){
  const bool blink=now%3100<120,happy=c.eyes==JOY,sad=c.eyes==SADNESS;
  for(int e=0;e<2;e++){
    const int x=e?121:6;
    if(happy)for(int i=-4;i<=4;i++)g.fillRect(x+i,3+i*i/5,1,2,ON);
    else if(blink)g.fillRect(x-4,5,9,2,ON);
    else {g.fillRoundRect(x-4,1,9,10,3,ON);if(sad)g.fillTriangle(x-5,0,x+5,0,e?x+5:x-5,6,OFF);}
  }
  fitCentered(g,12,104,4,c.cap,1);
  const int k=textLen(c.word)<=10?2:1;fitCentered(g,0,128,k==2?24:28,c.word,k);
  const int bar=c.bar>100?100:c.bar,first=bar>=0?18:64-(c.total-1)*5;   // sure cubugu varsa noktalar soluna dizilir
  for(int i=0;i<c.total;i++){if(i<c.done)g.fillCircle(first+i*10,47,3,ON);else g.drawCircle(first+i*10,47,3,ON);}
  if(bar>=0){const int x=14+c.total*10,w=114-x;g.drawRect(x,45,w,5,ON);g.fillRect(x,45,bar*w/100,5,ON);}
  if(*c.foot)fitCentered(g,0,linked?114:128,55,c.foot,1);
}

// --- Uygulama baglantisi ---
// Kucuk simge: telefon ve yayilan dalga. Sag alt kose, yazilarin ve ifadelerin disinda.
template<class G> void linkIcon(G& g,uint32_t now){
  const int s=int(now/60000%3);                               // OLED yanmasin diye dakikada bir 1 piksel kayar
  g.fillRect(114,53,14,11,OFF);g.drawRect(122-s,54,5,9,ON);g.drawFastHLine(124-s,61,1,ON);
  const int k=int(now/500%3);
  if(k>0){g.drawFastVLine(120-s,57,3,ON);}
  if(k>1){g.drawFastVLine(118-s,56,5,ON);}
}
// Baglanma ani: sevincli gozler, aradaki noktalar telefona akar.
constexpr uint32_t LINK_MS=1500;
template<class G> void linkCard(G& g,uint32_t t){
  const int hop=int(t/120%4);const int y=20+(t/150%2?1:0);
  for(int e=0;e<2;e++)for(int i=-9;i<=9;i++)g.fillCircle((e?48:20)+i,y+i*i/9,1,ON);
  for(int i=-5;i<=5;i++)g.fillCircle(34+i,y+17-i*i/8,1,ON);
  for(int i=0;i<4;i++)g.fillCircle(66+i*8,27,i==hop?3:1,ON);
  g.fillRoundRect(100,8,20,36,4,ON);g.fillRect(103,13,14,23,OFF);g.fillCircle(110,40,1,OFF);
  for(int i=0;i<2;i++)g.fillCircle(107+i*6,22,1,ON);          // telefonun ekraninda da Mino var
  g.fillRect(107,28,7,1,ON);
  centered(g,64,53,"BAĞLANDIM!",1);
}

// --- Kapanis: uzgun yuz ve el sallama ---
constexpr uint32_t BYE_WAVE=4200,BYE_CLOSE=4800,BYE_MS=5400;
inline float byeAngle(uint32_t t){return t<350||t>=BYE_WAVE?0.f:22.f*sinf((t-350)*0.0089760f);}   // 700 ms'de bir gidip gelir
template<class G> void hand(G& g,float wx,float wy,float deg){
  const float a=deg*0.0174533f,c=cosf(a),s=sinf(a);
  auto X=[&](float u,float v){return wx+u*c+v*s;};auto Y=[&](float u,float v){return wy-v*c+u*s;};
  auto seg=[&](float u0,float v0,float u1,float v1,int r){thick(g,X(u0,v0),Y(u0,v0),X(u1,v1),Y(u1,v1),r);};
  seg(0,-4,0,8,4);                                            // bilek
  seg(-3,14,3,14,7);seg(-3,18,3,18,6);                        // avuc
  seg(-7,20,-9,31,2);seg(-2,22,-3,36,2);seg(3,22,3,35,2);seg(8,20,9,30,2);
  seg(-8,11,-15,19,2);                                        // basparmak yuze bakar
}
template<class G> void bye(G& g,uint32_t t){
  if(t>=BYE_CLOSE){                                           // eski televizyon gibi cizgiye, sonra noktaya iner
    const int k=t>=BYE_MS?0:int((BYE_MS-t)*100/(BYE_MS-BYE_CLOSE)),w=k*50/100+1;
    if(k>0)g.fillRoundRect(64-w,31,2*w,k>60?3:2,1,ON);
    return;
  }
  const int open=t<BYE_WAVE?(t%1900>1780?8:100):int(100-(t-BYE_WAVE)*96/(BYE_CLOSE-BYE_WAVE));
  for(int e=0;e<2;e++){
    const int cx=e?57:21;int h=25*open/100;if(h<3)h=3;const int y=23-h/2,cut=12*open/100;
    g.fillRoundRect(cx-13,y,26,h,h/2<9?h/2:9,ON);
    if(cut>1){if(e)g.fillTriangle(cx-14,y-1,cx+13,y-1,cx+13,y+cut,OFF);else g.fillTriangle(cx-14,y-1,cx+13,y-1,cx-14,y+cut,OFF);}
  }
  for(int i=-6;i<=6;i++)g.fillCircle(39+i,43+i*i/10,1,ON);
  if(t>900&&t<BYE_WAVE){const int k=int((t-900)/40%28);drop(g,14,37+k/2,2);}
  if(t<BYE_WAVE)centered(g,39,53,"HOŞÇA KAL",1);
  const float up=t<350?(350-t)*.13f:t>=BYE_WAVE?(t-BYE_WAVE)*.1f:0.f;
  hand(g,102,61+up,byeAngle(t));
}
}

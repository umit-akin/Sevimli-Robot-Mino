#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
namespace Protocol {
inline bool pinValid(const char* p){
  if(!p||strlen(p)!=6||!strcmp(p,"000000")||!strcmp(p,"123456")||!strcmp(p,"111111")||!strcmp(p,"482731"))return false;
  for(size_t i=0;i<6;i++)if(p[i]<'0'||p[i]>'9')return false;
  return true;
}
inline bool pinMatches(const char* entered,const char* expected){
  if(!pinValid(expected)||!entered||strlen(entered)!=6)return false;
  unsigned diff=0;for(int i=0;i<6;i++)diff|=unsigned(entered[i]^expected[i]);return diff==0;
}
// HTTP uzerinden PIN deneme-yanilmayi yavaslatir. 5 hatadan sonra 30 sn, sonra her hatada iki kati (en cok 8 dk).
class PinGuard {
  uint8_t fails=0;uint32_t until=0;
 public:
  bool locked(uint32_t now)const{return fails>=5&&(int32_t)(until-now)>0;}
  void fail(uint32_t now){
    if(fails<255)fails++;
    if(fails>=5){const int k=fails-5;until=now+(30000u<<(k<4?k:4));}
  }
  void ok(){fails=0;}
};
inline bool extractCommand(const char* input,size_t len,const char* pin,const char*& cmd,size_t& cmdLen){
  if(!pinValid(pin)||!input||len<8||len>140||input[6]!='|'||memchr(input,0,len))return false;
  unsigned diff=0;for(int i=0;i<6;i++)diff|=unsigned(input[i]^pin[i]);if(diff)return false;
  cmd=input+7;cmdLen=len-7;return true;
}
// "act 7" -> 7. Yalniz tam bicimi kabul eder.
inline bool number(const char* s,const char* word,int& out){
  const size_t n=strlen(word);if(strncmp(s,word,n)||s[n]<'0'||s[n]>'9')return false;
  int v=0;for(s+=n;*s;s++){if(*s<'0'||*s>'9'||v>99)return false;v=v*10+*s-'0';}
  if(v>255)return false;
  out=v;return true;
}
inline bool day(const char* s,uint32_t& out){
  if(!s||strncmp(s,"day ",4)||strlen(s)!=9)return false;
  uint32_t v=0;for(int i=4;i<9;i++){if(s[i]<'0'||s[i]>'9')return false;v=v*10u+uint32_t(s[i]-'0');}
  if(v<20000||v>60000)return false;
  out=v;return true;
}
// Saat, yerel HHMMSS. PIN + ayirici ile birlikte BLE 20 bayta sigar.
inline bool clock(const char* s,uint32_t& out){
  if(!s||strncmp(s,"clock ",6)||strlen(s)!=12)return false;
  for(int i=6;i<12;i++)if(s[i]<'0'||s[i]>'9')return false;
  const unsigned h=(s[6]-'0')*10+s[7]-'0',m=(s[8]-'0')*10+s[9]-'0',v=(s[10]-'0')*10+s[11]-'0';
  if(h>=24||m>=60||v>=60)return false;
  out=h*3600u+m*60u+v;return true;
}
inline bool webAllowed(const char* s){
  static const char* const allowed[]={"status","feed","pet","game","g1","g2","g3","sleep","wake","dance","heart","wink","happy","sad","surprise","stop",
    "dance1","dance2","dance3","dance4","dance5","dance6","dance7","dance8","faces","off",
    "link","unlink","ping","stroke","t1","t2","t3","t4","t5"};
  for(const char* a:allowed)if(!strcmp(s,a))return true;
  uint32_t d;if(day(s,d)||clock(s,d))return true;
  int n;if(number(s,"act ",n)&&n>=1&&n<=12)return true;       // sesli komutlarin yazili hali: act 1 = merhaba
  // Online weather/AI actions are only relayed from authenticated BLE.
  return false;
}
// A robot name is UTF-8, at most 20 bytes. Reject malformed sequences, control and
// bidi-override characters so control frames / UI cannot be made ambiguous.
inline bool validName(const char* s){
  if(!s||strlen(s)>20)return false;
  const auto* p=reinterpret_cast<const unsigned char*>(s);
  while(*p){
    uint32_t cp=*p++;unsigned more=0;uint32_t min=0;
    if(cp<0x80){}
    else if(cp>=0xc2&&cp<=0xdf){cp&=31;more=1;min=0x80;}
    else if(cp>=0xe0&&cp<=0xef){cp&=15;more=2;min=0x800;}
    else if(cp>=0xf0&&cp<=0xf4){cp&=7;more=3;min=0x10000;}
    else return false;
    while(more--){if((*p&0xc0)!=0x80)return false;cp=(cp<<6)|(*p++&63);}
    if(cp<min||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff)||cp<32||
       (cp>=0x7f&&cp<=0x9f)||cp=='|'||cp==0x061c||cp==0x200e||cp==0x200f||
       (cp>=0x2028&&cp<=0x202e)||(cp>=0x2066&&cp<=0x2069)||cp==0xfeff)return false;
  }
  return true;
}
inline bool boundedDecimal(const char*& p,int max,int& value,char delimiter){
  if(*p<'0'||*p>'9'||(*p=='0'&&p[1]>='0'&&p[1]<='9'))return false;
  int v=0;while(*p>='0'&&*p<='9'){if(v>max/10)return false;v=v*10+(*p++-'0');if(v>max)return false;}
  if(*p!=delimiter)return false;
  if(delimiter)++p;
  value=v;return true;
}

struct Settings {char name[21]; int bond,volume,playful,online;};
inline bool parseSettings(const char* s,Settings& out){
  if(!s)return false;
  const char* bar=strchr(s,'|');if(!bar||bar-s>20)return false;
  Settings v{};memcpy(v.name,s,bar-s);
  if(!validName(v.name))return false;
  const char* p=bar+1;
  if(!boundedDecimal(p,100,v.bond,'|')||!boundedDecimal(p,100,v.volume,'|')||
     !boundedDecimal(p,1,v.playful,'|')||!boundedDecimal(p,1,v.online,0))return false;
  if(!v.name[0])strcpy(v.name,"MINO");
  out=v;return true;
}
}

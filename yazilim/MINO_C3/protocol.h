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
  if(!pinValid(pin)||!input||len<8||len>118||input[6]!='|'||memchr(input,0,len))return false;
  unsigned diff=0;for(int i=0;i<6;i++)diff|=unsigned(input[i]^pin[i]);if(diff)return false;
  cmd=input+7;cmdLen=len-7;return true;
}
inline bool webAllowed(const char* s){
  static const char* const allowed[]={"status","feed","pet","game","g1","g2","g3","sleep","wake","dance","heart","wink","happy","sad","surprise","stop"};
  for(const char* a:allowed)if(!strcmp(s,a))return true;
  // Online weather/AI actions are only relayed from authenticated BLE.
  return false;
}
inline bool validName(const char* s){
  if(!s||strlen(s)>20)return false;
  for(;*s;s++){unsigned char c=*s;if(c<32||c==127||c=='|')return false;}
  return true;
}
struct Settings {char name[21]; int bond,volume,playful,online;};
inline bool parseSettings(const char* s,Settings& out){
  const char* bar=strchr(s,'|');if(!bar||bar-s>20)return false;
  Settings v{};memcpy(v.name,s,bar-s);
  if(!validName(v.name))return false;
  char tail;
  if(sscanf(bar+1,"%d|%d|%d|%d%c",&v.bond,&v.volume,&v.playful,&v.online,&tail)!=4)return false;
  if(v.bond<0||v.bond>100||v.volume<0||v.volume>100||(v.playful!=0&&v.playful!=1)||(v.online!=0&&v.online!=1))return false;
  if(!v.name[0])strcpy(v.name,"MINO");
  out=v;return true;
}
}

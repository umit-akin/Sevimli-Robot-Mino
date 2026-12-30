// Targeted regression cases for v0.9.1 protocol input audit (run on C++ with sanitizers).
#include "../yazilim/MINO_C3/protocol.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <random>
int main(){
  using namespace Protocol;
  Settings out{};
  unsigned failures=0;
  const char* names[]={"\xc0\x80","\xed\xa0\x80","\xf4\x90\x80\x80","\x80","\xe2\x82","\xf0\x80\x80\x80","\xc2\x85","\xe2\x80\xae"};
  for(auto s:names)if(validName(s)){std::printf("KALDI gecersiz/denetim UTF8 kabul etti\n");failures++;}
  assert(validName("MİNO")&&validName("Robot 🤖")&&validName("abcdefghijklmnopqrst"));
  for(const char* s:{"MINO|4294967296|0|1|0","MINO|+1|0|1|0","MINO| 1|0|1|0","MINO|1|0|01|0","MINO|000000000000000000000000000001|0|1|0"}){
    if(parseSettings(s,out)){std::printf("KALDI standart disi sayi kabul etti: %s\n",s);failures++;}
  }
  if(failures){std::printf("KALDI temel protokol: %u bulgu\n",failures);return 1;}
  assert(parseSettings("MINO|100|0|1|0",out)&&out.bond==100);
  assert(!parseSettings(nullptr,out));
  std::mt19937 rng(9101); unsigned accepted=0;
  for(int i=0;i<100000;i++){
    std::string s;for(unsigned n=rng()%121;n--;)s+=char(1+rng()%255);
    Settings old=out;
    if(parseSettings(s.c_str(),out)){assert(validName(out.name)&&out.bond>=0&&out.bond<=100&&out.volume>=0&&out.volume<=100);accepted++;}
    else assert(!memcmp(&out,&old,sizeof(out)));
    (void)validName(s.c_str());
  }
  std::printf("GECTI: 8 UTF8 reddi, 5 sayi bicimi reddi, 100000 rastgele girdi (%u kabul)\n",accepted);
}

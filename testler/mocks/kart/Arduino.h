#pragma once
// app.cpp'nin tamamini bilgisayarda calistirmak icin sahte kart. Zaman sanaldir; donanim davranisini kanitlamaz.
#include <algorithm>
#include <functional>
#include <map>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "../oled.h"
using std::max;using std::min;
#define constrain(v,lo,hi) std::clamp(int(v),int(lo),int(hi))
#define PROGMEM
#define pgm_read_byte(p) (*(p))
inline constexpr int INPUT=0,OUTPUT=1,INPUT_PULLUP=2,INPUT_PULLDOWN=3,LOW=0,HIGH=1;
struct Board {
  uint32_t now=0;int touch=LOW;uint32_t duty[22]{};int pulses=0;
  Oled screen;bool screenOn=true;int frames=0;                // son gonderilen kare
  std::function<void()> onFrame;                             // her karede cagrilir (sanal Mino hepsini kaydeder)
  std::string out,in;size_t inPos=0;                         // seri port
  std::map<std::string,std::string> flash;int flashWrites=0;std::string flashFailKey, flashTornKey;bool flashFailNext=false,flashTornNext=false;
  bool flashOpenFail=false,oledFail=false;int restarts=0;
  bool rx=false,tx=false;double heard=0;long loud=0;          // I2S: heard = mikrofona verilen ses (Hz), loud = hoparlore giden ses
  uint32_t heardFrom=0,heardTo=0;double phase=0;long txFrames=0;
};
inline Board board;
inline uint32_t millis(){return board.now;}
inline void delay(uint32_t ms){board.now+=ms;}
inline void pinMode(int,int){}
inline void digitalWrite(int,int){}
inline int digitalRead(int){return board.touch;}
inline bool ledcAttach(int,int,int){return true;}
inline void ledcDetach(int){}
inline void ledcWrite(int p,uint32_t d){board.duty[p]=d;if(d)board.pulses++;}
inline uint32_t seedValue=0x1234;
inline uint32_t esp_random(){seedValue=seedValue*1664525u+1013904223u;return seedValue^(seedValue>>15);}
inline long random(long a,long b){return a+long(esp_random()%uint32_t(b-a));}
inline long random(long b){return random(0,b);}
inline void randomSeed(uint32_t){}
typedef std::string String;
struct SerialMock {
  void begin(int){}
  void setTxBufferSize(int){}
  void setTxTimeoutMs(int){}
  int available(){return int(board.in.size()-board.inPos);}
  int read(){return board.inPos<board.in.size()?uint8_t(board.in[board.inPos++]):-1;}
  void print(const char* s){board.out+=s;}
  void println(const char* s=""){board.out+=s;board.out+='\n';}
  __attribute__((format(printf,2,3))) void printf(const char* f,...){char b[600];va_list a;va_start(a,f);vsnprintf(b,sizeof(b),f,a);va_end(a);board.out+=b;}
};
inline SerialMock Serial;
struct EspMock{uint64_t getEfuseMac(){return 0x123456789abcULL;}uint32_t getFreeHeap(){return 200000;}uint32_t getMinFreeHeap(){return 180000;}void restart(){board.restarts++;}};
inline EspMock ESP;

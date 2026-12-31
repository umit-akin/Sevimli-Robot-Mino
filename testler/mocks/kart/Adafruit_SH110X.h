#pragma once
#include "Wire.h"
#define SH110X_WHITE 1
#define SH110X_BLACK 0
#define SH110X_DISPLAYON 0xAF
#define SH110X_DISPLAYOFF 0xAE
struct Adafruit_SH1106G:Oled{
  Adafruit_SH1106G(int,int,TwoWire*,int){}
  bool begin(uint8_t,bool){return true;}
  uint8_t raw[1024];                                                 // gercek kutuphanenin bellek duzeni: 8 satirlik seritler, en alt bit ustte
  uint8_t* getBuffer(){for(int p=0;p<8;p++)for(int x=0;x<128;x++){uint8_t b=0;for(int i=0;i<8;i++)b|=uint8_t(px[p*8+i][x]<<i);raw[p*128+x]=b;}return raw;}
  void oled_command(uint8_t c){if(c==SH110X_DISPLAYON)board.screenOn=true;else if(c==SH110X_DISPLAYOFF)board.screenOn=false;}
  void display(){board.screen=*this;board.frames++;board.now+=25;if(board.onFrame)board.onFrame();}   // bir kare I2C'de yaklasik 25 ms
};

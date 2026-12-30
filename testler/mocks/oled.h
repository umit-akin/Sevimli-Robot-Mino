#pragma once
// 128x64 tek renk ekran taklidi; Adafruit_GFX'in kullandigimiz islevleri. Yalniz bilgisayarda test ve resim icin.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include "glcdfont.c"  // Adafruit_GFX’in BSD lisanslı klasik yazı tipi; bkz. Adafruit-GFX-LICENSE.txt.
class Oled {
 public:
  uint8_t px[64][128]={};long outside=0;
  void clearDisplay(){memset(px,0,sizeof(px));}
  void display(){}
  int lit(int x0=0,int y0=0,int x1=128,int y1=64)const{int n=0;for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)n+=px[y][x];return n;}
  int diff(const Oled& o)const{int n=0;for(int y=0;y<64;y++)for(int x=0;x<128;x++)n+=px[y][x]!=o.px[y][x];return n;}
  void drawPixel(int x,int y,uint16_t c){if(x<0||y<0||x>127||y>63){if(c)outside++;return;}px[y][x]=c?1:0;}
  void fillRect(int x,int y,int w,int h,uint16_t c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)drawPixel(x+i,y+j,c);}
  void drawFastVLine(int x,int y,int h,uint16_t c){fillRect(x,y,1,h,c);}
  void drawFastHLine(int x,int y,int w,uint16_t c){fillRect(x,y,w,1,c);}
  void drawRect(int x,int y,int w,int h,uint16_t c){fillRect(x,y,w,1,c);fillRect(x,y+h-1,w,1,c);fillRect(x,y,1,h,c);fillRect(x+w-1,y,1,h,c);}
  void drawLine(int x0,int y0,int x1,int y1,uint16_t c){
    const bool steep=abs(y1-y0)>abs(x1-x0);if(steep){std::swap(x0,y0);std::swap(x1,y1);}if(x0>x1){std::swap(x0,x1);std::swap(y0,y1);}
    const int dx=x1-x0,dy=abs(y1-y0),s=y0<y1?1:-1;int err=dx/2;
    for(;x0<=x1;x0++){if(steep)drawPixel(y0,x0,c);else drawPixel(x0,y0,c);err-=dy;if(err<0){y0+=s;err+=dx;}}
  }
  void drawCircle(int x0,int y0,int r,uint16_t c){
    int f=1-r,ddx=1,ddy=-2*r,x=0,y=r;drawPixel(x0,y0+r,c);drawPixel(x0,y0-r,c);drawPixel(x0+r,y0,c);drawPixel(x0-r,y0,c);
    while(x<y){if(f>=0){y--;ddy+=2;f+=ddy;}x++;ddx+=2;f+=ddx;for(int a:{-1,1})for(int b:{-1,1}){drawPixel(x0+a*x,y0+b*y,c);drawPixel(x0+a*y,y0+b*x,c);}}
  }
  void helper(int x0,int y0,int r,uint8_t corners,int delta,uint16_t c){
    int f=1-r,ddx=1,ddy=-2*r,x=0,y=r,px_=x,py=y;delta++;
    while(x<y){
      if(f>=0){y--;ddy+=2;f+=ddy;}x++;ddx+=2;f+=ddx;
      if(x<y+1){if(corners&1)drawFastVLine(x0+x,y0-y,2*y+delta,c);if(corners&2)drawFastVLine(x0-x,y0-y,2*y+delta,c);}
      if(y!=py){if(corners&1)drawFastVLine(x0+py,y0-px_,2*px_+delta,c);if(corners&2)drawFastVLine(x0-py,y0-px_,2*px_+delta,c);py=y;}
      px_=x;
    }
  }
  void fillCircle(int x,int y,int r,uint16_t c){drawFastVLine(x,y-r,2*r+1,c);helper(x,y,r,3,0,c);}
  void fillRoundRect(int x,int y,int w,int h,int r,uint16_t c){
    const int m=std::min(w,h)/2;if(r>m)r=m;
    fillRect(x+r,y,w-2*r,h,c);helper(x+w-r-1,y+r,r,1,h-2*r-1,c);helper(x+r,y+r,r,2,h-2*r-1,c);
  }
  void fillTriangle(int x0,int y0,int x1,int y1,int x2,int y2,uint16_t c){
    if(y0>y1){std::swap(y0,y1);std::swap(x0,x1);}if(y1>y2){std::swap(y2,y1);std::swap(x2,x1);}if(y0>y1){std::swap(y0,y1);std::swap(x0,x1);}
    if(y0==y2){const int a=std::min({x0,x1,x2}),b=std::max({x0,x1,x2});drawFastHLine(a,y0,b-a+1,c);return;}
    const int dx01=x1-x0,dy01=y1-y0,dx02=x2-x0,dy02=y2-y0,dx12=x2-x1,dy12=y2-y1;int sa=0,sb=0,y;const int last=y1==y2?y1:y1-1;
    for(y=y0;y<=last;y++){int a=x0+sa/dy01,b=x0+sb/dy02;sa+=dx01;sb+=dx02;if(a>b)std::swap(a,b);drawFastHLine(a,y,b-a+1,c);}
    sa=dx12*(y-y1);sb=dx02*(y-y0);
    for(;y<=y2;y++){int a=x1+sa/dy12,b=x0+sb/dy02;sa+=dx12;sb+=dx02;if(a>b)std::swap(a,b);drawFastHLine(a,y,b-a+1,c);}
  }
  void drawChar(int x,int y,uint16_t ch,uint16_t c,uint16_t,int k){
    if(ch==' '||ch>255)return;
    // Adafruit GFX klasik CP437 davranışı: CP437 kapalıysa 176 ve üzeri bir artırılır.
    ch=uint8_t(ch+(ch>=176));
    for(int i=0;i<5;i++){uint8_t line=font[ch*5+i];for(int j=0;j<8;j++,line>>=1)if(line&1)fillRect(x+i*k,y+j*k,k,k,c);}
  }
};

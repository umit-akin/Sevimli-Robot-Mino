#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include "config.h"
#if MINO_OLED_SH1106
#include <Adafruit_SH110X.h>
#define MINO_WHITE SH110X_WHITE
#define MINO_BLACK SH110X_BLACK
#else
#include <Adafruit_SSD1306.h>
#define MINO_WHITE SSD1306_WHITE
#define MINO_BLACK SSD1306_BLACK
#endif
enum Mood{NEUTRAL,JOY,WINK,SADNESS,AMAZED,SLEEPY,LOVE,CURIOUS,PLAYFUL,LISTEN,SHY};
class Face {
#if MINO_OLED_SH1106
  Adafruit_SH1106G d{128,64,&Wire,-1};
#else
  Adafruit_SSD1306 d{128,64,&Wire,-1};
#endif
  bool ok=false,lit=true;
  uint32_t last=0,blinkAt=0,blinkEnd=0;
  int look=0;
  void eyes(int x,int y,int h,int w=32){d.fillRoundRect(x,y,w,h,min(h/2,10),MINO_WHITE);}
  void heart(int x,int y,int s){
    d.fillCircle(x-s/2,y,s/2,MINO_WHITE);d.fillCircle(x+s/2,y,s/2,MINO_WHITE);
    d.fillTriangle(x-s,y,x+s,y,x,y+s+4,MINO_WHITE);
  }
  void arc(int x,int y,bool happy){
    for(int i=-13;i<=13;i++){
      int yy=y+(happy?1:-1)*(i*i/19);
      d.fillCircle(x+i,yy,2,MINO_WHITE);
    }
  }
 public:
  bool begin(){
    Wire.begin(Config::SDA,Config::SCL);Wire.setClock(100000);
    uint8_t addr=0;
    for(uint8_t a: {Config::OLED_ADDR,uint8_t(Config::OLED_ADDR==0x3C?0x3D:0x3C)}){
      Wire.beginTransmission(a);if(Wire.endTransmission()==0){addr=a;break;}
    }
    if(!addr){Serial.println("OLED I2C address not detected");return false;}
#if MINO_OLED_SH1106
    ok=d.begin(addr,false);
#else
    ok=d.begin(SSD1306_SWITCHCAPVCC,addr,false,false);
#endif
    Wire.setClock(Config::I2C_HZ);
    Serial.printf("OLED %s at 0x%02X init=%d\n",MINO_OLED_SH1106?"SH1106":"SSD1306",addr,ok);
    blinkAt=millis()+2300;return ok;
  }
  void power(bool on){
    if(!ok||on==lit)return;
    lit=on;
#if MINO_OLED_SH1106
    d.oled_command(on?SH110X_DISPLAYON:SH110X_DISPLAYOFF);
#else
    d.ssd1306_command(on?SSD1306_DISPLAYON:SSD1306_DISPLAYOFF);
#endif
  }
  void drawWeather(int t10,int code){
    uint32_t now=millis();if(!ok||!lit||now-last<150)return;last=now;d.clearDisplay();
    if(code==0||code==1){d.drawCircle(24,23,10,MINO_WHITE);for(int i=0;i<8;i++){float a=i*0.785398f;d.drawLine(24+(int)(14*cosf(a)),23+(int)(14*sinf(a)),24+(int)(18*cosf(a)),23+(int)(18*sinf(a)),MINO_WHITE);}}
    else {d.fillCircle(17,21,9,MINO_WHITE);d.fillCircle(30,23,10,MINO_WHITE);d.fillRoundRect(9,23,34,12,5,MINO_WHITE);if(code>=51)for(int i=0;i<3;i++)d.drawLine(14+10*i,39,10+10*i,46,MINO_WHITE);}
    char b[18];snprintf(b,sizeof(b),"%s%d.%dC",t10<0?"-":"",abs(t10)/10,abs(t10)%10);
    d.setTextSize(2);d.setTextColor(MINO_WHITE);d.setCursor(50,15);d.print(b);
    d.setTextSize(1);d.setCursor(57,40);d.print("HAVA");d.display();
  }
  void draw(Mood mood,bool speaking,int bond){
    uint32_t now=millis();if(!ok||!lit||now-last<80)return;last=now;
    if((int32_t)(now-blinkAt)>=0){blinkEnd=now+150;blinkAt=now+random(2600,6400);look=random(-6,7);}
    bool blink=(int32_t)(blinkEnd-now)>0;
    d.clearDisplay();
    if(mood==LOVE){heart(39,26,13);heart(89,26,13);}
    else if(mood==JOY||mood==PLAYFUL){arc(39,25,true);arc(89,25,true);}
    else if(mood==SLEEPY){const int s=int(now/60000%5)-2;arc(39+s,31+s,false);arc(89+s,31+s,false);d.setTextSize(1);d.setTextColor(MINO_WHITE);d.setCursor(108+s,4+s);d.print("Zz");}
    else if(mood==SADNESS){eyes(23,17,29);eyes(73,17,29);d.fillTriangle(23,12,55,12,23,27,MINO_BLACK);d.fillTriangle(73,12,105,12,105,27,MINO_BLACK);}
    else if(mood==AMAZED){eyes(19,9,36,38);eyes(71,9,36,38);}
    else if(mood==WINK){d.fillRoundRect(23,28,32,5,2,MINO_WHITE);eyes(73,13,32);}
    else if(mood==SHY){eyes(25,21,18,28);eyes(75,21,18,28);d.drawLine(7,42,15,38,MINO_WHITE);d.drawLine(113,38,121,42,MINO_WHITE);}
    else if(blink){eyes(23+look,28,4);eyes(73+look,28,4);}
    else {eyes(23+look,13,mood==CURIOUS?23:33);eyes(73+look,13,mood==CURIOUS?36:33);}
    if(speaking){int h=4+(now/90%4)*2;d.fillRoundRect(55,53-h/2,18,h,3,MINO_WHITE);}
    else if(mood==AMAZED)d.drawCircle(64,53,4,MINO_WHITE);
    else if(mood==JOY||mood==LOVE)d.fillCircle(64,54,3,MINO_WHITE);
    else if(mood==SADNESS){d.drawLine(58,55,64,51,MINO_WHITE);d.drawLine(64,51,70,55,MINO_WHITE);}
    if(mood==LISTEN){for(int i=0;i<5;i++){int h=3+(now/90+i*3)%7;d.drawFastVLine(56+i*4,61-h,h,MINO_WHITE);}}
    // three tiny dots reflect learned bond; hide during sleep
    if(mood!=SLEEPY)for(int i=0;i<3;i++)if(bond>=(i+1)*25)d.fillCircle(6+i*5,60,1,MINO_WHITE);
    d.display();
  }
};

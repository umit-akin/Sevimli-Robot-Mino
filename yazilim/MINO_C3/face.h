#pragma once
// OLED surucusu. Ne cizilecegi expr.h icinde; burasi ekrani acar, kare hizini tutar, tamponu gonderir.
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include "config.h"
#include "expr.h"
#if MINO_OLED_SH1106
#include <Adafruit_SH110X.h>
static_assert(SH110X_WHITE==Expr::ON&&SH110X_BLACK==Expr::OFF,"renk degerleri");
#else
#include <Adafruit_SSD1306.h>
static_assert(SSD1306_WHITE==Expr::ON&&SSD1306_BLACK==Expr::OFF,"renk degerleri");
#endif
class Face {
#if MINO_OLED_SH1106
  Adafruit_SH1106G d{128,64,&Wire,-1};
#else
  Adafruit_SSD1306 d{128,64,&Wire,-1};
#endif
  bool ok=false,lit=true,linked=false,clockMode=false;
  uint32_t clockKey=0;
  uint32_t last=0;
  Expr::Animator anim;
  Mood presented=NEUTRAL;
  void contrast(bool clock){
    if(clock==clockMode)return;
    clockMode=clock;
#if MINO_OLED_SH1106
    d.oled_command(0x81);d.oled_command(clock?0x20:0x80);
#else
    d.ssd1306_command(0x81);d.ssd1306_command(clock?0x20:0xCF);
#endif
  }
  void present(Mood mood,bool clock=false){contrast(clock);d.display();presented=mood;}
  bool frame(uint32_t now,uint32_t every){if(!ok||!lit||now-last<every)return false;last=now;d.clearDisplay();return true;}
 public:
  const uint8_t* buffer(){return ok?d.getBuffer():nullptr;}      // uygulamaya giden goruntu, ekrana gidenin aynisidir
  Mood shownMood()const{return presented;}                    // OLED'e gonderilmis son kare
  void setLinked(bool on){linked=on;}                            // sag altta kucuk baglanti simgesi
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
    if(ok){d.clearDisplay();d.display();}                     // kutuphane logosu yerine bos ekran; ilk goruntu Mino'nun gozleri
    return ok;
  }
  void power(bool on){
    if(!ok||on==lit)return;
    if(on){d.clearDisplay();present(NEUTRAL);}                     // eski kare bir an bile gorunmesin
    lit=on;
#if MINO_OLED_SH1106
    d.oled_command(on?SH110X_DISPLAYON:SH110X_DISPLAYOFF);
#else
    d.ssd1306_command(on?SSD1306_DISPLAYON:SSD1306_DISPLAYOFF);
#endif
    if(!on){d.clearDisplay();presented=SLEEPY;}                                  // uygulamadaki goruntu de kararsin
  }
  void clock(bool known,uint16_t minute,uint32_t slot){
    // Dusuk kontrast + dakika basina 1-4 piksel kaydirma; saat kadar az piksel yakar.
    const uint32_t key=(known?minute:1440u)*16u+(slot%16u);
    if(!ok||!lit||(clockMode&&key==clockKey))return;
    clockKey=key;last=millis();d.clearDisplay();
    char b[6]="--:--";
    if(known){const unsigned h=minute/60,m=minute%60;b[0]='0'+h/10;b[1]='0'+h%10;b[3]='0'+m/10;b[4]='0'+m%10;}
    Expr::centered(d,64+int(slot%4)*2-3,18+int(slot/4%4)*2,b,3);
    present(SLEEPY,true);
  }
  void drawWeather(int t10,int code){
    if(!frame(millis(),150))return;
    if(code==0||code==1){d.drawCircle(24,23,10,Expr::ON);for(int i=0;i<8;i++){float a=i*0.785398f;d.drawLine(24+(int)(14*cosf(a)),23+(int)(14*sinf(a)),24+(int)(18*cosf(a)),23+(int)(18*sinf(a)),Expr::ON);}}
    else {d.fillCircle(17,21,9,Expr::ON);d.fillCircle(30,23,10,Expr::ON);d.fillRoundRect(9,23,34,12,5,Expr::ON);if(code>=51)for(int i=0;i<3;i++)d.drawLine(14+10*i,39,10+10*i,46,Expr::ON);}
    char b[18];snprintf(b,sizeof(b),"%s%d.%dC",t10<0?"-":"",abs(t10)/10,abs(t10)%10);
    Expr::text(d,50,15,b,2);Expr::text(d,57,40,"HAVA",1);if(linked)Expr::linkIcon(d,millis());present(CURIOUS);
  }
  void draw(Mood mood,const Expr::Opts& o,const char* label=nullptr,uint32_t every=Config::FRAME_MS){
    const uint32_t now=millis();if(!frame(now,every))return;
    anim.step(now,mood,o);anim.render(d,now,o);
    if(label){d.fillRect(0,0,128,12,Expr::OFF);Expr::fitCentered(d,0,128,3,label,1);}
    if(linked)Expr::linkIcon(d,now);
    present(anim.mood());
  }
  void card(const Expr::Card& c){const uint32_t now=millis();if(!frame(now,Config::FRAME_MS))return;Expr::card(d,c,now,linked);if(linked)Expr::linkIcon(d,now);present(c.eyes);}
  void link(uint32_t t){if(!frame(millis(),50))return;Expr::linkCard(d,t);present(JOY);}
  void bye(uint32_t t){if(!frame(millis(),40))return;Expr::bye(d,t);present(t<Expr::BYE_WAVE?SADNESS:SLEEPY);}
};

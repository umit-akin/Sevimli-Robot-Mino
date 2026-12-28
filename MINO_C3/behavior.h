#pragma once
#include <Arduino.h>
#include "config.h"
#include "model.h"
#include "neck.h"

#if MINO_V04 && MINO_NECK_ARMED && !ARDUINO_USB_CDC_ON_BOOT
#error Enable native USB CDC on boot before arming the v0.4 neck. GPIO20 is also UART0 RX.
#endif

struct Profile {
  uint16_t version=1;
  uint8_t bond=25,volume=35,playful=1;
  uint8_t extra1=KWS::HEART,extra2=KWS::DANCE;
  uint16_t vad=Config::VAD_RMS;
  uint32_t interactions=0,touches=0;
  char name[21]="Owner";
};
enum Gesture {STILL,NOD,SHAKE,LOOK,DANCE_MOVE,TILT_MOVE,NECK_JOG};
class Motion {
  bool panOK=false, tiltOK=false;
  int pan=90,tilt=90,panTarget=90,tiltTarget=90,jogPitch=0,jogYaw=0;
  uint32_t last=0,gestureStart=0,settled=0,noiseUntil=0;
  uint32_t buzzUntil=0;
  Gesture active=STILL;
  static int step(int a,int b){return a<b?min(a+2,b):max(a-2,b);}
  void write(int pin,int angle,bool reverse){
    if(reverse)angle=180-angle;
    const int us=Config::PULSE_MIN+(Config::PULSE_MAX-Config::PULSE_MIN)*angle/180;
    ledcWrite(pin,uint32_t(us)*((1u<<Config::PWM_BITS)-1)*Config::PWM_FREQ/1000000u);
  }
  void apply(){
    if(Config::DIFFERENTIAL){
      if(!panOK||!tiltOK)return;
      Neck::Angles a=Neck::mix(tilt-90,pan-90);
      write(Config::PAN,Neck::servoAngle(Config::LEFT_CENTER,Config::LEFT_SIGN,a.left),false);
      write(Config::TILT,Neck::servoAngle(Config::RIGHT_CENTER,Config::RIGHT_SIGN,a.right),false);
    }else{
      if(panOK)write(Config::PAN,pan,Config::PAN_REVERSE);
      if(tiltOK)write(Config::TILT,tilt,Config::TILT_REVERSE);
    }
  }
 public:
  bool ready()const{return panOK&&tiltOK;}
  bool jog(int p,int y){
    if(!Config::DIFFERENTIAL||!ready()||!Neck::validJog(p,y))return false;
    jogPitch=p;jogYaw=y;gesture(NECK_JOG);return true;
  }
  void begin(){
    pinMode(Config::HAPTIC,OUTPUT);digitalWrite(Config::HAPTIC,LOW);
    if(Config::ENABLE_SERVOS){
      panOK=ledcAttach(Config::PAN,Config::PWM_FREQ,Config::PWM_BITS);
      tiltOK=ledcAttach(Config::TILT,Config::PWM_FREQ,Config::PWM_BITS);
      if(Config::DIFFERENTIAL&&(!panOK||!tiltOK)){
        if(panOK){ledcWrite(Config::PAN,0);ledcDetach(Config::PAN);}
        if(tiltOK){ledcWrite(Config::TILT,0);ledcDetach(Config::TILT);}
        panOK=tiltOK=false;Serial.println("Differential locked: both PWM channels required");return;
      }
      apply();
      settled=millis()+400;noiseUntil=settled+Config::QUIET_MS;
      if(!panOK||!tiltOK)Serial.println("Servo PWM attach failed");
    }
  }
  void gesture(Gesture g){
    if(!panOK&&!tiltOK)return;
    active=g;gestureStart=millis();settled=0;
  }
  void buzz(uint16_t ms){
    if(!Config::ENABLE_HAPTIC||!ms)return;
    ms=min(ms,(uint16_t)250);buzzUntil=millis()+ms;digitalWrite(Config::HAPTIC,HIGH);
  }
  void stop(){
    active=STILL;panTarget=tiltTarget=90;settled=millis()+350;noiseUntil=millis()+Config::QUIET_MS;
    buzzUntil=0;digitalWrite(Config::HAPTIC,LOW);
  }
  bool center(){
    if(Config::DIFFERENTIAL&&!ready())return false;
    stop();
    // Reissue the calibrated center if idle PWM was cut at this position.
    if(Config::DIFFERENTIAL&&pan==90&&tilt==90)apply();
    return true;
  }
  bool noisy()const{
    uint32_t n=millis();
    return (Config::ENABLE_SERVOS&&(active!=STILL||pan!=panTarget||tilt!=tiltTarget))||(int32_t)(noiseUntil-n)>0||
      (buzzUntil&&(int32_t)(buzzUntil-n)>0);
  }
  void tick(){
    uint32_t n=millis();
    if(buzzUntil&&(int32_t)(n-buzzUntil)>=0){digitalWrite(Config::HAPTIC,LOW);buzzUntil=0;noiseUntil=n+Config::QUIET_MS;}
    if(n-last<20)return;
    last=n;
    uint32_t t=n-gestureStart;
    panTarget=tiltTarget=90;
    switch(active){
      case NOD: if(t<280)tiltTarget=101;else if(t<560)tiltTarget=79;else if(t>850)active=STILL;break;
      case SHAKE: if(t<300)panTarget=75;else if(t<600)panTarget=105;else if(t>920)active=STILL;break;
      case LOOK: if(t<600)panTarget=105;else if(t<1200)panTarget=77;else if(t>1500)active=STILL;break;
      case DANCE_MOVE: if(t<1800){panTarget=(t/300%2)?104:76;tiltTarget=(t/300%2)?80:100;}else if(t>2150)active=STILL;break;
      case TILT_MOVE: if(t<900)tiltTarget=80;else if(t>1250)active=STILL;break;
      case NECK_JOG: if(t<900){tiltTarget=90+jogPitch;panTarget=90+jogYaw;}else if(t>1250)active=STILL;break;
      case STILL:break;
    }
    panTarget=constrain(panTarget,Config::DIFFERENTIAL?90-Neck::YAW_LIMIT:Config::PAN_MIN,Config::DIFFERENTIAL?90+Neck::YAW_LIMIT:Config::PAN_MAX);
    tiltTarget=constrain(tiltTarget,Config::DIFFERENTIAL?90-Neck::PITCH_LIMIT:Config::TILT_MIN,Config::DIFFERENTIAL?90+Neck::PITCH_LIMIT:Config::TILT_MAX);
    bool moving=pan!=panTarget||tilt!=tiltTarget||active!=STILL;
    if(moving){
      pan=step(pan,panTarget);tilt=step(tilt,tiltTarget);
      apply();
      settled=n+350;noiseUntil=n+Config::QUIET_MS;
    }else if(settled&&(int32_t)(n-settled)>=0){
      if(panOK)ledcWrite(Config::PAN,0);
      if(tiltOK)ledcWrite(Config::TILT,0);
      settled=0;
    }
  }
};
class Touch {
  bool raw=false,stable=false,longSent=false;
  uint32_t changed=0,down=0,up=0;
  uint8_t taps=0;
 public:
  void begin(){pinMode(Config::TOUCH,INPUT);raw=stable=(digitalRead(Config::TOUCH)==Config::TOUCH_ACTIVE_HIGH);changed=down=millis();}
  // 1 single, 2 double/multiple, 3 long
  int tick(){
    uint32_t n=millis();bool r=(digitalRead(Config::TOUCH)==Config::TOUCH_ACTIVE_HIGH);
    if(r!=raw){raw=r;changed=n;}
    if(stable!=raw&&n-changed>=40){
      stable=raw;
      if(stable){down=n;longSent=false;}
      else if(!longSent){if(taps<2)taps++;up=n;}
    }
    if(stable&&!longSent&&n-down>=850){taps=0;longSent=true;return 3;}
    if(!stable&&taps&&n-up>=320){int v=taps;taps=0;return v;}
    return 0;
  }
};

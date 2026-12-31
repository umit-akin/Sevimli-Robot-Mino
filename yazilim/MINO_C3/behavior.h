#pragma once
#include <Arduino.h>
#include "config.h"
#include "model.h"
#include "neck.h"

// GPIO20/21 ayni zamanda UART0'dir. Seri port USB'ye alinmadan bu pinler surulmemeli.
#if (MINO_NECK_ARMED >= 2 || MINO_HAPTIC) && !ARDUINO_USB_CDC_ON_BOOT
#error "Tilt servosu veya titresim icin Araclar > USB CDC On Boot: Enabled secilmeli (GPIO20/21 UART0 ile ortak)"
#endif

struct Profile {
  uint16_t version=1;
  uint8_t bond=25,volume=35,playful=1;
  uint8_t extra1=KWS::HEART,extra2=KWS::DANCE;
  uint16_t vad=Config::VAD_RMS;
  uint32_t interactions=0,touches=0;
  char name[21]="Owner";
};
enum Gesture {STILL,NOD,SHAKE,LOOK,TILT_MOVE,NECK_JOG,POSE};   // POSE: hedefi dans veya sahne verir
class Motion {
  bool panOK=false,tiltOK=false;
  Neck::Axis pan,tilt;
  int panTarget=0,tiltTarget=0,jogPitch=0,jogYaw=0,posePan=0,poseTilt=0;   // hedefler derece
  uint32_t last=0,gestureStart=0,settled=0,noiseUntil=0,buzzUntil=0,poseAt=0;
  Gesture active=STILL;
  bool buzzActive=false,buzzHigh=false,buzzUsed=false;
  uint8_t buzzRemaining=0;
  uint16_t buzzOnMs=0,buzzGapMs=0;
  uint32_t lastBuzz=0;
  void cancelBuzz(){buzzActive=buzzHigh=false;buzzRemaining=0;if(Config::ENABLE_HAPTIC)digitalWrite(Config::HAPTIC,LOW);}
  void apply(){
    if(panOK)ledcWrite(Config::PAN,Neck::duty(Neck::pulse(pan.pos,Config::PAN_US10_PER_DEG,Config::PAN_TRIM_US,Config::PAN_REVERSE)));
    if(tiltOK)ledcWrite(Config::TILT,Neck::duty(Neck::pulse(tilt.pos,Config::TILT_US10_PER_DEG,Config::TILT_TRIM_US,Config::TILT_REVERSE)));
  }
  void release(){
    if(panOK)ledcWrite(Config::PAN,0);
    if(tiltOK)ledcWrite(Config::TILT,0);
  }
 public:
  int8_t panHalf()const{return int8_t(panOK?pan.pos/50:0);}     // basin o anki konumu, yarim derece
  int8_t tiltHalf()const{return int8_t(tiltOK?tilt.pos/50:0);}
  bool panReady()const{return panOK;}
  bool tiltReady()const{return tiltOK;}
  bool ready()const{return panOK||tiltOK;}
  // Kapali eksene jog verilmez; boylece "oynamadi" ile "kapali" karismaz.
  bool jog(int p,int y){
    if(!Neck::validJog(p,y)||(p&&!tiltOK)||(y&&!panOK)||(!p&&!y))return false;
    jogPitch=p;jogYaw=y;gesture(NECK_JOG);return true;
  }
  void begin(){
    if(Config::ENABLE_HAPTIC){pinMode(Config::HAPTIC,OUTPUT);digitalWrite(Config::HAPTIC,LOW);}
    if(!Config::PAN_ARMED)return;
    panOK=ledcAttach(Config::PAN,Config::PWM_FREQ,Config::PWM_BITS);
    if(panOK&&Config::TILT_ARMED){
      apply();delay(300);   // iki servonun kalkis akimi ust uste binmesin
      tiltOK=ledcAttach(Config::TILT,Config::PWM_FREQ,Config::PWM_BITS);
    }
    if(!panOK||(Config::TILT_ARMED&&!tiltOK)){
      if(panOK){ledcWrite(Config::PAN,0);ledcDetach(Config::PAN);}
      panOK=tiltOK=false;Serial.println("Boyun kilitli: PWM kanali acilamadi");return;
    }
    apply();
    settled=millis()+400;noiseUntil=settled+Config::QUIET_MS;
  }
  void gesture(Gesture g){
    if(!ready())return;
    if(!tiltOK&&(g==NOD||g==TILT_MOVE))return;   // yalniz pan asamasinda bas sallama yok
    active=g;gestureStart=millis();settled=0;
  }
  // Dans ve sahneler her turda cagirir. Cagri kesilirse bas 1 sn sonra kendiliginden ortaya doner.
  void pose(int p,int t){
    if(!ready())return;
    posePan=p;poseTilt=t;poseAt=millis();if(active!=POSE){active=POSE;settled=0;}
  }
  void endPose(){if(active==POSE)active=STILL;}
  // Ortak EN: iki MX1508 kanali ayni anda. En fazla 3 darbe, arada dinlenme.
  void buzzPattern(uint8_t count,uint16_t ms,uint16_t gap=120){
    const uint32_t n=millis();
    if(!Config::ENABLE_HAPTIC||!count||!ms||buzzActive||(buzzUsed&&n-lastBuzz<1600u))return;
    buzzUsed=true;lastBuzz=n;buzzRemaining=min(count,uint8_t(3));
    buzzOnMs=min(ms,uint16_t(250));buzzGapMs=min(max(gap,uint16_t(100)),uint16_t(300));
    buzzActive=buzzHigh=true;buzzUntil=n+buzzOnMs;digitalWrite(Config::HAPTIC,HIGH);
  }
  void buzz(uint16_t ms){buzzPattern(1,ms);}
  void stop(){
    active=STILL;panTarget=tiltTarget=0;settled=millis()+350;noiseUntil=millis()+Config::QUIET_MS;
    cancelBuzz();
  }
  void suspend(){stop();release();}
  bool center(){
    if(!ready())return false;
    stop();
    // Bosta PWM kesilmis olabilir; merkezdeyken de darbeyi yeniden ver.
    if(pan.still(0)&&tilt.still(0))apply();
    return true;
  }
  bool noisy()const{
    const uint32_t n=millis();
    return (ready()&&(active!=STILL||!pan.still(panTarget*100)||!tilt.still(tiltTarget*100)))||
      (int32_t)(noiseUntil-n)>0||buzzActive;
  }
  void tick(){
    const uint32_t n=millis();
    if(buzzActive&&(int32_t)(n-buzzUntil)>=0){
      if(buzzHigh){
        digitalWrite(Config::HAPTIC,LOW);buzzHigh=false;noiseUntil=n+Config::QUIET_MS;
        if(--buzzRemaining)buzzUntil=n+buzzGapMs;else buzzActive=false;
      }else {buzzHigh=true;digitalWrite(Config::HAPTIC,HIGH);buzzUntil=n+buzzOnMs;}
    }
    if(!ready()||n-last<(uint32_t)Neck::TICK_MS)return;
    // Ekran cizimi ve ses dongusu 20 ms'yi asabiliyor. Kacan adimlar (en cok 2) telafi edilir;
    // yoksa bas yavaslar ve dans adimlarina yetisemez.
    int turns=int((n-last)/Neck::TICK_MS);
    if(turns>3){turns=1;last=n;}else last+=uint32_t(turns*Neck::TICK_MS);
    const uint32_t t=n-gestureStart;
    panTarget=tiltTarget=0;
    switch(active){
      case NOD: if(t<300)tiltTarget=8;else if(t<650)tiltTarget=-8;else if(t>950)active=STILL;break;
      case SHAKE: if(t<350)panTarget=-15;else if(t<800)panTarget=15;else if(t>1150)active=STILL;break;
      case LOOK: if(t<700)panTarget=18;else if(t<1500)panTarget=-16;else if(t>1900)active=STILL;break;
      case TILT_MOVE: if(t<900)tiltTarget=-8;else if(t>1250)active=STILL;break;
      case NECK_JOG: if(t<1500){tiltTarget=jogPitch;panTarget=jogYaw;}else if(t>1900)active=STILL;break;
      case POSE: if(n-poseAt>1000)active=STILL;else {panTarget=posePan;tiltTarget=poseTilt;}break;
      case STILL:break;
    }
    panTarget=panOK?Neck::clamp(panTarget,-Config::PAN_LIMIT,Config::PAN_LIMIT):0;
    tiltTarget=tiltOK?Neck::clamp(tiltTarget,-Config::TILT_LIMIT,Config::TILT_LIMIT):0;
    if(active!=STILL||!pan.still(panTarget*100)||!tilt.still(tiltTarget*100)){
      for(;turns>0;turns--){pan.follow(panTarget*100);tilt.follow(tiltTarget*100);}
      apply();
      settled=n+350;noiseUntil=n+Config::QUIET_MS;
    }else if(settled&&(int32_t)(n-settled)>=0){release();settled=0;}   // titreme ve isinma olmasin
  }
};
class Touch {
  bool raw=false,stable=false,longSent=false;
  uint32_t changed=0,down=0,up=0;
  uint8_t taps=0;bool offSent=false;
  static bool sample(){return digitalRead(Config::TOUCH)==(Config::TOUCH_ACTIVE_HIGH?HIGH:LOW);}
 public:
  // Ic direnc: bas kablosu cikikken pin havada kalip sahte dokunma uretmesin.
  void begin(){pinMode(Config::TOUCH,Config::TOUCH_ACTIVE_HIGH?INPUT_PULLDOWN:INPUT_PULLUP);raw=stable=sample();longSent=offSent=stable;changed=down=millis();}
  // Parmak kac ms'dir basili; uzun basma esigi gecilmediyse veya kapanis verildiyse 0
  uint32_t held(uint32_t now)const{return stable&&longSent&&!offSent?now-down:0;}
  // 1 tek, 2 cift, 3 uzun (birakinca), 4 uc ve fazlasi, 5 cok uzun (basiliyken), 6 eslestirme (5-8 sn birakinca)
  int tick(){
    const uint32_t n=millis();const bool r=sample();
    if(r!=raw){raw=r;changed=n;}
    if(stable!=raw&&n-changed>=40){
      stable=raw;
      if(stable){down=n;longSent=offSent=false;}
      else if(!longSent){if(taps<3)taps++;up=n;}
      else if(!offSent){offSent=true;return n-down>=Config::HOLD_PAIR_MS?6:3;}              // uyku, parmak kalkinca; tutmaya devam eden kapatir
    }
    if(stable&&!longSent&&n-down>=Config::HOLD_SLEEP_MS){taps=0;longSent=true;}
    if(stable&&longSent&&!offSent&&n-down>=Config::HOLD_OFF_MS){offSent=true;return 5;}
    if(!stable&&taps&&n-up>=320){int v=taps==3?4:taps;taps=0;return v;}
    return 0;
  }
};

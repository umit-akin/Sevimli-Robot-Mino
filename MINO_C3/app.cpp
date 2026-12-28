#include <Arduino.h>
#include <Preferences.h>
#include "config.h"
#include "model.h"
#include "factory_model.h"
#include "audio.h"
#include "face.h"
#include "behavior.h"
#include "pet.h"
#include "network.h"

Preferences prefs;
bool nvsOK=false,profileDirty=false,rmsLog=false;
Profile profile;
KWS::Prototype proto[KWS::CLASSES];
KWS::Features features;
Audio audio;
Face face;
Motion motion;
Touch touch;
Pet pet; MinoNetwork network;
bool petDirty=false;uint32_t weatherUntil=0;int weatherTemp=0,weatherCode=0;
int16_t clip[KWS::SAMPLES], block[Config::BLOCK], pre[Config::BLOCK*2];
int8_t fv[KWS::DIM];
int captureLen=0,preLen=0,teaching=-1;
uint32_t teachStart=0,nextVoice=0,lastRms=0,lastSave=0,lastActivity=0,
  moodUntil=0,nextIdle=0,quietBlocks=0;
bool armed=false,sleeping=false,muted=false;
Mood mood=NEUTRAL;
char input[100];uint8_t inputLen=0;bool inputOverflow=false;

void keyFor(int i,char* key){snprintf(key,8,"p%02d",i);}
void loadData(){
  loadFactory(proto);
  nvsOK=prefs.begin("mino1",false);
  if(!nvsOK){Serial.println("NVS not available; learning is RAM-only.");return;}
  Profile stored;
  if(prefs.getBytesLength("profile")==sizeof(Profile)&&prefs.getBytes("profile",&stored,sizeof(stored))==sizeof(stored)&&stored.version==1){
    stored.name[20]=0;
    if(stored.bond<=100&&stored.volume<=100&&stored.vad>=20&&stored.vad<=3000&&stored.playful<=1&&
       stored.extra1>=1&&stored.extra1<=KWS::STOP&&stored.extra2>=1&&stored.extra2<=KWS::STOP)profile=stored;
  }
  PetState storedPet;
  if(prefs.getBytesLength("pet")==sizeof(storedPet)&&prefs.getBytes("pet",&storedPet,sizeof(storedPet))==sizeof(storedPet)&&storedPet.version==3&&storedPet.food<=100&&storedPet.energy<=100&&storedPet.wins<=999&&storedPet.rounds<=999&&storedPet.online<=1&&memchr(storedPet.robotName,0,sizeof(storedPet.robotName)))pet.s=storedPet;
  for(int i=0;i<KWS::CLASSES;i++){char k[8];keyFor(i,k);
    KWS::Prototype p;
    if(prefs.getBytesLength(k)==sizeof(p)&&prefs.getBytes(k,&p,sizeof(p))==sizeof(p)&&p.count<=32)proto[i]=p;
  }
}
void saveProfile(){
  if(nvsOK&&profileDirty){
    if(prefs.putBytes("profile",&profile,sizeof(profile))==sizeof(profile))profileDirty=false;
    else Serial.println("NVS profile save failed");
  }
  if(nvsOK&&petDirty){if(prefs.putBytes("pet",&pet.s,sizeof(pet.s))==sizeof(pet.s))petDirty=false;else Serial.println("Pet save failed");}
  lastSave=millis();
}
void saveProto(int i){
  char k[8];keyFor(i,k);
  if(!nvsOK||prefs.putBytes(k,&proto[i],sizeof(proto[i]))!=sizeof(proto[i]))Serial.println("WARNING: example not persisted.");
}
void changeBond(int v){
  profile.bond=constrain(int(profile.bond)+v,0,100);
  profileDirty=true;
}
void resetCapture(){captureLen=preLen=0;armed=false;quietBlocks=0;}
void setMood(Mood m,uint32_t ms=2200){mood=m;moodUntil=millis()+ms;}
void react(int label,bool count=true){
  if(label<1||label>=KWS::CLASSES)return;
  if(teaching>=0){Serial.println("Teach active; cancel first");return;}
  int action=label;
  if(label==KWS::HEY)action=KWS::WAKE;
  if(label==KWS::EXTRA1)action=profile.extra1;
  if(label==KWS::EXTRA2)action=profile.extra2;
  if(count){profile.interactions++;profileDirty=true;}
  lastActivity=millis();resetCapture();nextVoice=millis()+Config::QUIET_MS;
  if(action!=KWS::SLEEP)sleeping=false;
  switch(action){
    case KWS::HELLO: setMood(JOY);motion.gesture(NOD);changeBond(1);break;
    case KWS::WINK: setMood(WINK,1200);motion.gesture(TILT_MOVE);break;
    case KWS::HAPPY: setMood(JOY);motion.buzz(90);motion.gesture(NOD);break;
    case KWS::SAD: setMood(SADNESS);motion.gesture(TILT_MOVE);break;
    case KWS::SURPRISE: setMood(AMAZED);motion.buzz(100);break;
    case KWS::SLEEP: sleeping=true;setMood(SLEEPY);motion.stop();break;
    case KWS::WAKE: setMood(AMAZED);motion.gesture(NOD);break;
    case KWS::DANCE: setMood(PLAYFUL,2800);motion.gesture(DANCE_MOVE);motion.buzz(130);break;
    case KWS::HEART: setMood(LOVE,2800);motion.gesture(TILT_MOVE);changeBond(1);break;
    case KWS::STATUS: setMood(profile.bond>=55?JOY:CURIOUS);motion.gesture(LOOK);break;
    case KWS::REWARD: setMood(LOVE);changeBond(5);motion.buzz(100);motion.gesture(NOD);break;
    case KWS::STOP: audio.cancel();motion.stop();setMood(SHY);changeBond(-1);return;
    default:break;
  }
  if(!muted)audio.play((label==KWS::EXTRA1||label==KWS::EXTRA2)&&voiceClips[label].len?label:action);
  Serial.printf("Action: %s | bond=%u\n",KWS::names[action],profile.bond);
}
void onTouch(int t,bool virtualTouch=false){
  if(teaching>=0)return; // training remains deterministic
  lastActivity=millis();profile.touches++;profileDirty=true;
  if(!virtualTouch&&t!=3){pet.s.pets++;petDirty=true;}
  resetCapture();nextVoice=millis()+Config::QUIET_MS;
  if(sleeping){react(KWS::WAKE);return;}
  if(t==3){react(KWS::SLEEP);return;}
  changeBond(t==2?3:1);
  setMood(t==2?LOVE:JOY);motion.gesture(t==2?NOD:TILT_MOVE);motion.buzz(t==2?150:65);
  if(!muted)audio.play(t==2?16:15);
}
uint32_t rms(const int16_t* p,int n){
  uint64_t sum=0;for(int i=0;i<n;i++){int32_t v=p[i];sum+=uint64_t(v*v);}return n?(uint32_t)sqrtf(float(sum/n)):0;
}
void processCapture(){
  const uint32_t level=rms(clip,KWS::SAMPLES);
  int clipped=0;for(int i=0;i<KWS::SAMPLES;i++)if(clip[i]>=32760||clip[i]<=-32760)clipped++;
  resetCapture();nextVoice=millis()+700;
  if(level<Config::MIN_VOICE_RMS||clipped>Config::MAX_CLIPPED){
    Serial.printf("Sample rejected: rms=%lu clipping=%d\n",(unsigned long)level,clipped);return;
  }
  features.extract(clip,fv);nextVoice=millis()+Config::QUIET_MS;
  if(teaching>=0){
    int c=teaching;
    KWS::learn(proto[c],fv);saveProto(c);teaching=-1;
    setMood(JOY,1200);audio.refreshRx();
    Serial.printf("Learned %s: %u examples. Repeat teach command.\n",KWS::names[c],proto[c].count);
    return;
  }
  KWS::Match m=KWS::predict(proto,fv,Config::MIN_SCORE,Config::MIN_MARGIN,Config::MIN_EXAMPLES);
  Serial.printf("KWS label=%s score=%.3f margin=%.3f\n",m.label<0?"reject":KWS::names[m.label],m.score,m.margin);
  if(m.label>0&&(!sleeping||m.label==KWS::HEY))react(m.label);
  else audio.refreshRx();
}
void listenBlock(){
  if(audio.playing()){audio.tick();resetCapture();nextVoice=millis()+Config::QUIET_MS;return;}
  if(!audio.listening()){delay(3);return;}
  int n=audio.read(block);if(!n)return;
  uint32_t level=rms(block,n),now=millis();
  if(rmsLog&&now-lastRms>=250){lastRms=now;Serial.printf("mic rms=%lu\n",(unsigned long)level);}
  if(motion.noisy()||(int32_t)(now-nextVoice)<0){resetCapture();return;}
  if(captureLen){
    int take=min(n,KWS::SAMPLES-captureLen);memcpy(clip+captureLen,block,take*2);captureLen+=take;
    if(captureLen==KWS::SAMPLES)processCapture();
    return;
  }
  if(level<profile.vad){
    if(quietBlocks<20)quietBlocks++;
    if(quietBlocks>=3)armed=true;
  }else if(armed){
    // Include 32 ms of previous audio. Fixed-length utterance, triggered on onset.
    memcpy(clip,pre,preLen*2);memcpy(clip+preLen,block,n*2);captureLen=preLen+n;armed=false;
    return;
  }else quietBlocks=0;
  const int cap=Config::BLOCK*2;
  if(preLen+n>cap){int drop=preLen+n-cap;memmove(pre,pre+drop,(preLen-drop)*2);preLen-=drop;}
  memcpy(pre+preLen,block,n*2);preLen+=n;
}
void stats(){
  Serial.printf("Owner=%s bond=%u volume=%u mode=%s interactions=%lu touches=%lu VAD=%u heap=%lu minheap=%lu\n",
    profile.name,profile.bond,profile.volume,profile.playful?"play":"calm",(unsigned long)profile.interactions,
    (unsigned long)profile.touches,profile.vad,(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getMinFreeHeap());
  for(int i=0;i<KWS::CLASSES;i++)Serial.printf("%s:%u ",KWS::names[i],proto[i].count);
  Serial.println();
}
void help(){
  Serial.println("MINO C3 | help, stats, rms, cmd LABEL, teach LABEL, cancel, forget LABEL,");
  Serial.println("owner ASCII, volume 0..100, vad 20..3000, mode calm|play, map ozel1 LABEL,");
  Serial.println("map ozel2 LABEL, name ROBOT, save, mute, unmute, reset YES");
  Serial.println("neck status | neck center | neck jog P Y (local USB only, V04 armed)");
  Serial.println("reset YES also forgets Wi-Fi and stops BLE; reboot after reset.");
  Serial.println("LABEL: unknown merhaba gozkirp gulumse uzul sasir uyu uyan dans kalp nasilsin aferin dur ozel1 ozel2 hey");
}
bool parseNumber(const char* s,int& value){
  char* end;long v=strtol(s,&end,10);if(end==s||*end||v<-100000||v>100000)return false;value=int(v);return true;
}
void phoneCommand(const char* s,bool authorizedSettings=true);
void command(char* s){
  char* a=strchr(s,' ');if(a){*a++=0;while(*a==' ')a++;}else a=s+strlen(s);
  int c=KWS::find(a),v=0;
  if(!strcmp(s,"help"))help();
  else if(!strcmp(s,"stats"))stats();
  else if(!strcmp(s,"neck")){
    if(!strcmp(a,"status"))Serial.printf("Differential=%d armed=%d PWM both ready=%d limits pitch=%d yaw=%d\n",Config::DIFFERENTIAL,Config::ENABLE_SERVOS,motion.ready(),Neck::PITCH_LIMIT,Neck::YAW_LIMIT);
    else if(!strcmp(a,"center")){
      if(!motion.center())Serial.println("Neck center rejected: both PWM channels must be ready");
    }
    else if(!strncmp(a,"jog ",4)){
      // Local serial only, no remote jog. Limit range and reject trailing data.
      char* b=strchr(a+4,' ');int p,y;
      if(!b){Serial.println("neck jog P Y");return;}
      *b++=0;while(*b==' ')b++;
      if(teaching>=0||!parseNumber(a+4,p)||!parseNumber(b,y)||!motion.jog(p,y))Serial.println("Neck jog rejected: mode, calibration, teaching or range");
      else {resetCapture();nextVoice=millis()+1500;Serial.println("Jog started; automatic return to center");}
    }else Serial.println("neck status | neck center | neck jog P Y");
  }
  else if(!strcmp(s,"rms")){rmsLog=!rmsLog;Serial.println(rmsLog?"RMS ON":"RMS OFF");}
  else if(!strcmp(s,"cmd")&&c>0)react(c);
  else if(!strcmp(s,"teach")&&c>=0){
    if(!audio.listening()&&!audio.playing()){Serial.println("Microphone unavailable");return;}
    audio.cancel();motion.stop();resetCapture();teaching=c;teachStart=millis();nextVoice=teachStart+900;sleeping=false;
    setMood(LISTEN,15000);Serial.println("Wait 1 second, then speak once (under ~1 sec). Timeout 15 seconds.");
  }
  else if(!strcmp(s,"cancel")){teaching=-1;resetCapture();setMood(NEUTRAL);}
  else if(!strcmp(s,"forget")&&c>=0){memset(&proto[c],0,sizeof(proto[c]));saveProto(c);Serial.println("Class erased");}
  else if(!strcmp(s,"owner")&&*a&&Protocol::validName(a)){strncpy(profile.name,a,sizeof(profile.name));profile.name[20]=0;profileDirty=true;saveProfile();}
  else if(!strcmp(s,"volume")&&parseNumber(a,v)&&v>=0&&v<=100){profile.volume=v;audio.setVolume(v);profileDirty=true;saveProfile();}
  else if(!strcmp(s,"vad")&&parseNumber(a,v)&&v>=20&&v<=3000){profile.vad=v;resetCapture();profileDirty=true;saveProfile();}
  else if(!strcmp(s,"mode")&&(!strcmp(a,"calm")||!strcmp(a,"play"))){profile.playful=!strcmp(a,"play");profileDirty=true;saveProfile();}
  else if(!strcmp(s,"map")){
    char* b=strchr(a,' ');if(!b){Serial.println("map ozel1 kalp");return;}
    *b++=0;while(*b==' ')b++;int custom=KWS::find(a),action=KWS::find(b);
    if((custom==KWS::EXTRA1||custom==KWS::EXTRA2)&&action>0&&action<=KWS::STOP){
      if(custom==KWS::EXTRA1)profile.extra1=action;else profile.extra2=action;
      profileDirty=true;saveProfile();Serial.println("Mapping saved");
    }else Serial.println("Invalid map");
  }
  else if(!strcmp(s,"mute")){muted=true;audio.cancel();}
  else if(!strcmp(s,"unmute"))muted=false;
  else if(!strcmp(s,"save"))saveProfile();
  else if(!strcmp(s,"phone"))phoneCommand(a);
  else if(!strcmp(s,"name")&&strlen(a)<=20){char msg[32];snprintf(msg,sizeof(msg),"name %s",a);phoneCommand(msg);}
  else if(!strcmp(s,"ble")&&!strcmp(a,"on"))network.startBLE();
  else if(!strcmp(s,"ble")&&!strcmp(a,"off"))network.stopBLE();
  else if(!strcmp(s,"wifi")&&!strcmp(a,"ap"))network.startWifi(true);
  else if(!strcmp(s,"wifi")&&!strcmp(a,"sta"))network.startWifi(false);
  else if(!strcmp(s,"wifi")&&!strcmp(a,"off"))network.stopWifi();
  else if(!strcmp(s,"wifi")&&!strcmp(a,"forget"))network.forgetWifi();
  else if(!strcmp(s,"reset")&&!strcmp(a,"YES")){
    if(!nvsOK||!prefs.clear()){Serial.println("NVS clear failed");return;}
    network.resetNetwork();profile=Profile();pet.s=PetState();pet.target=pet.lastResult=0;petDirty=false;loadFactory(proto);audio.setVolume(profile.volume);teaching=-1;profileDirty=false;resetCapture();Serial.println("Factory reset done");
  }else Serial.println("Unknown command. help");
}
void phoneCommand(const char* s,bool authorizedSettings){
  uint32_t now=millis();
  if(!strcmp(s,"status"))return;
  if(!authorizedSettings&&!Protocol::webAllowed(s))return;
  if(!strcmp(s,"wifiap")){network.startWifi(true);return;}
  if(!strcmp(s,"wifista")){network.startWifi(false);return;}
  if(!strcmp(s,"wifioff")){network.stopWifi();return;}
  if(!strcmp(s,"wififorget")){if(authorizedSettings)network.forgetWifi();return;}
  if(!strcmp(s,"cancelteach")&&authorizedSettings){char c[]="cancel";command(c);return;}
  if(teaching>=0)return;
  if(authorizedSettings&&(!strcmp(s,"teachhey")||!strcmp(s,"teachunknown"))){
    if(!strcmp(s,"teachhey")){char c[]="teach hey";command(c);}
    else {char c[]="teach unknown";command(c);}
    return;
  }
  int v=0;
  if(!strncmp(s,"config ",7)){
    Protocol::Settings cfg{};
    if(authorizedSettings&&Protocol::parseSettings(s+7,cfg)){
      if(strcmp(pet.s.robotName,cfg.name)){memset(&proto[KWS::HEY],0,sizeof(proto[KWS::HEY]));saveProto(KWS::HEY);}
      strcpy(pet.s.robotName,cfg.name);profile.bond=cfg.bond;profile.volume=cfg.volume;profile.playful=cfg.playful;pet.s.online=cfg.online;
      audio.setVolume(profile.volume);petDirty=profileDirty=true;saveProfile();
    }return;
  }
  if(!strncmp(s,"join ",5)){if(authorizedSettings)network.join(s+5);return;}
  if(!strncmp(s,"name ",5)){
    if(authorizedSettings&&Protocol::validName(s+5)){
      const char* newName=s[5]?s+5:"MINO";
      if(strcmp(pet.s.robotName,newName)){memset(&proto[KWS::HEY],0,sizeof(proto[KWS::HEY]));saveProto(KWS::HEY);}
      strncpy(pet.s.robotName,newName,sizeof(pet.s.robotName));pet.s.robotName[20]=0;petDirty=true;saveProfile();
    }return;
  }
  if(!strncmp(s,"bond ",5)){if(authorizedSettings&&parseNumber(s+5,v)&&v>=0&&v<=100){profile.bond=v;profileDirty=true;saveProfile();}return;}
  if(!strncmp(s,"volume ",7)){if(authorizedSettings&&parseNumber(s+7,v)&&v>=0&&v<=100){profile.volume=v;audio.setVolume(v);profileDirty=true;saveProfile();}return;}
  if(!strncmp(s,"mode ",5)){if(authorizedSettings&&(!strcmp(s+5,"play")||!strcmp(s+5,"calm"))){profile.playful=!strcmp(s+5,"play");profileDirty=true;saveProfile();}return;}
  if(!strncmp(s,"online ",7)){if(authorizedSettings&&parseNumber(s+7,v)&&(v==0||v==1)){pet.s.online=v;petDirty=true;saveProfile();}return;}
  if(!strncmp(s,"ai ",3)){
    if(!authorizedSettings||!pet.s.online)return;
    const char* a=s+3;
    if(!strcmp(a,"happy")||!strcmp(a,"sad")||!strcmp(a,"surprise")||!strcmp(a,"heart")||!strcmp(a,"wink")||!strcmp(a,"dance")||!strcmp(a,"sleep")||!strcmp(a,"wake"))phoneCommand(a,false);
    return;
  }
  if(!strcmp(s,"feed")){
    if(pet.feed(now)){petDirty=true;changeBond(2);react(KWS::HAPPY);}
  }else if(!strcmp(s,"pet")){
    if(pet.pet(now)){petDirty=true;onTouch(2,true);}
  }else if(!strcmp(s,"game")){
    if(pet.game(now,(uint8_t)random(1,4))){petDirty=true;react(KWS::STATUS);}
  }else if(!strcmp(s,"g1")||!strcmp(s,"g2")||!strcmp(s,"g3")){
    int result=pet.guess(now,s[1]-'0');if(result>=0){petDirty=true;if(result)react(KWS::REWARD);else react(KWS::SURPRISE);}
  }else if(!strcmp(s,"sleep"))react(KWS::SLEEP);
  else if(!strcmp(s,"wake"))react(KWS::WAKE);
  else if(!strcmp(s,"dance"))react(KWS::DANCE);
  else if(!strcmp(s,"heart"))react(KWS::HEART);
  else if(!strcmp(s,"wink"))react(KWS::WINK);
  else if(!strcmp(s,"happy"))react(KWS::HAPPY);
  else if(!strcmp(s,"sad"))react(KWS::SAD);
  else if(!strcmp(s,"surprise"))react(KWS::SURPRISE);
  else if(!strcmp(s,"stop"))react(KWS::STOP);
  else if(!strncmp(s,"wx ",3)){
    if(!authorizedSettings||!pet.s.online)return;
    int temp,code;char extra;
    if(sscanf(s+3,"%d %d %c",&temp,&code,&extra)==2&&temp>=-800&&temp<=800&&code>=0&&code<=99){
      weatherTemp=temp;weatherCode=code;weatherUntil=now+6500;lastActivity=now;sleeping=false;
    }
  }
}
void pollSerial(){
  while(Serial.available()){
    char ch=Serial.read();
    if(ch=='\r')continue;
    if(ch=='\n'){if(!inputOverflow&&inputLen){input[inputLen]=0;command(input);}inputLen=0;inputOverflow=false;}
    else if(inputLen<sizeof(input)-1&&!inputOverflow)input[inputLen++]=ch;
    else inputOverflow=true;
  }
}
void setup(){
  Serial.begin(115200);delay(300);
  loadData();
  randomSeed(micros());
  touch.begin();motion.begin();
  if(!face.begin())Serial.println("OLED unavailable. Check 0x3C/0x3D & wiring.");
  if(!audio.begin())Serial.println("I2S RX failed. Serial/touch demo still available.");
  audio.setVolume(profile.volume);
  lastActivity=millis();nextIdle=lastActivity+16000;nextVoice=lastActivity+1100;
  Serial.println("MINO C3 offline | Model starts empty; train via teach or PC.");
  pet.begin(millis());network.begin();
  help();stats();
  Serial.println("BLE/Wi-Fi: ble on|off, wifi ap|sta|off, phone feed|pet|game|g1|g2|g3");
}
void loop(){
  pollSerial();uint32_t now=millis();motion.tick();
  if(pet.update(now,sleeping))petDirty=true;
  char state[24];pet.status(state,sizeof(state),profile.bond,sleeping);
  static uint32_t cfgAt=0;if(now-cfgAt>=500){cfgAt=now;network.settingsState(pet.s.robotName,profile.bond,profile.volume,profile.playful,pet.s.online,proto[KWS::HEY].count,proto[KWS::UNKNOWN].count);}
  network.tick(state);
  NetCommand msg;if(network.pop(msg)){phoneCommand(msg.text,msg.viaBle);memset(&msg,0,sizeof(msg));}
  int t=touch.tick();if(t)onTouch(t);
  if(teaching>=0&&now-teachStart>15000){teaching=-1;resetCapture();setMood(NEUTRAL);Serial.println("Teach timeout. Try again.");}
  if(teaching<0&&!sleeping&&!captureLen&&!audio.playing()){
    if(now-lastActivity>=Config::IDLE_SLEEP_MS){sleeping=true;motion.stop();setMood(SLEEPY);}
    else if(profile.playful&&(int32_t)(now-nextIdle)>=0){
      nextIdle=now+random(18000,35000);
      if(!motion.noisy()){motion.gesture(profile.bond>50?LOOK:TILT_MOVE);setMood(CURIOUS,1800);}
    }
  }
  if(now-lastSave>=Config::SAVE_INTERVAL&&(profileDirty||petDirty)&&!captureLen&&!audio.playing()&&teaching<0)saveProfile();
  Mood baseline=pet.s.energy<15?SLEEPY:pet.s.food<20?SADNESS:profile.bond>75?JOY:NEUTRAL;
  Mood displayed=sleeping?SLEEPY:((int32_t)(now-moodUntil)<0?mood:baseline);
  if(teaching>=0||captureLen)displayed=LISTEN;
  if(weatherUntil&&(int32_t)(weatherUntil-now)>0&&teaching<0&&!captureLen&&!audio.playing())face.drawWeather(weatherTemp,weatherCode);
  else face.draw(displayed,audio.playing(),profile.bond);
  listenBlock();
}

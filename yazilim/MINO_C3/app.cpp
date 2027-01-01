#include <Arduino.h>
#include <Preferences.h>
#include "config.h"
#include "sleep_clock.h"
#include "model.h"
#include "factory_model.h"
#include "audio.h"
#include "face.h"
#include "behavior.h"
#include "pet.h"
#include "dance.h"
#include "learn.h"
#include "menu.h"
#include "scene.h"
#include "live.h"
#include "mino_net.h"
#include "ota_policy.h"
#include "ota_boot.h"
#include "sync_profile.h"
#include "state_store.h"
static_assert(Learn::MIN_KNOWN==Config::MIN_EXAMPLES,"ders ve tanima ayni ornek sayisini beklemeli");
// Kayitlar boyutuyla dogrulanir: bunlar degisirse guncellemeden sonra ogretilenler silinir. Yeni alani Learn::Brain gibi ayri kaydet.
static_assert(sizeof(Profile)==44&&sizeof(PetState)==40&&sizeof(KWS::Prototype)==513,"kalici kayit boyutu degisti");

Preferences prefs;StateStore::Journal profileJournal;
bool nvsOK=false,profileDirty=false,rmsLog=false;
Profile profile;
KWS::Prototype proto[KWS::CLASSES];
KWS::Features features;
Audio audio;
Face face;
Dsp::NoiseFloor noise;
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
SleepClock sleepClock;uint32_t sleepAt=0;bool attentionBuzz=false;
// v0.7: sahneler, dans, ders, soru, menu
Scene::Player scene;Learn::Brain brain;Learn::GrowthClock growth;Learn::Ask ask;Learn::Lesson lesson;Menu menu;
bool updatedBoot=false;
MinoBoot::Trial bootTrial;
bool bootPending=false,bootHasIntent=false,bootIntentValid=false,bootFaceOK=false,bootBlocked=false;
const char* bootWhy="-";
bool off=false,brainDirty=false,growthDirty=false,lessonEvidence=false;             // off: yumusak kapanis; dongu calisir, geri kalan susar
int dance=-1,danceWait=-1,nextDance=-1,lastDance=-1,tour=-1;
uint32_t danceAt=0,danceSeed=0,likeUntil=0,tourAt=0,yawnUntil=0,pokeAt=0;uint8_t pokes=0;
int undoLabel=-1;KWS::Prototype undoProto;                    // son ogrenilen ornegi geri almak icin
// v0.8: uygulamayla canli esitleme
Live::Sender live;Live::Link phone;bool standby=false;         // standby: uygulama kapandigi icin uyuyor
uint32_t syncUntil=0,syncAt=0,syncWakeUntil=0;bool portablePending=false;
uint32_t linkAt=0,linkCardUntil=0;Mood visible=NEUTRAL;
char input[144];uint8_t inputLen=0;bool inputOverflow=false;

void keyFor(int i,char* key){snprintf(key,8,"p%02d",i);}
void loadData(){
  growthDirty=false;
  loadFactory(proto);
  nvsOK=prefs.begin("mino1",false);
  if(!nvsOK){Serial.println("NVS acilamadi: kalici gelisim korunamiyor.");return;}
  if(!profileJournal.load(prefs,profile,pet.s,brain)&&!profileJournal.corrupt()){
    // Upgrade from v0.9.0 or earlier. Never discard readable legacy data.
    Profile oldProfile;
    if(prefs.getBytesLength("profile")==sizeof(oldProfile)&&prefs.getBytes("profile",&oldProfile,sizeof(oldProfile))==sizeof(oldProfile)){
      oldProfile.name[20]=0;if(!Protocol::validName(oldProfile.name))strcpy(oldProfile.name,"Owner");
      if(StateStore::validProfile(oldProfile))profile=oldProfile;
    }
    PetState oldPet;
    if(prefs.getBytesLength("pet")==sizeof(oldPet)&&prefs.getBytes("pet",&oldPet,sizeof(oldPet))==sizeof(oldPet)){
      oldPet.robotName[20]=0;if(!oldPet.robotName[0]||!Protocol::validName(oldPet.robotName))strcpy(oldPet.robotName,"MINO");
      if(StateStore::validPet(oldPet))pet.s=oldPet;
    }
    Learn::LegacyBrain oldBrain;
    if(prefs.getBytesLength("brain")==sizeof(oldBrain)&&prefs.getBytes("brain",&oldBrain,sizeof(oldBrain))==sizeof(oldBrain)&&oldBrain.valid())brain.migrate(oldBrain);
    StateStore::legacyMemories(profile,pet.s,brain);
  }
  for(int i=0;i<KWS::CLASSES;i++){char k[8];keyFor(i,k);
    KWS::Prototype p;
    if(prefs.getBytesLength(k)==sizeof(p)&&prefs.getBytes(k,&p,sizeof(p))==sizeof(p)&&p.count<=32)proto[i]=p;
  }
}
void saveProfile(){
  if(profileDirty||petDirty||brainDirty){
    if(nvsOK&&profileJournal.save(prefs,profile,pet.s,brain)){
      profileDirty=petDirty=brainDirty=growthDirty=false;portablePending=false;
    }else Serial.println("Profil kaydedilemedi (NVS)");
  }
  lastSave=millis();
}
void saveProto(int i){
  char k[8];keyFor(i,k);
  if(!nvsOK||prefs.putBytes(k,&proto[i],sizeof(proto[i]))!=sizeof(proto[i]))Serial.println("UYARI: ornek kalici kaydedilemedi.");
}
// No speech prototypes are copied. Only the user's portable game/learning/settings profile.
void publishPortable(){
  if(portablePending){network.portableState("");return;}
  char wire[SyncProfile::TEXT+1];Profile f=profile;PetState p=pet.s;Learn::Brain b=brain;
  if(SyncProfile::encode(profile,pet.s,brain,wire)&&SyncProfile::decode(wire,f,p,b))network.portableState(wire);
  else network.portableState("");
}
bool importPortable(const char* wire){
  Profile candidate=profile;PetState state=pet.s;Learn::Brain learned=brain;
  if(!SyncProfile::decode(wire,candidate,state,learned))return false;
  learned.level=Learn::levelOf(proto,learned);
  // Commit first. A failed/torn NVS write must not touch active RAM or claim success.
  if(!nvsOK||!profileJournal.save(prefs,candidate,state,learned)){
    portablePending=true;profileDirty=true;lastSave=millis();
    publishPortable();Serial.println("Esitleme kaydedilemedi (NVS)");return false;
  }
  profile=candidate;pet.s=state;brain=learned;audio.setVolume(profile.volume);
  pet.target=pet.lastResult=0;portablePending=false;profileDirty=petDirty=brainDirty=growthDirty=false;lastSave=millis();
  growth.reset();if(brain.askOn)ask.resetTimer();
  publishPortable();return true;
}
void recordMemory(uint8_t flag){
  if((brain.memoryFlags&flag)!=flag){brain.memoryFlags|=flag;brainDirty=true;}
}
void peakBond(){if(profile.bond>brain.peakBond){brain.peakBond=profile.bond;brainDirty=true;}}
void userEngaged(){
  if(phone.on()&&!off&&scene.id!=Scene::BYE&&!syncUntil)growth.interact(millis());
}
bool setGrowthDay(uint32_t ordinal){
  if(!phone.on()||!Learn::validDay(ordinal)||ordinal<brain.dayOrdinal)return false;
  if(ordinal==brain.dayOrdinal)return true;
  // New date must be durably committed, never restart the daily allowance after power loss.
  Learn::Brain next=brain;next.dayOrdinal=ordinal;next.dailySeconds=0;
  if(!nvsOK||!profileJournal.save(prefs,profile,pet.s,next))return false;
  brain=next;growth.reset();profileDirty=petDirty=brainDirty=growthDirty=portablePending=false;
  lastSave=millis();publishPortable();return true;
}
void changeBond(int v){
  profile.bond=constrain(int(profile.bond)+v,0,100);
  profileDirty=true;peakBond();
}
void resetCapture(){captureLen=preLen=0;armed=false;quietBlocks=0;}
void setMood(Mood m,uint32_t ms=2200){
  const bool fresh=m!=mood||(int32_t)(millis()-moodUntil)>=0;
  if(fresh&&!sleeping&&!off&&scene.id==Scene::NONE&&dance<0){
    if(m==ANGRY)motion.buzzPattern(3,145,110);
    else if(m==JOY||m==LAUGH||m==LOVE||m==STARRY)motion.buzzPattern(2,85,130);
  }
  mood=m;moodUntil=millis()+ms;
}
void enterSleep(bool linkedStandby=false){
  growth.pause();sleeping=true;standby=linkedStandby;sleepAt=millis();
  yawnUntil=sleepAt+1700;syncWakeUntil=0;motion.stop();setMood(SLEEPY);
}
bool liking(uint32_t now){return likeUntil&&lastDance>=0&&int32_t(likeUntil-now)>0;}   // dans yeni bitti, tepki bekleniyor
void chirp(const Tune::Song& s,uint32_t ms=0){if(!muted)audio.tune(s,ms);}
void babySound(uint8_t id){
  if(muted)return;
  if(id==17)audio.tune(Tune::OK);else if(id==18)audio.tune(Tune::ASK);else audio.tune(Tune::NO);
  live.event(Live::E_SAY,id);
}
void say(int clip){
  if(brain.level==1){babySound(mood==SCARED||mood==SADNESS?19:profile.bond>50?17:18);return;}
  if(brain.level==2&&clip>1&&clip<KWS::CLASSES&&clip!=KWS::WAKE&&clip!=KWS::SLEEP&&clip!=KWS::STOP&&proto[clip].count<Learn::MIN_KNOWN){babySound(18);return;}
  audio.play(clip);live.event(Live::E_SAY,clip);
}
int percent(float v){return v<=0?0:v>=1?100:int(v*100+.5f);}
bool awake(){
  if(!off&&scene.id!=Scene::BYE)return true;
  Serial.println("Mino kapali: dokun veya on yaz");return false;
}
void remember(int l){undoLabel=l;undoProto=proto[l];}         // ogrenmeden hemen once
void undoLast(){
  if(undoLabel<0){Serial.println("Geri alinacak ornek yok");return;}
  proto[undoLabel]=undoProto;saveProto(undoLabel);
  Serial.printf("Son ornek geri alindi: %s (%u ornek)\n",KWS::names[undoLabel],proto[undoLabel].count);
  undoLabel=-1;lesson.undone(millis());
}
void stopDance(){
  if(dance>=0){motion.stop();audio.cancel();}
  dance=danceWait=-1;
}
void closeAll(){stopDance();tour=-1;menu.close();if(ask.active())ask.close(millis());}
void endLesson(){const int l=lesson.finish(millis());if(l>=0)saveProto(l);}
void startLesson(int only=-1,bool quizOnly=false){
  if(!Learn::learns(brain.level)){Serial.println("Ders COCUK evresinde acilir");return;}
  if(!audio.listening()&&!audio.playing()){Serial.println("Mikrofon hazir degil");return;}
  closeAll();teaching=-1;sleeping=false;motion.stop();resetCapture();weatherUntil=0;
  lessonEvidence=false;lesson.start(millis(),esp_random(),proto,brain,only,quizOnly);lastActivity=millis();userEngaged();
  chirp(Tune::ASK);Serial.println("Ders basladi. Ekrandaki kelimeyi soyle. Dokun: gec, cift: geri al, uzun: bitir.");
}
void powerOn(){
  off=false;sleeping=false;const uint32_t now=millis();
  face.power(true);audio.refreshRx();pet.begin(now);resetCapture();
  lastActivity=now;nextIdle=now+16000;scene.begin(Scene::HELLO,now);Serial.println("Mino acildi");
}
void startBye(){
  if(off||scene.id==Scene::BYE)return;
  growth.pause();
  if(lesson.active()){endLesson();lesson.abort();}
  closeAll();teaching=-1;sleeping=false;weatherUntil=0;resetCapture();audio.cancel();motion.stop();
  profileDirty=petDirty=brainDirty=true;saveProfile();        // once kaydet: veda sirasinda fis cekilebilir
  face.power(true);scene.begin(Scene::BYE,millis());Serial.println("Hosca kal! (dokunursan kapanmaktan vazgecer)");
}
void cancelBye(){
  scene.end();audio.cancel();motion.stop();lastActivity=millis();setMood(LAUGH,2200);chirp(Tune::OK);Serial.println("Kapanistan vazgecildi");
}
void powerOff(){
  growth.pause();scene.end();audio.off();motion.stop();face.power(false);off=true;resetCapture();
  Serial.println("Mino kapandi. Acmak icin dokun veya on yaz.");
}
// Uygulama baglandi: simge cikar, sevinir. Isi varsa bolmez, yalniz kucuk simge yanar.
void joined(){
  const uint32_t now=millis();live.event(Live::E_LINK);network.faster();standby=false;
  if(off){powerOn();return;}
  if(scene.id==Scene::BYE){cancelBye();return;}
  if(scene.id==Scene::HELLO||teaching>=0||lesson.active()||ask.active()||menu.open||dance>=0||danceWait>=0)return;
  closeAll();sleeping=false;weatherUntil=0;lastActivity=linkAt=now;linkCardUntil=now+Expr::LINK_MS;
  setMood(STARRY,Expr::LINK_MS+2600);motion.gesture(NOD);chirp(Tune::LINK);
}
// Uygulamadan cikildi veya sinyal kesildi: beklemeye gecer, ekranda uyur. Basina dokununca uygulamasiz devam eder.
void parted(bool lost){
  growth.pause();syncUntil=syncWakeUntil=0;
  live.event(Live::E_UNLINK,0,lost);
  Serial.println(lost?"Uygulama baglantisi koptu; bekleme":"Uygulama kapandi; bekleme");
  if(off||scene.id==Scene::BYE)return;
  if(lesson.active()){endLesson();lesson.abort();}
  if(scene.id==Scene::HELLO)scene.end();
  closeAll();teaching=-1;weatherUntil=linkCardUntil=0;resetCapture();audio.cancel();motion.stop();
  enterSleep(true);
  // Commit the final growth/quota and experiences after stopping audio on disconnect.
  if(profileDirty||petDirty||brainDirty)saveProfile();
}
void react(int label,bool count=true){
  if(label<1||label>=KWS::CLASSES||!awake())return;
  if(teaching>=0||lesson.active()){Serial.println("Ogretme suruyor; once cancel yaz");return;}
  if(scene.id==Scene::HELLO)scene.end();
  if(MINO_KAPAN_OZEL2&&label==KWS::EXTRA2&&proto[label].count>=Config::MIN_EXAMPLES){startBye();return;}
  int action=label;
  if(label==KWS::HEY)action=KWS::WAKE;
  if(label==KWS::EXTRA1)action=profile.extra1;
  if(label==KWS::EXTRA2)action=profile.extra2;
  if(count){userEngaged();profile.interactions++;profileDirty=true;}
  lastActivity=millis();resetCapture();nextVoice=millis()+Config::QUIET_MS;
  if(action!=KWS::SLEEP)sleeping=false;
  const bool wasDancing=dance>=0;closeAll();
  if(action==KWS::REWARD&&liking(millis())){brain.feel(lastDance,15);brainDirty=true;likeUntil=0;live.event(Live::E_LIKED,lastDance,brain.like[lastDance]);}
  // Babies cannot perform a number/dance routine or produce words; basic care and safety continue.
  if(brain.level==1&&action==KWS::DANCE){setMood(SCARED);motion.gesture(TILT_MOVE);babySound(19);return;}
  live.event(Live::E_ACTION,action);
  switch(action){
    case KWS::HELLO: setMood(brain.level==1&&profile.bond<50?SHY:JOY);motion.gesture(NOD);changeBond(1);break;
    case KWS::WINK: setMood(WINK,1200);motion.gesture(TILT_MOVE);break;
    case KWS::HAPPY: setMood(LAUGH);motion.buzzPattern(2,85,130);motion.gesture(NOD);break;
    case KWS::SAD: setMood(SADNESS);motion.gesture(TILT_MOVE);break;
    case KWS::SURPRISE: setMood(brain.level==1?SCARED:AMAZED);motion.buzz(100);break;
    case KWS::SLEEP: enterSleep();break;
    case KWS::WAKE: setMood(AMAZED);motion.gesture(NOD);break;
    case KWS::DANCE:                                          // once "Haydi dans!", ses bitince muzik ve hareket baslar
      danceWait=nextDance>=0?nextDance:brain.pick(esp_random(),lastDance);nextDance=-1;setMood(PLAYFUL,2800);motion.buzz(130);break;
    case KWS::HEART: setMood(LOVE,2800);motion.gesture(TILT_MOVE);changeBond(1);break;
    case KWS::STATUS: setMood(profile.bond>=55?PROUD:CURIOUS);motion.gesture(LOOK);break;
    case KWS::REWARD: setMood(STARRY);changeBond(5);motion.buzz(100);motion.gesture(NOD);break;
    case KWS::STOP: audio.cancel();motion.stop();setMood(SHY);if(wasDancing){brain.feel(lastDance,-4);brainDirty=true;}else changeBond(-1);return;
    default:break;
  }
  if(!muted)say((label==KWS::EXTRA1||label==KWS::EXTRA2)&&voiceClips[label].len?label:action);
  Serial.printf("Eylem: %s | bag=%u\n",KWS::names[action],profile.bond);
}
void answer(bool yes){
  const uint32_t now=millis();
  if(!ask.ready(now))return;
  userEngaged();recordMemory(Learn::M_QUESTION);
  if(yes){
    int8_t v[KWS::DIM];memcpy(v,ask.v,sizeof(v));const int l=ask.yes(now);
    remember(l);KWS::learn(proto[l],v,Learn::SOFT);saveProto(l);if(brain.confirmed<65535)brain.confirmed++;brainDirty=true;live.event(Live::E_ANSWER,l,1);
    Serial.printf("Onaylandi, ogrendim: %s (%u ornek)\n",KWS::names[l],proto[l].count);react(l);
  }else if(ask.no(now))chirp(Tune::ASK);                      // ikinci adayi sorar
  else {live.event(Live::E_ANSWER,0,0);setMood(SHY,1500);chirp(Tune::NO);Serial.println("Hayir: hicbir sey ogrenilmedi");}
}
void menuAction(const Menu::Action& a){
  switch(a.item){
    case Menu::LESSON:startLesson();break;
    case Menu::QUIZ:startLesson(-1,true);break;
    case Menu::DANCES:nextDance=a.dance;react(KWS::DANCE);break;
    case Menu::FACES:tour=0;tourAt=millis();break;
    case Menu::SOUND:muted=!muted;chirp(Tune::OK);break;
    case Menu::POWER:startBye();break;
    default:break;
  }
}
// Kodlar behavior.h icinde: 1 tek, 2 cift, 3 uzun, 4 uc dokunus, 5 cok uzun
// fromApp: uygulamadaki Mino'nun basina dokunuldu; gercek basa dokunmakla ayni sonucu verir.
void onTouch(int t,bool virtualTouch=false,bool fromApp=false){
  const uint32_t now=millis();
  if(virtualTouch&&(off||scene.id!=Scene::NONE||lesson.active()||ask.active()||menu.open||dance>=0||danceWait>=0||tour>=0))return;
  live.event(Live::E_TOUCH,t,virtualTouch?2:fromApp?1:0);
  if(!fromApp&&!virtualTouch&&phone.fading())phone.close();   // telefon gitti ama biri burada: uyuma, uygulamasiz devam et
  if(off){powerOn();userEngaged();if(t!=6)return;}
  if(scene.id==Scene::BYE){cancelBye();userEngaged();if(t!=6)return;}
  if(t==5){network.cancelPair();startBye();return;}
  if(t==6){if(fromApp||virtualTouch)return;
    if(network.beginPair()){phone.close();closeAll();scene.end();if(lesson.active()){lesson.abort();}teaching=-1;audio.cancel();motion.stop();resetCapture();sleeping=false;standby=false;face.power(true);lastActivity=now;}return;}
  if(network.pairing())return;
  if(scene.id==Scene::HELLO){scene.end();motion.stop();}
  userEngaged();recordMemory(Learn::M_TOUCH);
  if(teaching>=0)return; // training remains deterministic
  lastActivity=now;
  if(lesson.active()){
    if(t==1){const int l=lesson.skip(now);if(l>=0)saveProto(l);}
    else if(t==2)undoLast();
    else if(t==3)endLesson();
    resetCapture();return;
  }
  if(ask.active()){if(t==3)ask.close(now);else if(t<=2)answer(t==1);return;}
  if(menu.open){if(t==1)menu.next(now);else if(t==2)menuAction(menu.select(now));else menu.close();return;}
  if(tour>=0){tour=-1;return;}
  if(dance>=0||danceWait>=0){                                 // dansi dokunma durdurur: motor sesi varken mikrofon kapali
    if(dance>=0){brain.feel(lastDance,-4);brainDirty=true;}
    stopDance();audio.cancel();setMood(SHY);return;
  }
  if(t==4){sleeping=false;menu.start(now);chirp(Tune::TICK);return;}
  profile.touches++;profileDirty=true;
  if(!virtualTouch&&t!=3){pet.s.pets++;petDirty=true;}
  resetCapture();nextVoice=millis()+Config::QUIET_MS;
  if(sleeping){react(KWS::WAKE);return;}
  if(t==3){react(KWS::SLEEP);return;}
  changeBond(t==2?3:1);
  if(liking(now)){                                            // dansin ardindan oksamak "bunu sevdim" demektir
    likeUntil=0;brain.feel(lastDance,12);brainDirty=true;setMood(LOVE,2600);motion.gesture(NOD);chirp(Tune::OK);
    live.event(Live::E_LIKED,lastDance,brain.like[lastDance]);Serial.printf("Bu dansi sevdin: %s (%u/100)\n",Dance::MOVES[lastDance].name,brain.like[lastDance]);return;
  }
  pokes=now-pokeAt<2500?pokes+1:1;pokeAt=now;
  if(!virtualTouch&&pokes>=6){pokes=0;setMood(DIZZY,3000);motion.gesture(SHAKE);chirp(Tune::NO);return;}
  setMood(t==2?LOVE:JOY);motion.gesture(t==2?NOD:TILT_MOVE);motion.buzz(t==2?150:65);
  if(!muted)say(t==2?16:15);
}
void processCapture(){
  const uint32_t level=Dsp::rms(clip,KWS::SAMPLES);
  int clipped=0;for(int i=0;i<KWS::SAMPLES;i++)if(clip[i]>=32760||clip[i]<=-32760)clipped++;
  resetCapture();nextVoice=millis()+700;
  if(lesson.active()&&(level<Config::MIN_VOICE_RMS||clipped>Config::MAX_CLIPPED))lesson.reject(millis(),level<Config::MIN_VOICE_RMS?Learn::Lesson::LOUDER:Learn::Lesson::SOFTER);
  if(level<Config::MIN_VOICE_RMS||clipped>Config::MAX_CLIPPED){
    live.event(level<Config::MIN_VOICE_RMS?Live::E_QUIET:Live::E_LOUD);
    Serial.printf("Ornek reddedildi: rms=%lu (en az %u) kirpilma=%d (en cok %u)\n",(unsigned long)level,Config::MIN_VOICE_RMS,clipped,Config::MAX_CLIPPED);return;
  }
  features.extract(clip,fv);nextVoice=millis()+Config::QUIET_MS;
  if(teaching>=0){
    userEngaged();recordMemory(Learn::M_LESSON);
    int c=teaching;
    remember(c);KWS::learn(proto[c],fv);saveProto(c);teaching=-1;
    setMood(JOY,1200);audio.refreshRx();live.event(Live::E_LEARNED,c,proto[c].count);
    Serial.printf("Ogrenildi %s: %u ornek. En az 3 olana kadar tekrarla.\n",KWS::names[c],proto[c].count);
    return;
  }
  if(lesson.active()){
    const int l=lesson.label();if(l<0)return;
    userEngaged();recordMemory(Learn::M_LESSON);lessonEvidence=true;
    const KWS::Prototype before=proto[l];
    const Learn::Lesson::Result r=lesson.sample(millis(),fv,proto,brain,Config::MIN_SCORE,Config::MIN_MARGIN);
    if(r.learned>=0){undoLabel=r.learned;undoProto=before;}
    if(r.save)saveProto(r.learned);
    brainDirty=true;const bool good=r.phase==Learn::Lesson::GOOD||r.phase==Learn::Lesson::RIGHT;
    chirp(good?Tune::OK:Tune::NO);
    if(r.phase==Learn::Lesson::GOOD)live.event(Live::E_LEARNED,l,proto[l].count);
    else if(r.phase==Learn::Lesson::AGAIN)live.event(Live::E_REPEAT,l);
    else live.event(Live::E_QUIZ,l,good);
    Serial.printf("Ders %s: %s (%u ornek)\n",KWS::names[l],r.phase==Learn::Lesson::GOOD?"ogrendim":r.phase==Learn::Lesson::RIGHT?"dogru":r.phase==Learn::Lesson::WRONG?"yanlis, bunu da ogrendim":"farkli geldi",proto[l].count);
    return;
  }
  KWS::Match m=KWS::predict(proto,fv,Config::MIN_SCORE,Config::MIN_MARGIN,Config::MIN_EXAMPLES);
  if(brain.level==1&&m.label!=KWS::SLEEP&&m.label!=KWS::WAKE&&m.label!=KWS::HEY&&m.label!=KWS::STOP){
    if(!sleeping&&!muted){setMood(profile.bond>=50?CURIOUS:SCARED);babySound(profile.bond>=50?18:19);}
    else audio.refreshRx();
    return;
  }
  // Elderly briefly asks to hear again on some non-safety speech, without erasing any model.
  if(brain.level==7&&m.label>0&&m.label!=KWS::SLEEP&&m.label!=KWS::WAKE&&m.label!=KWS::HEY&&m.label!=KWS::STOP&&esp_random()%9==0){
    live.event(Live::E_UNKNOWN,m.label,percent(m.score));setMood(CONFUSED);chirp(Tune::ASK);return;
  }
  Serial.printf("Ses: %s skor=%.3f fark=%.3f\n",m.label<0?"taninmadi":KWS::names[m.label],m.score,m.margin);
  if(m.label>0&&(!sleeping||m.label==KWS::HEY)){
    live.event(Live::E_HEARD,m.label,percent(m.score));
    if(phone.fading())phone.close();
    react(m.label);
  }
  else if(!sleeping&&Learn::asks(brain.level)&&brain.askOn&&ask.begin(millis(),m,fv)){
    live.event(Live::E_UNSURE,ask.label,percent(m.score));
    lastActivity=millis();chirp(Tune::ASK);Serial.printf("Emin degilim: %s mi? (dokun: evet, cift: hayir)\n",KWS::names[ask.label]);
  }
  else {if(!sleeping)live.event(Live::E_UNKNOWN,m.best>0?m.best:0,percent(m.score));audio.refreshRx();}
}
bool earsOpen(){return scene.id==Scene::NONE&&!menu.open&&!ask.active()&&tour<0&&danceWait<0&&(!lesson.active()||lesson.listening());}
void listenBlock(){
  if(audio.playing()){audio.tick();resetCapture();nextVoice=millis()+Config::QUIET_MS;return;}
  if(!audio.listening()){audio.retryRx(millis());delay(3);return;}
  int n=audio.read(block);if(!n)return;
  uint32_t level=Dsp::rms(block,n),now=millis();
  const uint32_t threshold=noise.threshold(profile.vad);
  if(rmsLog&&now-lastRms>=250){lastRms=now;Serial.printf("mic rms=%lu gurultu=%lu esik=%lu\n",(unsigned long)level,(unsigned long)noise.level(),(unsigned long)threshold);}
  if(!earsOpen()||motion.noisy()||(int32_t)(now-nextVoice)<0){resetCapture();return;}
  if(captureLen){
    int take=min(n,KWS::SAMPLES-captureLen);memcpy(clip+captureLen,block,take*2);captureLen+=take;
    if(captureLen==KWS::SAMPLES)processCapture();
    return;
  }
  noise.update(level);
  if(level<threshold){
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
  Serial.printf("sahip=%s bag=%u ses=%u kip=%s etkilesim=%lu dokunma=%lu VAD=%u bellek=%lu en_az=%lu\n",
    profile.name,profile.bond,profile.volume,profile.playful?"play":"calm",(unsigned long)profile.interactions,
    (unsigned long)profile.touches,profile.vad,(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getMinFreeHeap());
  for(int i=0;i<KWS::CLASSES;i++)Serial.printf("%s:%u ",KWS::names[i],proto[i].count);
  Serial.println();
  Serial.printf("durum=%s seviye=%d %s bilinen=%d sinav=%%%d ders=%u onay=%u soru=%s\n",off?"kapali":sleeping?"uykuda":"acik",
    brain.level,Learn::levelName(brain.level),Learn::known(proto),brain.accuracy(),brain.lessons,brain.confirmed,brain.askOn?"acik":"kapali");
  for(int i=0;i<Dance::COUNT;i++)Serial.printf("%s:%u ",Dance::MOVES[i].name,brain.like[i]);
  Serial.println("(dans begenisi)");
  Serial.printf("gelisim saniye=%lu bugun=%u gun=%lu anilar=%u en_yuksek_bag=%u\n",(unsigned long)brain.activeSeconds,brain.dailySeconds,(unsigned long)brain.dayOrdinal,brain.memoryFlags,brain.peakBond);
}
void help(){
  Serial.println("MINO komutlari");
  Serial.println(" durum : help | stats | rms | mic | neck status");
  Serial.println(" dene  : cmd ETIKET | neck center | neck jog TILT PAN");
  Serial.println(" ogret : teach ETIKET | cancel | forget ETIKET | map ozel1 ETIKET");
  Serial.println(" egitim: lesson [ETIKET] | quiz | undo | ask on|off   (robotta: 3 dokunus = menu)");
  Serial.println(" eglen : dance [AD|list] | face AD|list|tour | menu | off | on");
  Serial.println(" ayar  : name ROBOT | owner AD | volume 0..100 | vad 20..3000 | mode calm|play");
  Serial.println("         mute | unmute | save | reset YES (Wi-Fi dahil her sey silinir)");
  Serial.println(" ag    : ble on|off | wifi ap|sta|off|forget | phone feed|pet|game|g1|g2|g3|faces|off");
  Serial.println("ETIKET: unknown merhaba gozkirp gulumse uzul sasir uyu uyan dans kalp nasilsin aferin dur ozel1 ozel2 hey");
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
    if(!strcmp(a,"status"))Serial.printf("Boyun asama=%d pan=%d tilt=%d sinir P%d/Y%d derece, darbe P%d/Y%d (0.1us/derece)\n",
      MINO_NECK_ARMED,motion.panReady(),motion.tiltReady(),Config::TILT_LIMIT,Config::PAN_LIMIT,Config::TILT_US10_PER_DEG,Config::PAN_US10_PER_DEG);
    else if(!strcmp(a,"center")){
      if(!motion.center())Serial.println("Boyun kapali: MINO_NECK_ARMED=0 veya PWM acilamadi");
    }
    else if(!strncmp(a,"jog ",4)){
      // Local serial only, no remote jog. Limit range and reject trailing data.
      char* b=strchr(a+4,' ');int p,y;
      if(!b){Serial.println("neck jog P Y");return;}
      *b++=0;while(*b==' ')b++;
      if(teaching>=0||!parseNumber(a+4,p)||!parseNumber(b,y)||!motion.jog(p,y))Serial.println("Jog reddedildi: eksen kapali, ogretme surer veya aci sinir disi");
      else {resetCapture();nextVoice=millis()+2300;Serial.println("Jog basladi; 1.5 sn sonra merkeze doner");}
    }else Serial.println("neck status | neck center | neck jog P Y");
  }
  else if(!strcmp(s,"rms")){rmsLog=!rmsLog;Serial.println(rmsLog?"RMS ON":"RMS OFF");}
  else if(!strcmp(s,"mic")){
    const long l=audio.slotSpan(0),r=audio.slotSpan(1);
    Serial.printf("Mikrofon yuvalari tepe-tepe (24 bit): sol=%ld sag=%ld, secili=%s\n",l,r,Config::MIC_LEFT?"sag":"sol");
    if(l<64&&r<64)Serial.println("Iki yuva da sessiz: 3V3, GND, SCK=6, WS=7, SD=3 baglantisini kontrol et");
    else if((Config::MIC_LEFT?l:r)>8*(Config::MIC_LEFT?r:l)+64)Serial.println("Ses diger yuvada: L/R bacagini veya MIC_LEFT degerini duzelt");
  }
  else if(!strcmp(s,"cmd")&&c>0)react(c);
  else if(!strcmp(s,"off")||!strcmp(s,"kapan"))startBye();
  else if(!strcmp(s,"haptic")&&!strcmp(a,"test")&&!off&&!sleeping&&scene.id==Scene::NONE&&!audio.playing()&&!captureLen)motion.buzz(60);
  else if(!strcmp(s,"on")){if(off)powerOn();else if(scene.id==Scene::BYE)cancelBye();else Serial.println("Mino zaten acik");}
  else if(!strcmp(s,"undo"))undoLast();
  else if(!strcmp(s,"ask")&&(!strcmp(a,"on")||!strcmp(a,"off"))){brain.askOn=!strcmp(a,"on");brainDirty=true;saveProfile();if(brain.askOn)ask.resetTimer();}
  else if(!strcmp(s,"dance")&&!strcmp(a,"list")){for(int i=0;i<Dance::COUNT;i++)Serial.printf("%d %s\n",i+1,Dance::MOVES[i].name);}
  else if(!strcmp(s,"dance")&&(!*a||Dance::find(a)>=0)){nextDance=Dance::find(a);react(KWS::DANCE);nextDance=-1;}
  else if(!strcmp(s,"face")&&!strcmp(a,"list")){for(int i=0;i<MOODS;i++)Serial.printf("%s ",Expr::LOOKS[i].name);Serial.println();}
  else if(!strcmp(s,"face")&&(!strcmp(a,"tour")||Expr::find(a)>=0)){
    if(!awake())return;
    if(teaching>=0||lesson.active()){Serial.println("Ogretme suruyor; once cancel yaz");return;}
    if(scene.id==Scene::HELLO)scene.end();
    closeAll();sleeping=false;lastActivity=millis();
    if(!strcmp(a,"tour")){tour=0;tourAt=millis();}else setMood(Mood(Expr::find(a)),5000);
  }
  else if(!strcmp(s,"menu")){if(awake()&&teaching<0&&!lesson.active()){if(scene.id==Scene::HELLO)scene.end();closeAll();sleeping=false;lastActivity=millis();menu.start(millis());}}
  else if((!strcmp(s,"lesson")&&(!*a||c>=0))||!strcmp(s,"quiz")){
    if(!awake())return;
    if(scene.id==Scene::HELLO)scene.end();
    startLesson(*a?c:-1,!strcmp(s,"quiz"));
  }
  else if(!strcmp(s,"teach")&&c>=0){
    if(!awake()||!Learn::learns(brain.level))return;
    if(!audio.listening()&&!audio.playing()){Serial.println("Mikrofon hazir degil");return;}
    if(lesson.active()){endLesson();lesson.abort();}
    if(scene.id==Scene::HELLO)scene.end();
    closeAll();audio.cancel();motion.stop();resetCapture();teaching=c;teachStart=millis();nextVoice=teachStart+900;sleeping=false;userEngaged();
    setMood(LISTEN,15000);Serial.println("1 saniye bekle, sonra bir kez soyle (en cok 1 sn). Sure 15 sn.");
  }
  else if(!strcmp(s,"cancel")){if(lesson.active())endLesson();closeAll();teaching=-1;resetCapture();setMood(NEUTRAL);}
  else if(!strcmp(s,"forget")&&c>=0){remember(c);memset(&proto[c],0,sizeof(proto[c]));saveProto(c);Serial.println("Etiket silindi (undo geri getirir)");}
  else if(!strcmp(s,"owner")&&*a&&Protocol::validName(a)){strncpy(profile.name,a,sizeof(profile.name));profile.name[20]=0;profileDirty=true;saveProfile();}
  else if(!strcmp(s,"volume")&&parseNumber(a,v)&&v>=0&&v<=100){profile.volume=v;audio.setVolume(v);profileDirty=true;saveProfile();}
  else if(!strcmp(s,"vad")&&parseNumber(a,v)&&v>=20&&v<=3000){profile.vad=v;resetCapture();profileDirty=true;saveProfile();}
  else if(!strcmp(s,"mode")&&(!strcmp(a,"calm")||!strcmp(a,"play"))){profile.playful=!strcmp(a,"play");profileDirty=true;saveProfile();}
  else if(!strcmp(s,"map")){
    char* b=strchr(a,' ');if(!b){Serial.println("map ozel1 kalp");return;}
    *b++=0;while(*b==' ')b++;int custom=KWS::find(a),action=KWS::find(b);
    if((custom==KWS::EXTRA1||custom==KWS::EXTRA2)&&action>0&&action<=KWS::STOP){
      if(custom==KWS::EXTRA1)profile.extra1=action;else profile.extra2=action;
      profileDirty=true;saveProfile();Serial.println("Esleme kaydedildi");
    }else Serial.println("Gecersiz esleme");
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
    if(!nvsOK||!prefs.clear()){Serial.println("NVS silinemedi");return;}
    profileJournal.reset();portablePending=false;network.resetNetwork();profile=Profile();pet.s=PetState();pet.target=pet.lastResult=0;petDirty=brainDirty=growthDirty=false;brain=Learn::Brain();growth.reset();undoLabel=-1;lesson.abort();closeAll();loadFactory(proto);audio.setVolume(profile.volume);teaching=-1;profileDirty=false;resetCapture();Serial.println("Fabrika ayarlarina donuldu; karti yeniden baslat");
  }else Serial.println("Bilinmeyen komut; help yaz");
}
void phoneCommand(const char* s,bool authorizedSettings){
  uint32_t now=millis();
  if(!strcmp(s,"status"))return;
  if(!authorizedSettings&&!Protocol::webAllowed(s))return;
  uint32_t ordinal;if(Protocol::day(s,ordinal)){setGrowthDay(ordinal);return;}
  if(Protocol::clock(s,ordinal)){sleepClock.set(ordinal,now);return;}
  if(!strcmp(s,"syncshow")){if(authorizedSettings){growth.pause();syncAt=now;syncUntil=now+12000;if(!syncUntil)syncUntil=1;syncWakeUntil=0;}return;}
  if(!strcmp(s,"syncabort")){if(authorizedSettings)syncUntil=syncWakeUntil=0;return;}
  if(!strcmp(s,"syncdone")){if(authorizedSettings&&!portablePending&&syncUntil&&(int32_t)(syncUntil-now)>0){
    syncUntil=0;if(off)powerOn();sleeping=false;standby=false;lastActivity=now;
    syncWakeUntil=now+4000;if(!syncWakeUntil)syncWakeUntil=1;setMood(JOY,2400);
    linkCardUntil=0;face.power(true);
  }return;}
  if(!strncmp(s,"sync ",5)){if(authorizedSettings)importPortable(s+5);return;}
  if(!strcmp(s,"fwcheck")){if(authorizedSettings)network.requestFirmwareCheck();return;}
  if(!strcmp(s,"wifiap")){network.startWifi(true);return;}
  if(!strcmp(s,"wifista")){network.startWifi(false);return;}
  if(!strcmp(s,"wifioff")){network.stopWifi();return;}
  if(!strcmp(s,"wififorget")){if(authorizedSettings)network.forgetWifi();return;}
  if(!strcmp(s,"cancelteach")&&authorizedSettings){char c[]="cancel";command(c);return;}
  if(!strcmp(s,"off")){startBye();return;}
  int v=0;
  if(!strcmp(s,"ping"))return;                                // yalniz "buradayim"; mino_net.h gordu
  if(!strcmp(s,"link")){const bool fresh=phone.open(now)==Live::Link::JOINED;live.resync();if(fresh)joined();return;}
  if(!strcmp(s,"unlink")){if(phone.close()==Live::Link::LEFT)parted(false);return;}
  if(!strcmp(s,"pic")){live.again();return;}
  if(Protocol::number(s,"evt ",v)){live.replay(uint8_t(v));return;}
  if(s[0]=='t'&&s[1]>='1'&&s[1]<='5'&&!s[2]){onTouch(s[1]-'0',false,true);return;}
  if(!strcmp(s,"stroke")){                                    // ekrandaki basi oksamak: soru, menu ve derste yanit sayilmaz
    if(teaching<0&&!lesson.active()&&!ask.active()&&!menu.open&&dance<0&&danceWait<0&&tour<0&&scene.id!=Scene::BYE)onTouch(2,false,true);
    return;
  }
  if(teaching>=0||lesson.active())return;
  if(authorizedSettings&&(!strcmp(s,"lesson")||!strcmp(s,"quiz"))){char c[8];snprintf(c,sizeof(c),"%s",s);command(c);return;}
  if(authorizedSettings&&(!strcmp(s,"teachhey")||!strcmp(s,"teachunknown"))){
    if(!strcmp(s,"teachhey")){char c[]="teach hey";command(c);}
    else {char c[]="teach unknown";command(c);}
    return;
  }
  if(authorizedSettings&&Protocol::number(s,"teach ",v)){if(v<KWS::CLASSES){char c[24];snprintf(c,sizeof(c),"teach %s",KWS::names[v]);command(c);}return;}
  if(!strncmp(s,"config ",7)){
    Protocol::Settings cfg{};
    if(authorizedSettings&&Protocol::parseSettings(s+7,cfg)){
      if(strcmp(pet.s.robotName,cfg.name)){memset(&proto[KWS::HEY],0,sizeof(proto[KWS::HEY]));saveProto(KWS::HEY);}
      strcpy(pet.s.robotName,cfg.name);profile.bond=cfg.bond;peakBond();profile.volume=cfg.volume;profile.playful=cfg.playful;pet.s.online=cfg.online;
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
  if(!strncmp(s,"bond ",5)){if(authorizedSettings&&parseNumber(s+5,v)&&v>=0&&v<=100){profile.bond=v;peakBond();profileDirty=true;saveProfile();}return;}
  if(!strncmp(s,"volume ",7)){if(authorizedSettings&&parseNumber(s+7,v)&&v>=0&&v<=100){profile.volume=v;audio.setVolume(v);profileDirty=true;saveProfile();}return;}
  if(!strncmp(s,"mode ",5)){if(authorizedSettings&&(!strcmp(s+5,"play")||!strcmp(s+5,"calm"))){profile.playful=!strcmp(s+5,"play");profileDirty=true;saveProfile();}return;}
  if(!strncmp(s,"online ",7)){if(authorizedSettings&&parseNumber(s+7,v)&&(v==0||v==1)){pet.s.online=v;petDirty=true;saveProfile();}return;}
  if(!strncmp(s,"aiask ",6)){if(authorizedSettings&&pet.s.online&&Learn::onlineAI(brain.level)&&!off&&!sleeping)network.requestAI(s+6,brain.level);return;}
  if(!strncmp(s,"ai ",3)){
    if(!authorizedSettings||!pet.s.online||!Learn::onlineAI(brain.level))return;
    const char* a=s+3;
    if(!strcmp(a,"happy"))react(KWS::HAPPY,false);
    else if(!strcmp(a,"sad"))react(KWS::SAD,false);
    else if(!strcmp(a,"surprise"))react(KWS::SURPRISE,false);
    else if(!strcmp(a,"heart"))react(KWS::HEART,false);
    else if(!strcmp(a,"wink"))react(KWS::WINK,false);
    else if(!strcmp(a,"dance"))react(KWS::DANCE,false);
    else if(!strcmp(a,"sleep"))react(KWS::SLEEP,false);
    else if(!strcmp(a,"wake"))react(KWS::WAKE,false);
    return;
  }
  if(off||scene.id==Scene::BYE){                              // kapaliyken yalniz "wake" ise yarar
    if(!strcmp(s,"wake")){if(off)powerOn();else cancelBye();}
    return;
  }
  if(Protocol::number(s,"act ",v)){if(v>=1&&v<=KWS::STOP)react(v);}
  else if(!strcmp(s,"feed")){
    if(pet.feed(now)){recordMemory(Learn::M_FEED);petDirty=true;changeBond(2);react(KWS::HAPPY);}
  }else if(!strcmp(s,"pet")){
    if(pet.pet(now)){recordMemory(Learn::M_TOUCH);petDirty=true;onTouch(2,true);}
  }else if(!strcmp(s,"game")){
    if(brain.level>=2&&pet.game(now,(uint8_t)random(1,4))){recordMemory(Learn::M_GAME);petDirty=true;react(KWS::STATUS);}
  }else if(!strcmp(s,"g1")||!strcmp(s,"g2")||!strcmp(s,"g3")){
    int result=brain.level>=2?pet.guess(now,s[1]-'0'):-1;if(result>=0){petDirty=true;if(result)react(KWS::REWARD);else react(KWS::SURPRISE);}
  }else if(!strcmp(s,"sleep"))react(KWS::SLEEP);
  else if(!strcmp(s,"wake"))react(KWS::WAKE);
  else if(!strcmp(s,"dance"))react(KWS::DANCE);
  else if(!strncmp(s,"dance",5)&&s[5]>='1'&&s[5]<'1'+Dance::COUNT&&!s[6]){nextDance=s[5]-'1';react(KWS::DANCE);nextDance=-1;}
  else if(!strcmp(s,"faces")){char c[]="face tour";command(c);}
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
void maintenanceCommand(char* s);
void pollSerial(){
  while(Serial.available()){
    char ch=Serial.read();
    if(ch=='\r')continue;
    if(ch=='\n'){if(!inputOverflow&&inputLen){input[inputLen]=0;if(bootBlocked)maintenanceCommand(input);else command(input);}inputLen=0;inputOverflow=false;}
    else if(inputLen<sizeof(input)-1&&!inputOverflow)input[inputLen++]=ch;
    else inputOverflow=true;
  }
}
// Do not attach servo PWM, start BLE / Wi-Fi, or celebrate until boot validation
// is complete. Old phone clients use version match as a success signal.
void startNormalBoot(){
  motion.begin();
  lastActivity=millis();nextIdle=lastActivity+16000;nextVoice=lastActivity+1100;
  network.attach(&live,&phone);
  Serial.println("MINO v" MINO_FW_VERSION " | Gelisim etkin gunluk iletisime bagli; ders COCUK evresinde acilir.");
  pet.begin(millis());network.begin();
  help();stats();
  scene.begin(Scene::HELLO,millis());                         // gozlerini acar, goz kirpar, merhaba der
}
void bootFault(const char* why){
  bootBlocked=true;bootWhy=why;
  Serial.printf("MINO KURULUM HATASI: %s. NVS korunuyor; USB bakim gerekli.\n",why);
  // Leave the existing journal and intent available for diagnosis. If the
  // bootloader supports rollback, it alone selects its known-valid image.
  if(!MinoBoot::rollback())Serial.println("Otomatik geri donus bu durumda kullanilamiyor");
}
// Kurulum hatasinda robot durur ama USB seri bakim komutlari calisir. Ag, servo ve
// normal komutlar acilmaz; kayitlar yalniz "reset YES" ile bilerek silinir.
void maintenanceCommand(char* s){
  if(!strcmp(s,"stats")||!strcmp(s,"help")){
    Serial.printf("Bakim: neden=%s surum=%s nvs=%s kayit=%s ota_niyeti=%s bekleyen_imaj=%s\n",bootWhy,MINO_FW_VERSION,
      nvsOK?"acik":"acilamadi",profileJournal.corrupt()?"okunamiyor":profileJournal.loaded()?"tamam":"yok",
      bootHasIntent?(bootIntentValid?"var":"gecersiz"):"yok",MinoBoot::pending()?"evet":"hayir");
    Serial.println("Bakim komutlari: stats | restart | reset YES (profil, ogretilenler, eslesme ve Wi-Fi silinir)");
  }
  else if(!strcmp(s,"restart")){Serial.println("Yeniden baslatiliyor");ESP.restart();}
  else if(!strcmp(s,"reset YES")){
    if(!nvsOK||!prefs.clear()){Serial.println("NVS silinemedi; karti tamamen silip USB ile yeniden yukle");return;}
    network.resetNetwork();Serial.println("Fabrika ayarlarina donuldu; yeniden baslatiliyor");ESP.restart();
  }
  else Serial.println("Kurulum hatasi: yalniz stats | restart | reset YES");
}
void bootCard(bool failed){
  Expr::Card c;c.eyes=failed?SADNESS:CURIOUS;c.cap=failed?"KURULUM HATASI":"KURULUM KONTROL";
  c.word=failed?"BAKIM GEREKLI":"LUTFEN BEKLEYIN";
  c.foot=failed?"USB BAKIM":"GELISIM KORUNUYOR";
  face.card(c);
}
void setup(){
#if ARDUINO_USB_CDC_ON_BOOT
  // USB takili ama seri pencere kapaliyken yazma, varsayilan ayarda donguyu 100 ms bekletir; boyun titrer.
  Serial.setTxBufferSize(1024);Serial.setTxTimeoutMs(15);
#endif
  Serial.begin(115200);delay(300);
  loadData();
  bootPending=MinoBoot::pending();
  uint32_t otaBoot=0;
  bootHasIntent=nvsOK&&prefs.isKey("otaBoot");
  bootIntentValid=bootHasIntent&&prefs.getBytesLength("otaBoot")==sizeof(otaBoot)&&
                  prefs.getBytes("otaBoot",&otaBoot,sizeof(otaBoot))==sizeof(otaBoot);
  // Intent may be left by an interruption before slot selection or by the
  // bootloader's own rollback. The old image must not report success.
  if(bootIntentValid&&otaBoot!=MINO_FW_CODE&&!bootPending){
    Serial.println("OTA kesintisi veya bootloader geri donusu: mevcut surum korunuyor.");
    if(prefs.remove("otaBoot"))bootHasIntent=bootIntentValid=false;
    else bootIntentValid=false; // do not silently ignore an NVS failure
  }
  bootIntentValid=bootIntentValid&&otaBoot==MINO_FW_CODE;
  randomSeed(esp_random());
  touch.begin();
  if(Config::ENABLE_HAPTIC){pinMode(Config::HAPTIC,OUTPUT);digitalWrite(Config::HAPTIC,LOW);}
  bootFaceOK=face.begin();
  if(!bootFaceOK)Serial.println("OLED bulunamadi: SDA=4, SCL=5, 3V3, GND ve MINO_OLED_SH1106 secimini kontrol et");
  if(!audio.begin())Serial.println("I2S mikrofon acilamadi; 5 sn arayla yeniden denenecek");
  audio.setVolume(profile.volume);
  bootTrial.begin(bootHasIntent||bootPending,millis());
  // NVS acilamazsa v0.9.6 gibi kalici kayit olmadan calisir. Bekleyen OTA imajinda
  // saglik kontrolu NVS ister; basarisiz olursa bootloader eski imaja doner.
  if(!nvsOK&&bootTrial.result()==MinoBoot::NORMAL)Serial.println("UYARI: NVS acilamadi; Mino kalici kayit olmadan calisiyor.");
  if(nvsOK&&profileJournal.corrupt())bootFault("NVS iki kayit da okunamiyor");
  else if(bootHasIntent&&!bootIntentValid)bootFault("OTA niyeti okunamiyor veya uyumsuz");
  else if(bootTrial.result()==MinoBoot::CHECKING)bootCard(false);
  else startNormalBoot();
}
bool validateBoot(uint32_t now){
  if(bootBlocked){pollSerial();bootCard(true);delay(10);return false;}
  if(bootTrial.result()!=MinoBoot::CHECKING)return true;
  audio.retryRx(now);
  const bool healthy=nvsOK&&profileJournal.loaded()&&bootFaceOK&&(!Config::ENABLE_MIC||audio.listening());
  const auto result=bootTrial.tick(now,healthy);
  if(result==MinoBoot::READY){
    if(bootHasIntent&&!prefs.remove("otaBoot")){bootFault("OTA niyeti silinemedi");return false;}
    if(!MinoBoot::confirm(bootPending)){bootFault("bootloader onayi basarisiz");return false;}
    updatedBoot=true;
    Serial.println("OTA acilis kontrolu basarili");
    startNormalBoot();
  }else if(result==MinoBoot::FAILED)bootFault("acilis saglik kontrolu");
  else bootCard(false);
  delay(5);return false;
}
void sceneTick(uint32_t now){
  if(scene.id==Scene::NONE)return;
  const Scene::Cue c=scene.cue(now);
  if(c==Scene::CHIME)motion.buzzPattern(2,110,160);
  if(!muted){
    if(c==Scene::CHIME)audio.tune(Tune::BOOT);
    else if(c==Scene::TUNE)audio.tune(Tune::BYE);
    else if(c==Scene::VOICE)say(scene.id==Scene::HELLO?KWS::HELLO:KWS::SAD);   // "Merhaba! Ben Mino!" / "Aaa, uzuldum."
  }
  const Scene::Key& k=scene.key(now);motion.pose(k.pan,k.tilt);
  if(!scene.over(now))return;
  motion.endPose();
  if(scene.id==Scene::BYE){powerOff();return;}
  scene.end();lastActivity=now;nextVoice=now+Config::QUIET_MS;setMood(JOY,updatedBoot?6000:1500);if(updatedBoot){updatedBoot=false;chirp(Tune::OK);}
}
void danceTick(uint32_t now){
  if(danceWait>=0&&!audio.playing()){                         // "Haydi dans!" bitti
    dance=lastDance=danceWait;danceWait=-1;danceAt=now;danceSeed=esp_random();
    chirp(Dance::MOVES[dance].song,Dance::duration(dance));Serial.printf("Dans: %s\n",Dance::MOVES[dance].name);
  }
  if(dance<0)return;
  const Dance::Pose p=Dance::at(dance,danceSeed,now-danceAt);
  motion.pose(p.pan,p.tilt);lastActivity=now;setMood(p.mood,400);
  if(p.done){recordMemory(Learn::M_DANCE);motion.endPose();dance=-1;likeUntil=now+6000;setMood(JOY,1800);}
}
void lessonTick(uint32_t now){
  if(!lesson.active())return;
  lastActivity=now;int save=-1;static Learn::Lesson::Phase before=Learn::Lesson::IDLE;
  lesson.tick(now,save);if(save>=0)saveProto(save);
  if(lesson.phase!=before&&lesson.phase==Learn::Lesson::REPORT){
    if(lessonEvidence&&brain.lessons<65535)brain.lessons++;
    lessonEvidence=false;const int lv=brain.level;brainDirty=true;saveProfile();
    live.event(Live::E_LESSON,lv,lesson.right,lesson.asked);
    Serial.printf("Ders bitti: %u/%u dogru, seviye %s\n",lesson.right,lesson.asked,Learn::levelName(lv));
  }
  before=lesson.phase;
  if(!lesson.active()){setMood(lesson.score()>=80?STARRY:JOY,2500);audio.refreshRx();}
}
void lessonCard(uint32_t now){
  using L=Learn::Lesson;Expr::Card c;static char word[24];const int l=lesson.label();
  if(l==KWS::HEY)snprintf(word,sizeof(word),"HEY %.17s",pet.s.robotName);else snprintf(word,sizeof(word),"%s",Learn::title(l));
  c.word=word;c.done=lesson.got;c.total=lesson.need;c.foot="1:GEÇ 2:GERİ AL";
  static char level[28];snprintf(level,sizeof(level),"SEVİYE: %s",Learn::levelName(brain.level));
  switch(lesson.phase){
    case L::INTRO:c.cap="DERS ZAMANI";c.word="HAZIR OL";c.total=0;c.foot=level;c.eyes=JOY;break;
    case L::SAY:c.cap=l==KWS::UNKNOWN?"RASTGELE KELİME":"BUNU SÖYLE";if(l==KWS::UNKNOWN)c.word="SERBEST";c.bar=int8_t(lesson.bar(now));break;
    case L::GOOD:c.cap="ÖĞRENDİM!";c.foot="";c.eyes=JOY;break;
    case L::AGAIN:c.cap="FARKLI GELDİ";c.foot="BİR DAHA SÖYLE";c.eyes=SADNESS;break;
    case L::QUIZ:c.cap="SINAV: SÖYLE";c.done=lesson.asked;c.total=lesson.quizN;c.foot="1:GEÇ UZUN:BİTİR";c.bar=int8_t(lesson.bar(now));break;
    case L::RIGHT:c.cap="DOĞRU!";c.done=lesson.asked+1;c.total=lesson.quizN;c.foot="";c.eyes=JOY;break;
    case L::WRONG:c.cap="TANIYAMADIM";c.done=lesson.asked+1;c.total=lesson.quizN;c.foot="BUNU DA ÖĞRENDİM";c.eyes=SADNESS;break;
    default:c.cap="DERS BİTTİ";c.total=0;c.foot=level;c.eyes=JOY;
      if(lesson.asked)snprintf(word,sizeof(word),"%%%d",lesson.score());else snprintf(word,sizeof(word),"AFERİN");
      break;
  }
  if(lesson.listening()&&lesson.hint==L::LOUDER)c.foot="DAHA YÜKSEK SESLE";
  if(lesson.listening()&&lesson.hint==L::SOFTER)c.foot="DAHA ALÇAK SESLE";
  face.card(c);
}
Mood idleMood(uint32_t now){
  const int r=random(100);
  if(pet.s.energy<30)return YAWN;
  if(pet.s.food<35)return HUNGRY;
  if(brain.level==1)return profile.bond<50?(r<65?SCARED:SHY):(r<70?CURIOUS:JOY);
  if(brain.level==2)return profile.bond<45?CURIOUS:(r<60?JOY:LOVE);
  if(brain.level==3)return r<55?PLAYFUL:r<80?COOL:r<95?MUSIC:ANGRY;
  if(brain.level==4)return brain.accuracy()>=70?(r<65?THINK:PROUD):(r<60?CURIOUS:THINK);
  if(brain.level==7)return r<45?THINK:r<75?CONFUSED:YAWN;
  if(brain.level==8)return profile.bond>=60?(r<65?LOVE:STARRY):(r<65?CURIOUS:THINK);
  if(now-lastActivity>100000)return r<50?BORED:YAWN;
  if(profile.bond>75&&r<45)return r<20?STARRY:r<32?PROUD:MUSIC;
  return r<60?CURIOUS:r<75?THINK:r<88?COOL:PLAYFUL;
}
void render(uint32_t now){
  if(scene.id==Scene::BYE){face.bye(scene.time(now));return;}
  if(network.pairing()){char id[18],code[7],foot[22];snprintf(id,sizeof(id),"MINO-%s",network.pairingId());snprintf(code,sizeof(code),"%06lu",(unsigned long)(network.pairCode()%1000000u));snprintf(foot,sizeof(foot),"KOD %us / %us",network.pairSeconds(now)%31u,network.windowSeconds(now)%121u);Expr::Card c;c.cap=id;c.word=code;c.foot=foot;c.eyes=CURIOUS;c.bar=int8_t(network.pairSeconds(now)*100/30);face.card(c);return;}
  if(syncUntil){if((int32_t)(syncUntil-now)>0){
    Expr::Card c;c.cap="ESITLENIYOR";c.word="MINO";c.foot="LUTFEN BEKLE";c.eyes=CURIOUS;c.bar=int8_t(((now-syncAt)/18)%101);face.card(c);return;
  }syncUntil=0;}
  Expr::Opts o;o.speaking=audio.speaking();o.bond=profile.bond;
  if(const uint32_t held=touch.held(now)){                    // parmak basili: ne olacagini onceden goster
    Expr::Card c;c.cap=lesson.active()?"BIRAK: DERS BİTER":sleeping?"BIRAK: UYANIR":"BIRAK: UYUR";c.word=held>=Config::HOLD_PAIR_MS?"ESLESTIR":"5s ESLESTIR";c.foot=held>=Config::HOLD_PAIR_MS?"BIRAK / 8s KAPAT":"TUT: 8s KAPAT";
    c.eyes=SADNESS;c.bar=int8_t(min<uint32_t>(100,(held-Config::HOLD_SLEEP_MS)*100/(Config::HOLD_OFF_MS-Config::HOLD_SLEEP_MS)));face.card(c);return;
  }
  static char newFirmware[16]={};static uint32_t fwCardUntil=0;
  if(!sleeping&&scene.id==Scene::NONE&&!lesson.active()&&!ask.active()&&!menu.open&&dance<0&&teaching<0){
    if(network.firmwareNotice(newFirmware,sizeof(newFirmware)))fwCardUntil=now+5000u;
    if(fwCardUntil&&(int32_t)(fwCardUntil-now)>0){Expr::Card c;c.cap="YENI YAZILIM";c.word=newFirmware;c.foot="USB / APP KONTROL";c.eyes=JOY;face.card(c);return;}
  }
  if(scene.id==Scene::HELLO){const Scene::Key& k=scene.key(now);o.bond=0;o.gaze=k.gaze;o.open=k.open;face.draw(k.mood,o);return;}
  if(linkCardUntil){if((int32_t)(linkCardUntil-now)>0&&!sleeping){face.link(now-linkAt);return;}linkCardUntil=0;}
  if(lesson.active()){lessonCard(now);return;}
  if(ask.active()){Expr::Card c;c.cap="BUNU MU DEDİN?";c.word=Learn::title(ask.label);c.foot="1:EVET 2:HAYIR";c.bar=int8_t(ask.bar(now));face.card(c);return;}
  if(menu.open){Expr::Card c;c.cap=menu.caption();c.word=menu.word(muted);c.foot="1:SONRAKİ 2:SEÇ";c.bar=int8_t(menu.bar(now));c.eyes=JOY;face.card(c);return;}
  if(tour>=0){face.draw(Mood(tour),o,Expr::LOOKS[tour].title);return;}
  if(dance>=0){const Dance::Pose p=Dance::at(dance,danceSeed,now-danceAt);o.gaze=p.pan/2;}   // gozler de dansa katilir
  if(sleeping&&now-sleepAt>=Config::SLEEP_ANIM_MS){face.clock(sleepClock.known(),sleepClock.minute(),now/60000u);return;}
  if(!sleeping&&weatherUntil&&(int32_t)(weatherUntil-now)>0&&teaching<0&&!captureLen&&!audio.playing()){face.drawWeather(weatherTemp,weatherCode);return;}
  const Mood baseline=pet.s.energy<15?SLEEPY:pet.s.food<20?HUNGRY:profile.bond>75?JOY:NEUTRAL;
  Mood displayed=sleeping?((int32_t)(yawnUntil-now)>0?YAWN:SLEEPY):((int32_t)(now-moodUntil)<0?mood:baseline);
  if(teaching>=0||captureLen)displayed=LISTEN;
  face.draw(displayed,o,nullptr,captureLen?80:Config::FRAME_MS);   // ses kaydi sirasinda daha seyrek ciz
}
// Robotun o anki hali: uygulama bunu ve ekran goruntusunu alir.
void liveTick(uint32_t now){
  using namespace Live;
  static bool wasSleep=false,wasOff=false;static int wasDance=-1;static uint32_t infoAt=0;
  if(!sleeping)standby=false;
  if(off!=wasOff){wasOff=off;live.event(off?E_OFF:E_ON);}
  if(sleeping!=wasSleep){wasSleep=sleeping;live.event(sleeping?E_SLEEP:E_WAKE,0,standby);}
  if(dance!=wasDance){wasDance=dance;if(dance>=0)live.event(E_DANCE,dance);}
  visible=face.shownMood();
  State s;s.mood=visible;s.pan=motion.panHalf();s.tilt=motion.tiltHalf();
  s.flags=uint8_t((sleeping?F_SLEEP:0)|(off?F_OFF:0)|(audio.speaking()?F_SPEAK:0)|(captureLen?F_HEAR:0)|(muted?F_MUTE:0)|(standby?F_STANDBY:0)|(motion.ready()?F_NECK:0)|(phone.on()?F_LINK:0));
  if(scene.id!=Scene::NONE)s.activity=scene.id==Scene::HELLO?A_HELLO:A_BYE;
  else if(lesson.active()){s.activity=A_LESSON;s.detail=lesson.phase;const int l=lesson.label();s.label=uint8_t(l<0?255:l);}
  else if(dance>=0||danceWait>=0){s.activity=A_DANCE;s.detail=uint8_t(dance>=0?dance:danceWait);}
  else if(ask.active()){s.activity=A_ASK;s.label=uint8_t(ask.label);}
  else if(menu.open){s.activity=A_MENU;s.detail=uint8_t(menu.index());}
  else if(tour>=0){s.activity=A_TOUR;s.detail=uint8_t(tour);}
  else if(teaching>=0){s.activity=A_TEACH;s.label=uint8_t(teaching);}
  else if(weatherUntil&&(int32_t)(weatherUntil-now)>0)s.activity=A_WEATHER;
  s.food=pet.s.food;s.energy=pet.s.energy;s.bond=profile.bond;s.game=pet.lastResult;s.wins=pet.s.wins;s.level=brain.level;s.growth=Learn::growthProgress(brain.activeSeconds);
  live.set(s);
  if(now-infoAt>=500){infoAt=now;uint8_t c[KWS::CLASSES];for(int i=0;i<KWS::CLASSES;i++)c[i]=proto[i].count;live.setInfo(c,brain.level,brain.favourite(),brain.lessons,brain.accuracy());}
  if(phone.on())if(const uint8_t* b=face.buffer())live.capture(now,b);
  network.pump(now);
}
void loop(){
  uint32_t now=millis();if(!validateBoot(now))return;
  sleepClock.tick(now);network.otaTick(now);
  static bool otaWas=false,otaMarker=false;
  static MinoOTA::TouchDecision decision;
  const bool pressed=digitalRead(Config::TOUCH)==(Config::TOUCH_ACTIVE_HIGH?HIGH:LOW);
  if(network.otaBusy()){
    if(!otaWas){otaWas=true;otaMarker=false;decision.reset(pressed,now);syncUntil=syncWakeUntil=weatherUntil=linkCardUntil=0;growth.pause();closeAll();if(lesson.active())endLesson();teaching=-1;scene.end();resetCapture();audio.cancel();motion.suspend();touch.begin();profileDirty=petDirty=brainDirty=true;saveProfile();}
    if(network.otaWaiting()){
      const auto answer=decision.tick(pressed,now);
      if(answer==MinoOTA::TouchDecision::YES||network.otaAppApproval())network.otaApprove(nvsOK&&!profileDirty&&!petDirty&&!brainDirty);
      else if(answer==MinoOTA::TouchDecision::NO)network.otaDecline();
    }
    if(network.otaDeclined()){setMood(SADNESS,4500);face.setLinked(false);Expr::Opts o;face.draw(SADNESS,o);}
    else {
      Expr::Card c;c.eyes=network.otaWaiting()?CURIOUS:JOY;
      if(network.otaWaiting()){c.cap="GÜNCELLEME";c.word="Güncelleme Yükle";c.foot="(1) HAYIR - (2) EVET";if(decision.awaitingSecond())c.bar=decision.remaining(now);}
      else if(network.otaInstalling()){c.cap="LÜTFEN BEKLEYİNİZ";c.word="KURULUM";c.foot="YENİDEN BAŞLAYACAK";}
      else{c.cap="GÜNCELLEME";c.word="İNDİRİLİYOR";c.foot="GÜCÜ KESME";c.bar=int8_t(network.otaPercent());}
      face.power(true);face.setLinked(false);face.card(c);
    }
    if(network.otaInstalling()&&!network.otaCommitted()&&!otaMarker){
      const uint32_t v=network.otaVersion();uint32_t verify=0;
      otaMarker=nvsOK&&prefs.putBytes("otaBoot",&v,sizeof(v))==sizeof(v)&&
        prefs.getBytes("otaBoot",&verify,sizeof(verify))==sizeof(verify)&&verify==v;
      network.otaPrepareCommit(otaMarker);
      if(!otaMarker&&nvsOK&&prefs.isKey("otaBoot")&&!prefs.remove("otaBoot"))Serial.println("OTA niyeti temizlenemedi");
    }
    NetCommand ignored;while(network.pop(ignored)){}
    if(phone.on())if(const uint8_t* frame=face.buffer())live.capture(now,frame);
    network.pump(now);delay(5);return;
  }
  if(otaWas){
    // Download was aborted or cancelled before reboot. Remove only our own
    // read-back verified intent; retain it if power loss makes this impossible.
    if(otaMarker&&nvsOK&&!prefs.remove("otaBoot"))Serial.println("OTA niyeti temizlenemedi");
    otaWas=false;growth.pause();lastActivity=millis();touch.begin();if(network.otaDeclined()){sleeping=false;off=false;syncUntil=syncWakeUntil=weatherUntil=linkCardUntil=0;nextIdle=now+6000;setMood(SADNESS,4500);}}
  const uint8_t previous=brain.level;
  if(growth.tick(now,phone.on()&&!sleeping&&!off&&!syncUntil&&scene.id==Scene::NONE,brain,Learn::milestoneReady(brain,Learn::known(proto),pet.s.rounds))){
    brainDirty=growthDirty=true;
    if(previous!=brain.level){
      live.event(Live::E_GROWTH,brain.level,Learn::growthProgress(brain.activeSeconds)-1);
      Serial.printf("Gelisim: %s (%lu saat)\n",Learn::levelName(brain.level),(unsigned long)(brain.activeSeconds/3600));
      if(!audio.playing()&&!lesson.active()&&dance<0){setMood(STARRY,2200);chirp(Tune::LEVEL);}
      saveProfile(); // developmental milestone persisted immediately
    }
  }
  pollSerial();now=millis();motion.tick();
  if(!off&&pet.update(now,sleeping))petDirty=true;
  char state[24];pet.status(state,sizeof(state),profile.bond,sleeping||off);
  static uint32_t cfgAt=0;if(now-cfgAt>=500){cfgAt=now;publishPortable();network.settingsState(pet.s.robotName,profile.bond,profile.volume,profile.playful,pet.s.online,proto[KWS::HEY].count,proto[KWS::UNKNOWN].count);}
  network.tick(state);
  NetCommand msg;if(network.pop(msg)){phoneCommand(msg.text,msg.viaBle);memset(&msg,0,sizeof(msg));}
  char aiAction[12];if(network.aiAction(aiAction,sizeof(aiAction))&&pet.s.online&&Learn::onlineAI(brain.level)&&!off&&!sleeping&&!network.pairing()){char request[16];snprintf(request,sizeof(request),"ai %.11s",aiAction);phoneCommand(request,true);}
  int t=touch.tick();if(t)onTouch(t);
  // Baglanti durumunu cizimden once, canli kareyi cizimden sonra guncelle.
  now=millis();
  using Live::Link;
  if(phone.tick(now)==Link::LOST)parted(true);
  if(network.pairing()){lastActivity=now;face.power(true);render(now);delay(5);return;}
  face.setLinked(phone.on());
  if(off){liveTick(millis());delay(5);return;}                                   // ekran, ses, mikrofon ve servo kapali; USB, telefon ve dokunma acik
  now=millis();sceneTick(now);if(off){liveTick(millis());return;}
  danceTick(now);lessonTick(now);
  if(syncWakeUntil){
    if((int32_t)(syncWakeUntil-now)<=0)syncWakeUntil=0;
    else if(!sleeping&&!lesson.active()&&teaching<0&&dance<0&&danceWait<0&&!audio.playing()&&scene.id==Scene::NONE&&!touch.held(now)){
      motion.gesture(SHAKE);setMood(JOY,2400);syncWakeUntil=0;
    }
  }
  if(ask.tick(now)){live.event(Live::E_ANSWER,0,2);Serial.println("Cevap yok: hicbir sey ogrenilmedi");}
  menu.tick(now);
  if(tour>=0&&now-tourAt>=1500){tourAt=now;lastActivity=now;if(++tour>=MOODS)tour=-1;}
  const bool busy=teaching>=0||scene.id!=Scene::NONE||lesson.active()||ask.active()||menu.open||tour>=0||dance>=0||danceWait>=0;
  if(teaching>=0&&now-teachStart>15000){teaching=-1;resetCapture();setMood(NEUTRAL);Serial.println("Ogretme suresi doldu; yeniden dene");}
  // Ders, dans veya menuden hemen sonra kendiliginden kipirdamasin; bas oynarken mikrofon kapali, ilk sozu kacirir.
  if(busy&&(int32_t)(nextIdle-now)<6000)nextIdle=now+6000;
  if(!busy&&!sleeping&&!captureLen&&!audio.playing()){
    if(now-lastActivity>=Config::IDLE_SLEEP_MS){enterSleep();}
    else if(profile.playful&&(int32_t)(now-nextIdle)>=0){
      nextIdle=now+(brain.level==3?random(9500,17000):brain.level==7?random(30000,50000):random(18000,35000));
      if(!motion.noisy()){
        if(now-lastActivity>=100000u&&!attentionBuzz){motion.buzzPattern(2,70,170);attentionBuzz=true;}
        motion.gesture(profile.bond>50?LOOK:TILT_MOVE);setMood(idleMood(now),2400);
      }
    }
  }
  // Growth checkpoints must not wait for a long lesson/menu/dance to end.
  // Keep the normal interval and never disturb speech capture or playback.
  if(now-lastSave>=Config::SAVE_INTERVAL&&(profileDirty||petDirty||brainDirty)&&!captureLen&&!audio.playing()&&(!busy||growthDirty))saveProfile();
  if(!sleeping&&now-lastActivity<100000u)attentionBuzz=false;
  face.power(true); // uyku saati karanlik ve kaydirilmali; tam kapanista ekran kapali kalir
  render(now);
  liveTick(millis());   // OLED tamponu ve mimik ayni sunulan kareye aittir
  listenBlock();
}

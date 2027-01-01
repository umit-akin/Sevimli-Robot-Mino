#pragma once
#if defined(MINO_LOCAL_SIMULATOR) && !defined(ARDUINO_ARCH_ESP32)
#include <mino_net_sim.h>
#else
#include "net_config.h"
#include "protocol.h"
#include "live.h"
#include "pairing.h"
#include "ota_receiver.h"
#include <Arduino.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#if MINO_ENABLE_WIFI
#include <WiFi.h>
#endif
#if MINO_ENABLE_WIFI && MINO_ONLINE_SERVICES && defined(ARDUINO_ARCH_ESP32)
#include "online_services.h"
#endif
#if MINO_ENABLE_BLE
#include <NimBLEDevice.h>
#include "auth_crypto.h"
#include <atomic>
#include <mutex>
#endif
#define MINO_SVC_UUID "ea2c2200-7816-437e-8bd8-e2f04c39c501"
#define MINO_CMD_UUID "ea2c2201-7816-437e-8bd8-e2f04c39c501"
#define MINO_STA_UUID "ea2c2202-7816-437e-8bd8-e2f04c39c501"
#define MINO_CFG_UUID "ea2c2203-7816-437e-8bd8-e2f04c39c501"
#define MINO_LIVE_UUID "ea2c2204-7816-437e-8bd8-e2f04c39c501"
#define MINO_PROFILE_UUID "ea2c2205-7816-437e-8bd8-e2f04c39c501"
#define MINO_AUTH_UUID "ea2c2206-7816-437e-8bd8-e2f04c39c501"
struct NetCommand{char text[128];bool viaBle;uint16_t handle;uint32_t generation;bool auth;};
constexpr uint16_t MAX_COMMAND=sizeof(NetCommand::text)-1;
class MinoNetwork {
  QueueHandle_t q=nullptr;
  Live::Sender* live=nullptr;Live::Link* link=nullptr;
  char portable[121]={},settings[96]="MINO|25|35|1|0|-|off|0|0",state[24]="F070B025E080S0G0W000";
  char identity[13]={};Pairing::Window window;
#if MINO_ENABLE_WIFI
  struct WifiCred{uint8_t ver=1;char ssid[33]={};char pass[64]={};} wifiCred;
  bool wifiEnabled=false,wifiRunning=false;
  uint32_t wifiAttempt=0;
  void persistWifiEnabled(bool enabled){Preferences p;if(p.begin("minonet",false)){uint8_t v=enabled?1:0;p.putBytes("wifi_on",&v,1);p.end();}}
  void loadWifi(){Preferences p;if(p.begin("minonet",true)){
    WifiCred x;uint8_t enabled=0;
    if(p.getBytesLength("sta")==sizeof(x)&&p.getBytes("sta",&x,sizeof(x))==sizeof(x)&&x.ver==1&&memchr(x.ssid,0,sizeof(x.ssid))&&memchr(x.pass,0,sizeof(x.pass)))wifiCred=x;
    if(p.getBytes("wifi_on",&enabled,1)==1&&enabled==1)wifiEnabled=true;
    p.end();
  }}
  bool startStation(){
    if(wifiRunning)return true;
    if(!wifiCred.ssid[0]||ESP.getFreeHeap()<85000){Serial.println("Wi-Fi: ag bilgisi veya bos bellek yetersiz");return false;}
    WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.begin(wifiCred.ssid,wifiCred.pass);WiFi.setTxPower(MINO_WIFI_TX_POWER);
    WiFi.setAutoReconnect(true);wifiRunning=true;wifiAttempt=millis();return true;
  }
  void stopStation(){if(wifiRunning){WiFi.disconnect(true,false);WiFi.mode(WIFI_OFF);}wifiRunning=false;}
#endif
#if MINO_ENABLE_WIFI && MINO_ONLINE_SERVICES && defined(ARDUINO_ARCH_ESP32)
  OnlineServices outbound;
#endif
#if MINO_ENABLE_BLE
  static constexpr uint16_t NONE=0xffff;
  NimBLEServer* server=nullptr;
  NimBLECharacteristic *stateChar=nullptr,*cfgChar=nullptr,*profileChar=nullptr,*liveChar=nullptr,*authChar=nullptr;
  std::atomic<uint16_t> connected{NONE},authorized{NONE};
  std::atomic<uint32_t> generation{0},passkey{0},connectedAt{0};
  std::atomic<bool> gone{false};
  std::mutex authMutex;
#if defined(ARDUINO_ARCH_ESP32)
  OtaReceiver ota; QueueHandle_t oq=nullptr;bool otaAppYes=false;
  uint32_t otaGeneration=0;
  struct OtaPacket{uint16_t peer,n;uint32_t generation;uint8_t data[MinoOTA::MAX_FRAME];};
  NimBLECharacteristic* otaStatus=nullptr;
  char otaText[100]={};
  // Stock releases deliberately do not contain owner-specific remotely accessible services.
  bool otaStock()const{return strlen(MINO_MQTT_HOST)==0&&strlen(MINO_AI_URL)==0&&strlen(MINO_GITHUB_CA)==0;}
  class OtaCallbacks:public NimBLECharacteristicCallbacks{
    MinoNetwork* self;
   public:
    explicit OtaCallbacks(MinoNetwork* n):self(n){}
    void onWrite(NimBLECharacteristic* c,NimBLEConnInfo& i) override{
      const uint16_t h=i.getConnHandle();
      std::lock_guard<std::mutex> lock(self->authMutex);
      if(!i.isEncrypted()||!i.isAuthenticated()||h!=self->connected||h!=self->authorized||!self->oq)return;
      const auto v=c->getValue();if(v.size()<1||v.size()>MinoOTA::MAX_FRAME)return;
      OtaPacket f{};f.peer=h;f.generation=self->generation;f.n=v.size();memcpy(f.data,v.data(),f.n);xQueueSend(self->oq,&f,0);
    }
    void onRead(NimBLECharacteristic* c,NimBLEConnInfo& i) override{
      std::lock_guard<std::mutex> lock(self->authMutex);
      const uint16_t h=i.getConnHandle();set(c,i.isEncrypted()&&i.isAuthenticated()&&h==self->connected&&h==self->authorized?self->otaText:"");
    }
  } otaRx{this};
  void publishOta(){
    std::lock_guard<std::mutex> lock(authMutex);
    ota.status(otaText,sizeof(otaText),otaStock()&&owner[0]); // The read callback checks owner authorization.
  }
#endif
  bool ble=false;
  char owner[65]={},nonce[33]={},reply[80]={};
  static uint32_t randomWord(){return esp_random();}
  static void set(NimBLECharacteristic* c,const char* s){if(c)c->setValue(reinterpret_cast<const uint8_t*>(s),strlen(s));}
  void newChallenge(){
    uint8_t bytes[16];for(unsigned i=0;i<4;i++){uint32_t r=esp_random();memcpy(bytes+i*4,&r,4);}
    Pairing::encode(bytes,sizeof(bytes),nonce);snprintf(reply,sizeof(reply),"M1|%s|%s",identity,nonce);set(authChar,reply);
  }
  bool enqueue(const char* data,size_t n,uint16_t h,bool auth){
    NetCommand c{};if(!q||!n||n>=sizeof(c.text)||memchr(data,0,n))return false;
    c.viaBle=true;c.handle=h;c.generation=generation;c.auth=auth;memcpy(c.text,data,n);
    return xQueueSend(q,&c,0)==pdTRUE;
  }
  bool storeOwner(const char* key){
    Preferences p;if(!p.begin("minonet",false))return false;
    bool ok=p.putBytes("owner1",key,65)==65;p.end();
    if(ok)memcpy(owner,key,65);
    return ok;
  }
  void handleAuth(NetCommand& c){
    std::lock_guard<std::mutex> lock(authMutex);
    if(c.handle!=connected||c.generation!=generation||!nonce[0])return;
    char* s=c.text;char* first=strchr(s,'|');char* second=first?strchr(first+1,'|'):nullptr;
    char* third=second?strchr(second+1,'|'):nullptr;char serverNonce[33];memcpy(serverNonce,nonce,sizeof(nonce));nonce[0]=0;
    char proof[65]={};bool ok=false;
    if(first&&second){*first++=0;*second++=0;
      if(!strcmp(s,"P")&&third){*third++=0;
        if(Pairing::hex(second,64)&&Pairing::hex(third,32)&&window.matches(first,millis())&&
           Pairing::proof(second,"robot",identity,serverNonce,third,proof)&&storeOwner(second)){
          window.cancel();passkey=randomWord()%1000000u;ok=true;
        }
      }else if(!strcmp(s,"A")&&!third&&!window.active()&&Pairing::hex(owner,64)&&Pairing::hex(first,32)&&Pairing::hex(second,64)){
        char expected[65];ok=Pairing::proof(owner,"phone",identity,serverNonce,first,expected)&&Pairing::equal(expected,second,64)&&Pairing::proof(owner,"robot",identity,serverNonce,first,proof);
      }
    }
    if(ok&&connected==c.handle&&generation==c.generation){authorized=c.handle;snprintf(reply,sizeof(reply),"OK|%s",proof);}
    else{authorized=NONE;strcpy(reply,"ERR");}
    set(authChar,reply);
    memset(c.text,0,sizeof(c.text));
  }
  class RxCallbacks:public NimBLECharacteristicCallbacks{
    MinoNetwork* self;
   public:
    explicit RxCallbacks(MinoNetwork* s):self(s){}
    void onWrite(NimBLECharacteristic* c,NimBLEConnInfo& i)override{
      const uint16_t h=i.getConnHandle();if(h!=self->connected||!i.isEncrypted()||!i.isAuthenticated())return;
      const bool auth=c==self->authChar;
      if(!auth&&h!=self->authorized)return;
      auto v=c->getValue();self->enqueue(reinterpret_cast<const char*>(v.data()),v.size(),h,auth);
      if(auth){std::lock_guard<std::mutex> lock(self->authMutex);set(c,self->reply);}
    }
    void onRead(NimBLECharacteristic* c,NimBLEConnInfo& i)override{
      std::lock_guard<std::mutex> lock(self->authMutex);
      const bool safe=i.isEncrypted()&&i.isAuthenticated()&&i.getConnHandle()==self->connected;
      const bool allowed=safe&&i.getConnHandle()==self->authorized;
      if(c==self->authChar){set(c,safe?self->reply:"");return;}
      if(!allowed){set(c,"");return;}
      set(c,c==self->stateChar?self->state:c==self->cfgChar?self->settings:self->portable);
    }
  } rx{this};
  class ServerCallbacks:public NimBLEServerCallbacks{
    MinoNetwork* self;
   public:
    explicit ServerCallbacks(MinoNetwork* s):self(s){}
    void onConnect(NimBLEServer* b,NimBLEConnInfo& i)override{
      {std::lock_guard<std::mutex> lock(self->authMutex);if(self->connected==NONE){self->connected=i.getConnHandle();self->connectedAt=millis();self->authorized=NONE;++self->generation;self->newChallenge();return;}}
      b->disconnect(i.getConnHandle());
    }
    void onDisconnect(NimBLEServer*,NimBLEConnInfo& i,int)override{
      std::lock_guard<std::mutex> lock(self->authMutex);
      if(i.getConnHandle()==self->connected){self->connected=NONE;self->authorized=NONE;++self->generation;self->gone=true;}
    }
    uint32_t onPassKeyDisplay()override{return self->passkey;}
  } callbacks{this};
  void disconnect(){
    uint16_t h;{std::lock_guard<std::mutex> lock(authMutex);h=connected;authorized=NONE;connected=NONE;++generation;gone=true;}
    if(server&&h!=NONE)server->disconnect(h);
  }
#endif
 public:
  void attach(Live::Sender* s,Live::Link* l){live=s;link=l;}
  void begin(){
    q=xQueueCreate(8,sizeof(NetCommand));
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    oq=xQueueCreate(2,sizeof(OtaPacket)); 
#endif
#if MINO_ENABLE_WIFI
    loadWifi();
#endif
#if MINO_ENABLE_BLE
    snprintf(identity,sizeof(identity),"%012llx",static_cast<unsigned long long>(ESP.getEfuseMac()&0xffffffffffffULL));
    Preferences p;if(p.begin("minonet",true)){
      if(p.getBytesLength("owner1")==sizeof(owner)&&p.getBytes("owner1",owner,sizeof(owner))==sizeof(owner)){
        if(owner[64]!=0||!Pairing::hex(owner,64))memset(owner,0,sizeof(owner));
      }else memset(owner,0,sizeof(owner));
      p.end();
    }
#if MINO_BLE_START
    if(owner[0])startBLE();
#endif
#if MINO_ENABLE_WIFI
    if(owner[0]&&wifiEnabled)startStation();
#endif
#if MINO_ENABLE_WIFI && MINO_ONLINE_SERVICES && defined(ARDUINO_ARCH_ESP32)
    outbound.begin(identity);
#endif
#endif
  }
  bool pairing()const{return window.active();}
  const char* pairingId()const{return identity;}
  uint32_t pairCode()const{return window.code();}
  unsigned pairSeconds(uint32_t now)const{return window.codeSeconds(now);}
  unsigned windowSeconds(uint32_t now)const{return window.windowSeconds(now);}
  bool beginPair(){
#if MINO_ENABLE_BLE
    startBLE();if(!ble)return false;

#if MINO_ENABLE_WIFI && MINO_ONLINE_SERVICES && defined(ARDUINO_ARCH_ESP32)
    outbound.cancelAI();
#endif
    disconnect();window.begin(millis(),randomWord);passkey=window.code();NimBLEDevice::setSecurityPasskey(passkey);
    NimBLEDevice::getAdvertising()->start();return true;
#else
    return false;
#endif
  }
  void cancelPair(){
#if MINO_ENABLE_BLE
    if(!window.active())return;
    window.cancel();disconnect();if(!owner[0])stopBLE();else{passkey=randomWord()%1000000u;NimBLEDevice::setSecurityPasskey(passkey);}
#endif
  }
  bool pop(NetCommand& c){
#if MINO_ENABLE_BLE
    while(q&&xQueueReceive(q,&c,0)==pdTRUE){
      if(c.auth){handleAuth(c);continue;}
      if(c.handle==authorized&&c.handle!=NONE&&c.generation==generation){if(link)link->seen(millis());return true;}
    }
#else
    (void)c;
#endif
    return false;
  }
  void pump(uint32_t now){
#if MINO_ENABLE_BLE
    if(gone.exchange(false)){if(link)link->dropped(now);}
    const uint16_t to=authorized;
    if(ble&&liveChar&&live&&link&&link->on()&&to!=NONE)live->pump(now,int(server->getPeerMTU(to))-3,[&](const uint8_t* b,int n){return liveChar->notify(b,size_t(n),to);});
#else
    (void)now;
#endif
  }
  void faster(){
#if MINO_ENABLE_BLE
    if(ble&&authorized!=NONE)server->updateConnParams(authorized,12,24,0,400);
#endif
  }
  void startBLE(){
#if MINO_ENABLE_BLE
    if(ble)return;
    if(ESP.getFreeHeap()<65000)return;
    char name[18];snprintf(name,sizeof(name),"MINO-%.12s",identity);
    if(!NimBLEDevice::init(name))return;
    passkey=randomWord()%1000000u;NimBLEDevice::setMTU(247);
    NimBLEDevice::setSecurityAuth(true,true,true);NimBLEDevice::setSecurityPasskey(passkey);NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
    server=NimBLEDevice::createServer();server->setCallbacks(&callbacks,false);server->advertiseOnDisconnect(true);
    auto* svc=server->createService(MINO_SVC_UUID);
    // En cok 127 bayt: NetCommand::text sonlandiriciyla 128. Uzun yazim BLE katmaninda hata ile reddedilir, sessizce dusmez.
    auto* cmd=svc->createCharacteristic(MINO_CMD_UUID,NIMBLE_PROPERTY::WRITE|NIMBLE_PROPERTY::WRITE_ENC|NIMBLE_PROPERTY::WRITE_AUTHEN,MAX_COMMAND);cmd->setCallbacks(&rx);
    auto read=NIMBLE_PROPERTY::READ|NIMBLE_PROPERTY::READ_ENC|NIMBLE_PROPERTY::READ_AUTHEN;
    stateChar=svc->createCharacteristic(MINO_STA_UUID,read,24);
    cfgChar=svc->createCharacteristic(MINO_CFG_UUID,read,96);
    profileChar=svc->createCharacteristic(MINO_PROFILE_UUID,read,121);
    authChar=svc->createCharacteristic(MINO_AUTH_UUID,read|NIMBLE_PROPERTY::WRITE|NIMBLE_PROPERTY::WRITE_ENC|NIMBLE_PROPERTY::WRITE_AUTHEN,MAX_COMMAND);
    for(auto* c:{stateChar,cfgChar,profileChar,authChar})c->setCallbacks(&rx);
    liveChar=svc->createCharacteristic(MINO_LIVE_UUID,NIMBLE_PROPERTY::NOTIFY,Live::MAX_PACKET);
#if defined(ARDUINO_ARCH_ESP32)
    auto* otaCmd=svc->createCharacteristic("ea2c2208-7816-437e-8bd8-e2f04c39c501",NIMBLE_PROPERTY::WRITE|NIMBLE_PROPERTY::WRITE_ENC|NIMBLE_PROPERTY::WRITE_AUTHEN,MinoOTA::MAX_FRAME);
    otaCmd->setCallbacks(&otaRx);
    otaStatus=svc->createCharacteristic("ea2c2209-7816-437e-8bd8-e2f04c39c501",read,100);otaStatus->setCallbacks(&otaRx);publishOta();
#endif
    if(!server->start()){NimBLEDevice::deinit(true);server=nullptr;return;}
    auto* adv=NimBLEDevice::getAdvertising();adv->enableScanResponse(true);adv->addServiceUUID(MINO_SVC_UUID);adv->setName(name);adv->start();ble=true;
#endif
  }
  void stopBLE(){
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    ota.disconnected(); otaAppYes=false;otaStatus=nullptr;
#endif
#if MINO_ENABLE_BLE
    if(ble){window.cancel();disconnect();NimBLEDevice::deinit(true);server=nullptr;stateChar=cfgChar=profileChar=liveChar=authChar=nullptr;ble=false;}
#endif
  }
  // Station-only: Internet/HA outbound traffic, never the legacy HTTP command listener or robot AP.
  void startWifi(bool ap){
    if(ap){Serial.println("Robot AP/HTTP kumandasi kapali; ev agina STA ile baglan");return;}
#if MINO_ENABLE_WIFI
#if MINO_ENABLE_BLE
    if(!owner[0])return;
#endif
    if(!wifiCred.ssid[0])return;
    wifiEnabled=true;persistWifiEnabled(true);startStation();
#endif
  }
  void stopWifi(){
#if MINO_ENABLE_WIFI
    wifiEnabled=false;persistWifiEnabled(false);stopStation();
#if MINO_ONLINE_SERVICES && defined(ARDUINO_ARCH_ESP32)
    outbound.cancelAI();
#endif
#endif
  }
  void forgetWifi(){stopWifi();Preferences p;if(p.begin("minonet",false)){p.remove("sta");p.remove("wifi_on");p.end();}
#if MINO_ENABLE_WIFI
    wifiCred=WifiCred();
#endif
  }
  bool join(const char* value){
#if MINO_ENABLE_WIFI
#if MINO_ENABLE_BLE
    if(!owner[0])return false;
#endif
    const char* sep=strchr(value,'\n');if(!sep)return false;
    size_t n=sep-value,pn=strlen(sep+1);if(n<1||n>32||pn>63||(pn>0&&pn<8)||strchr(sep+1,'\n')||strchr(value,'\r'))return false;
    WifiCred next;memcpy(next.ssid,value,n);memcpy(next.pass,sep+1,pn);
    Preferences p;if(!p.begin("minonet",false))return false;
    bool ok=p.putBytes("sta",&next,sizeof(next))==sizeof(next);p.end();if(!ok)return false;
    stopStation();wifiCred=next;startWifi(false);return true;
#else
    (void)value;return false;
#endif
  }
  bool requestAI(const char* msg,unsigned level){
#if MINO_ENABLE_WIFI && MINO_ONLINE_SERVICES && defined(ARDUINO_ARCH_ESP32)
    return outbound.requestAI(msg,level);
#else
    (void)msg;(void)level;return false;
#endif
  }
  bool aiAction(char* msg,size_t n){
#if MINO_ENABLE_WIFI && MINO_ONLINE_SERVICES && defined(ARDUINO_ARCH_ESP32)
    return outbound.action(msg,n);
#else
    (void)msg;(void)n;return false;
#endif
  }
  void requestFirmwareCheck(){
#if MINO_ENABLE_WIFI && MINO_ONLINE_SERVICES && defined(ARDUINO_ARCH_ESP32)
    outbound.requestCheck();
#endif
  }
  bool firmwareNotice(char* tag,size_t n){
#if MINO_ENABLE_WIFI && MINO_ONLINE_SERVICES && defined(ARDUINO_ARCH_ESP32)
    return outbound.notice(tag,n);
#else
    (void)tag;(void)n;return false;
#endif
  }
  void resetNetwork(){forgetWifi();Preferences p;if(p.begin("minonet",false)){p.remove("owner1");p.end();}
#if MINO_ENABLE_BLE
    if(ble)NimBLEDevice::deleteAllBonds();
    memset(owner,0,sizeof(owner));
#endif
    stopBLE();}
  void settingsState(const char* name,int bond,int vol,int playful,int online,int wakeExamples,int unknownExamples){

#if MINO_ENABLE_BLE
    std::lock_guard<std::mutex> lock(authMutex);
#endif
    const char* mode="off";String ip="-";
#if MINO_ENABLE_WIFI
    if(wifiRunning){mode="connecting";if(WiFi.status()==WL_CONNECTED){mode="STA";ip=WiFi.localIP().toString();}}
#endif
    snprintf(settings,sizeof(settings),"%s|%d|%d|%d|%d|%s|%s|%d|%d",name,bond,vol,playful,online,ip.c_str(),mode,wakeExamples,unknownExamples);
  }
  void portableState(const char* s){
#if MINO_ENABLE_BLE
    std::lock_guard<std::mutex> lock(authMutex);
#endif
    strncpy(portable,s,sizeof(portable)-1);portable[120]=0;}
  bool otaBusy()const{
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    return ota.busy();
#else
    return false;
#endif
  }
  bool otaWaiting()const{
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    return ota.waiting();
#else
    return false;
#endif
  }
  bool otaAppApproval(){
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    const bool yes=otaAppYes&&ota.waiting();otaAppYes=false;return yes;
#else
    return false;
#endif
  }
  bool otaInstalling()const{
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    return ota.installing();
#else
    return false;
#endif
  }
  bool otaCommitted()const{
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    return ota.committed();
#else
    return false;
#endif
  }
  bool otaDeclined()const{
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    return ota.declined();
#else
    return false;
#endif
  }
  uint32_t otaVersion()const{
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    return ota.version();
#else
    return 0;
#endif
  }
  void otaDecline(){
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    ota.decline();publishOta();
#endif
  }
  uint8_t otaPercent()const{
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    return ota.percent();
#else
    return 0;
#endif
  }
  void otaApprove(bool saved){
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    ota.approve(millis(),saved);publishOta();
#else
    (void)saved;
#endif
  }
  void otaPrepareCommit(bool saved){
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    ota.prepareCommit(saved);publishOta();
#else
    (void)saved;
#endif
  }
  void otaTick(uint32_t now){
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
    const uint32_t gen=generation;
    if(ota.busy()&&(otaGeneration!=gen||authorized==NONE)){ota.disconnected();otaAppYes=false;}
    OtaPacket f{};
    if(oq&&xQueueReceive(oq,&f,0)==pdTRUE&&f.peer==authorized&&f.peer!=NONE&&f.generation==generation){
      if(f.n==1&&f.data[0]==6&&ota.waiting())otaAppYes=true;
      else {if(f.data[0]==1&&!ota.busy()){otaGeneration=f.generation;otaAppYes=false;}ota.packet(f.data,f.n,now,otaStock()&&owner[0]);}
    }
    if(link&&otaGeneration==generation&&authorized!=NONE&&ota.busy())link->seen(now);
    ota.tick(now);publishOta();
#else
    (void)now;
#endif
  }
  void tick(const char* s){
#if MINO_ENABLE_WIFI
    // Bagliyken sayac yenilenir: kopunca once otomatik yeniden baglanmaya 60 sn verilir, sonra tam yeniden baslatilir.
    if(wifiRunning&&WiFi.status()==WL_CONNECTED)wifiAttempt=millis();
    else if(wifiRunning&&millis()-wifiAttempt>=60000u){stopStation();if(wifiEnabled)startStation();}
#endif
#if MINO_ENABLE_WIFI && MINO_ONLINE_SERVICES && defined(ARDUINO_ARCH_ESP32)
    outbound.snapshot(s,wifiRunning&&WiFi.status()==WL_CONNECTED);
#endif

#if MINO_ENABLE_BLE
    {std::lock_guard<std::mutex> lock(authMutex);strncpy(state,s,sizeof(state)-1);state[sizeof(state)-1]=0;}
#else
    strncpy(state,s,sizeof(state)-1);state[sizeof(state)-1]=0;
#endif
#if MINO_ENABLE_BLE
    // Yetkisiz baglanti tek BLE yuvasini uzun tutmasin. Eslestirmede kodu yazmak icin 30 sn, normalde 10 sn.
    if(connected!=NONE&&authorized==NONE&&millis()-connectedAt.load()>=(window.active()?30000u:10000u))disconnect();
    if(window.active()){
      const uint32_t old=window.code();window.tick(millis(),randomWord);
      if(!window.active()){disconnect();if(!owner[0])stopBLE();else{passkey=randomWord()%1000000u;NimBLEDevice::setSecurityPasskey(passkey);}}
      else if(window.code()!=old){passkey=window.code();NimBLEDevice::setSecurityPasskey(passkey);}
    }
#endif
  }
};
#endif

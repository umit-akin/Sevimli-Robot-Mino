#pragma once
#if defined(ARDUINO_ARCH_ESP32) || !defined(MINO_LOCAL_SIMULATOR)
#error "Only the isolated local virtual robot transport may use this file"
#endif
// Dosya adi bilerek "network.h" degil: buyuk-kucuk harf ayirmayan sistemlerde (Windows) ESP32 cekirdeginin Network.h dosyasinin yerine gecer, derleme bozulur.
#include "../../../yazilim/MINO_C3/net_config.h"
#include "../../../yazilim/MINO_C3/protocol.h"
#include "../../../yazilim/MINO_C3/live.h"
#include <Arduino.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#if MINO_ENABLE_BLE
#include <NimBLEDevice.h>
#endif
#if MINO_ENABLE_WIFI
#include <WiFi.h>
#include <WebServer.h>
#endif
#define MINO_SVC_UUID "ea2c2200-7816-437e-8bd8-e2f04c39c501"
#define MINO_CMD_UUID "ea2c2201-7816-437e-8bd8-e2f04c39c501"
#define MINO_STA_UUID "ea2c2202-7816-437e-8bd8-e2f04c39c501"
#define MINO_CFG_UUID "ea2c2203-7816-437e-8bd8-e2f04c39c501"
#define MINO_PROFILE_UUID "ea2c2205-7816-437e-8bd8-e2f04c39c501"
#define MINO_LIVE_UUID "ea2c2204-7816-437e-8bd8-e2f04c39c501"
// The callback/task only queues a command; all servos/audio/flash are changed in loop().
struct NetCommand{char text[128];bool viaBle;};
class MinoNetwork {
  QueueHandle_t q=nullptr;
  char portable[121]={};
  char settings[96]="MINO|25|35|1|0|-|off|0|0";
  struct Cred{uint8_t ver=1;char ssid[33]={};char pass[64]={};} cred;
  char state[24]="F070B025E080S0G0W000";
  uint32_t lastStatus=0;
  Live::Sender* live=nullptr;Live::Link* link=nullptr;
  volatile bool heard=false;                                   // radyo gorevinden gelir; loop() icinde islenir
  static constexpr uint32_t FLOOR_BLE=65000,FLOOR_WIFI=85000;
#if MINO_ENABLE_BLE
  NimBLECharacteristic* stateChar=nullptr;NimBLECharacteristic* cfgChar=nullptr;
  NimBLECharacteristic* portableChar=nullptr;NimBLECharacteristic* liveChar=nullptr;NimBLEServer* bleServer=nullptr;
  static constexpr uint16_t NOBODY=0xFFFF;volatile uint16_t peer=NOBODY;volatile bool gone=false;
  bool ble=false;
  class RxCallbacks: public NimBLECharacteristicCallbacks{
    MinoNetwork* self;
   public:
    explicit RxCallbacks(MinoNetwork* s):self(s){}
    void onWrite(NimBLECharacteristic* c,NimBLEConnInfo& info) override {
      if(!info.isEncrypted()||!info.isAuthenticated())return;
      auto v=c->getValue();
      if(self->submit(reinterpret_cast<const char*>(v.data()),v.size()))self->peer=info.getConnHandle();   // canli yayin yalniz PIN'i bilen telefona gider
    }
  };
  class ServerCallbacks: public NimBLEServerCallbacks{
    MinoNetwork* self;
   public:
    explicit ServerCallbacks(MinoNetwork* s):self(s){}
    void onDisconnect(NimBLEServer*,NimBLEConnInfo& info,int) override{if(info.getConnHandle()==self->peer){self->peer=NOBODY;self->gone=true;}}
    uint32_t onPassKeyDisplay() override{return strtoul(MINO_CONTROL_PIN,nullptr,10);}
  };
  RxCallbacks rxcb{this};ServerCallbacks servercb{this};
#endif
#if MINO_ENABLE_WIFI
  WebServer web{80};
  Protocol::PinGuard guard;
  enum WMode{WOFF,WAP,WSTA} wmode=WOFF;
  bool routes=false,server=false,reported=false;
  uint32_t staStart=0,lastWeb=0;
  void addRoutes(){
    if(routes)return;
    routes=true;
    web.on("/",HTTP_GET,[this](){
      web.send(200,"text/html; charset=utf-8",R"HTML(<!doctype html><html lang="tr"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>MINO</title>
<style>body{background:#0d2026;color:#eaf8f7;font:16px system-ui;margin:0 auto;max-width:440px;padding:20px}main{background:#17343b;border-radius:26px;padding:22px;text-align:center}.eyes{display:flex;justify-content:center;gap:38px;padding:32px 0}.eyes i{width:45px;height:54px;background:#7be6d5;border-radius:15px}button,input{border:0;border-radius:14px;padding:13px;margin:5px;background:#286b70;color:white;font-size:16px}input{background:#203f46;width:135px}button:active{background:#4da6a4}#pet{touch-action:none;cursor:pointer}#read{white-space:pre-wrap;text-align:left}</style>
<h1>MINO C3</h1><p>Yerel Wi-Fi kumandası</p><main><div class="eyes" id="pet" aria-label="Okşa"><i></i><i></i></div><p>Yüzüne dokun ve sev.</p><input id="pin" type="password" inputmode="numeric" maxlength="6" placeholder="Kontrol PIN"><div id="read">Henüz bağlı değil</div><button onclick="send('feed')">Besle</button><button onclick="send('pet')">Sev</button><button onclick="send('game')">Tahmin oyunu</button><div><button onclick="send('g1')">1</button><button onclick="send('g2')">2</button><button onclick="send('g3')">3</button></div><button onclick="send('sleep')">Uyu</button><button onclick="send('wake')">Uyan</button><button onclick="send('status')">Durum</button><div><button onclick="send('dance')">Sevdiği dans</button><button onclick="send('dance1')">Sallan</button><button onclick="send('dance2')">Robot</button><button onclick="send('dance3')">Disko</button><button onclick="send('dance4')">Vals</button><button onclick="send('dance5')">Halay</button><button onclick="send('dance6')">Horon</button><button onclick="send('dance7')">Yılan</button><button onclick="send('dance8')">Serbest</button><button onclick="send('stop')">Dur</button></div><button onclick="send('faces')">Yüz gösterisi</button><button onclick="send('off')">Kapat</button></main>
<script>let busy=false;async function send(cmd){if(busy)return;busy=true;try{let r=await fetch('/cmd',{method:'POST',body:new URLSearchParams({pin:document.querySelector('#pin').value,cmd})});if(!r.ok)throw Error(await r.text());let s=await r.text(),m=s.match(/^F(\d{3})B(\d{3})E(\d{3})S(\d)G(\d)W(\d{3})$/);document.querySelector('#read').textContent=m?'Tokluk '+(+m[1])+' / Bağ '+(+m[2])+' / Enerji '+(+m[3])+'\n'+(m[5]=='3'?'1–3 arasından tahmin et':m[5]=='1'?'Bildin!':m[5]=='2'?'Bir daha dene!':'Hazır')+' / Kazanç '+(+m[6]):s;if(cmd!='status')setTimeout(()=>send('status'),1700)}catch(e){document.querySelector('#read').textContent=e.message}finally{busy=false}}document.querySelector('#pet').addEventListener('pointerup',()=>send('pet'));</script></html>)HTML");
    });
    web.on("/cmd",HTTP_POST,[this](){
      if(guard.locked(millis())){web.send(429,"text/plain","Cok fazla hatali PIN. Biraz bekle.");return;}
      if(!Protocol::pinMatches(web.arg("pin").c_str(),MINO_CONTROL_PIN)){guard.fail(millis());web.send(403,"text/plain","PIN hatali");return;}
      guard.ok();
      String cmd=web.arg("cmd");
      if(!Protocol::webAllowed(cmd.c_str())){web.send(403,"text/plain","Bu komuta Wi-Fi uzerinden izin yok");return;}
      const bool session=cmd=="link"||cmd=="unlink"||cmd=="ping";   // oturum komutlari bekletilmez
      if(cmd!="status"&&!session&&millis()-lastWeb<250){web.send(429,"text/plain","Biraz bekle");return;}
      if(cmd!="status"&&!session)lastWeb=millis();
      heard=true;
      if(cmd.length()>24){web.send(400,"text/plain","Komut cok uzun");return;}
      if(cmd!="status"&&!enqueue(cmd.c_str(),cmd.length())){web.send(503,"text/plain","Mesgul");return;}
      web.send(200,"text/plain",state); // state before queue drain; client polls again
    });
    web.on("/live",HTTP_POST,[this](){
      if(guard.locked(millis())){web.send(429,"text/plain","Cok fazla hatali PIN. Biraz bekle.");return;}
      if(!Protocol::pinMatches(web.arg("pin").c_str(),MINO_CONTROL_PIN)){guard.fail(millis());web.send(403,"text/plain","PIN hatali");return;}
      guard.ok();heard=true;
      String out;out.reserve(2400);
      if(live)live->poll(web.arg("e").length()?atoi(web.arg("e").c_str())&255:-1,uint8_t(atoi(web.arg("p").c_str())),[&](const uint8_t* b,int n){
        static const char H[]="0123456789abcdef";char t[65];int k=0;
        for(int i=0;i<n;i++){t[k++]=H[b[i]>>4];t[k++]=H[b[i]&15];if(k==64){t[k]=0;out+=t;k=0;}}
        t[k++]='\n';t[k]=0;out+=t;return true;});
      web.send(200,"text/plain",out);
    });
  }
#endif
  bool enqueue(const char* s,size_t n,bool bleSrc=false){
    NetCommand c{};if(!q||n<1||n>=sizeof(c.text)||memchr(s,0,n))return false;
    c.viaBle=bleSrc;memcpy(c.text,s,n);return xQueueSend(q,&c,0)==pdTRUE;
  }
 public:
  bool otaBusy()const{return false;}
  bool otaWaiting()const{return false;}
  bool otaAppApproval(){return false;}
  bool otaInstalling()const{return false;}
  bool otaCommitted()const{return false;}
  bool otaDeclined()const{return false;}
  uint32_t otaVersion()const{return 0;}
  void otaDecline(){}
  uint8_t otaPercent()const{return 0;}
  void otaApprove(bool){}
  void otaPrepareCommit(bool){}
  void otaTick(uint32_t){}
  bool requestAI(const char*,unsigned){return false;}
  bool aiAction(char*,size_t){return false;}
  void requestFirmwareCheck(){}
  bool firmwareNotice(char*,size_t){return false;}
  bool beginPair(){return false;} // sanal robot fiziksel eslestirme yapmaz
  bool pairing() const{return false;}
  void cancelPair(){}
  const char* pairingId()const{return "";}
  uint32_t pairCode()const{return 0;}
  unsigned pairSeconds(uint32_t)const{return 0;}
  unsigned windowSeconds(uint32_t)const{return 0;}
  void attach(Live::Sender* s,Live::Link* l){live=s;link=l;}
  // Her turda: kopan veya konusan telefonu isle, sonra canli paketleri gonder. false donen paket sonraki turda yeniden denenir.
  void pump(uint32_t now){
    if(heard){heard=false;if(link)link->seen(now);}
#if MINO_ENABLE_BLE
    if(gone){gone=false;if(link)link->dropped(now);}
    const uint16_t to=peer;
    if(ble&&liveChar&&live&&link&&link->on()&&to!=NOBODY)live->pump(now,int(bleServer->getPeerMTU(to))-3,[&](const uint8_t* b,int n){return liveChar->notify(b,size_t(n),to);});
#else
    (void)now;
#endif
  }
  // Baglanti kurulunca araligi kisalt: gecikme azalir. (birim 1,25 ms; zaman asimi 4 sn)
  void faster(){
#if MINO_ENABLE_BLE
    if(ble&&bleServer&&peer!=NOBODY)bleServer->updateConnParams(peer,12,24,0,400);
#endif
  }
  void begin(){q=xQueueCreate(8,sizeof(NetCommand));
    Preferences p;if(p.begin("minonet",true)){Cred x;if(p.getBytesLength("sta")==sizeof(x)&&p.getBytes("sta",&x,sizeof(x))==sizeof(x)&&x.ver==1&&memchr(x.ssid,0,sizeof(x.ssid))&&memchr(x.pass,0,sizeof(x.pass)))cred=x;p.end();}
#if MINO_ENABLE_BLE && MINO_BLE_START
    startBLE();
#endif
  }
  bool submit(const char* s,size_t len){
    const char* cmd=nullptr;size_t n=0;
    if(!Protocol::extractCommand(s,len,MINO_CONTROL_PIN,cmd,n))return false;
    heard=true;return enqueue(cmd,n,true);
  }
  bool pop(NetCommand& c){return q&&xQueueReceive(q,&c,0)==pdTRUE;}
  void startBLE(){
#if MINO_ENABLE_BLE
    if(ble)return;
    if(!Protocol::pinValid(MINO_CONTROL_PIN)){Serial.println("BLE kapali: net_secrets.h icinde kendi PIN'ini tanimla");return;}
    if(ESP.getFreeHeap()<FLOOR_BLE){Serial.println("BLE acilmadi: bos bellek az");return;}
    if(!NimBLEDevice::init(MINO_NET_NAME)){Serial.println("BLE baslatilamadi");return;}
    // Passkey authenticated encrypted link; change the demo PIN before deployment.
    NimBLEDevice::setMTU(160);NimBLEDevice::setSecurityAuth(true,true,true);
    NimBLEDevice::setSecurityPasskey(strtoul(MINO_CONTROL_PIN,nullptr,10));
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
    auto* server=NimBLEDevice::createServer();server->setCallbacks(&servercb,false);server->advertiseOnDisconnect(true);
    bleServer=server;auto* svc=server->createService(MINO_SVC_UUID);
    auto* cmd=svc->createCharacteristic(MINO_CMD_UUID,NIMBLE_PROPERTY::WRITE|NIMBLE_PROPERTY::WRITE_ENC|NIMBLE_PROPERTY::WRITE_AUTHEN,140);
    cmd->setCallbacks(&rxcb);
    stateChar=svc->createCharacteristic(MINO_STA_UUID,NIMBLE_PROPERTY::READ|NIMBLE_PROPERTY::READ_ENC|NIMBLE_PROPERTY::READ_AUTHEN,24);
    stateChar->setValue(reinterpret_cast<const uint8_t*>(state),strlen(state));
    cfgChar=svc->createCharacteristic(MINO_CFG_UUID,NIMBLE_PROPERTY::READ|NIMBLE_PROPERTY::READ_ENC|NIMBLE_PROPERTY::READ_AUTHEN,96);
    cfgChar->setValue(reinterpret_cast<const uint8_t*>(settings),strlen(settings));
    portableChar=svc->createCharacteristic(MINO_PROFILE_UUID,NIMBLE_PROPERTY::READ|NIMBLE_PROPERTY::READ_ENC|NIMBLE_PROPERTY::READ_AUTHEN,121);
    portableChar->setValue(reinterpret_cast<const uint8_t*>(portable),strlen(portable));
    liveChar=svc->createCharacteristic(MINO_LIVE_UUID,NIMBLE_PROPERTY::NOTIFY,Live::MAX_PACKET);
    if(!server->start()){Serial.println("BLE sunucusu baslatilamadi");NimBLEDevice::deinit(true);stateChar=nullptr;cfgChar=liveChar=portableChar=nullptr;bleServer=nullptr;return;}
    auto* adv=NimBLEDevice::getAdvertising();adv->enableScanResponse(true);adv->addServiceUUID(MINO_SVC_UUID);adv->setName(MINO_NET_NAME);adv->start();ble=true;Serial.println("BLE acik: MINO-C3");
#else
    Serial.println("BLE bu yapida yok");
#endif
  }
  void stopBLE(){
#if MINO_ENABLE_BLE
    if(ble){NimBLEDevice::deinit(true);stateChar=nullptr;cfgChar=liveChar=portableChar=nullptr;bleServer=nullptr;if(peer!=NOBODY){peer=NOBODY;gone=true;}ble=false;Serial.println("BLE kapandi");}
#endif
  }
  void startWifi(bool ap){
#if MINO_ENABLE_WIFI
    if(!Protocol::pinValid(MINO_CONTROL_PIN)){Serial.println("Wi-Fi kapali: net_secrets.h icinde kendi PIN'ini tanimla");return;}
    if(ap&&(strlen(MINO_AP_PASSWORD)<12||strlen(MINO_AP_PASSWORD)>63)){Serial.println("AP icin 12-63 karakterlik parola gerekli (net_secrets.h)");return;}
    if(!ap&&strlen(cred.ssid)==0){Serial.println("Once Wi-Fi bilgisini telefondan (BLE) gonder");return;}
    stopWifi();
    if(ESP.getFreeHeap()<FLOOR_WIFI){Serial.println("Wi-Fi acilmadi: bos bellek az, once ble off dene");return;}
    WiFi.persistent(false);
    if(ap){
      WiFi.mode(WIFI_AP);wmode=WAP;
      if(!WiFi.softAP(MINO_NET_NAME,MINO_AP_PASSWORD,1,0,2)){stopWifi();return;}
      WiFi.setTxPower(MINO_WIFI_TX_POWER);
      addRoutes();web.begin();server=true;
      Serial.print("AP adresi: ");Serial.println(WiFi.softAPIP());
    }else{
      WiFi.mode(WIFI_STA);WiFi.begin(cred.ssid,cred.pass);WiFi.setTxPower(MINO_WIFI_TX_POWER);wmode=WSTA;staStart=millis();reported=false;
    }
#else
    (void)ap;Serial.println("Wi-Fi bu yapida yok");
#endif
  }
  void stopWifi(){
#if MINO_ENABLE_WIFI
    if(server){web.stop();server=false;}
    if(wmode!=WOFF){WiFi.softAPdisconnect(true);WiFi.disconnect(true,false);WiFi.mode(WIFI_OFF);}
    wmode=WOFF;
#endif
  }
  void forgetWifi(){stopWifi();Preferences p;if(p.begin("minonet",false)){p.remove("sta");p.end();}cred=Cred();}
  void resetNetwork(){forgetWifi();
#if MINO_ENABLE_BLE
    if(ble)NimBLEDevice::deleteAllBonds();
#endif
    stopBLE();
  }
  bool join(const char* value){
#if MINO_ENABLE_WIFI
    const char* sep=strchr(value,'\n');if(!sep)return false;
    size_t n=sep-value,pn=strlen(sep+1);if(n<1||n>32||pn>63||(pn>0&&pn<8)||strchr(sep+1,'\n')||strchr(value,'\r'))return false;
    Cred next;memset(next.ssid,0,sizeof(next.ssid));memset(next.pass,0,sizeof(next.pass));memcpy(next.ssid,value,n);memcpy(next.pass,sep+1,pn);
    Preferences p;if(!p.begin("minonet",false))return false;
    bool ok=p.putBytes("sta",&next,sizeof(next))==sizeof(next);p.end();if(!ok)return false;
    cred=next;startWifi(false);return true;
#else
    (void)value;return false;
#endif
  }
  void settingsState(const char* name,int bond,int vol,int playful,int online,int wakeExamples,int unknownExamples){
    String ip="-";const char* mode="off";
#if MINO_ENABLE_WIFI
    if(wmode==WAP){ip=WiFi.softAPIP().toString();mode="AP";}
    if(wmode==WSTA){if(WiFi.status()==WL_CONNECTED){ip=WiFi.localIP().toString();mode="STA";}else mode="connecting";}
#endif
    snprintf(settings,sizeof(settings),"%s|%d|%d|%d|%d|%s|%s|%d|%d",name,bond,vol,playful,online,ip.c_str(),mode,wakeExamples,unknownExamples);
  }
  void portableState(const char* s){
    if(!strcmp(portable,s))return;
    strncpy(portable,s,sizeof(portable));portable[120]=0;
#if MINO_ENABLE_BLE
    if(ble&&portableChar)portableChar->setValue(reinterpret_cast<const uint8_t*>(portable),strlen(portable));
#endif
  }
  void tick(const char* s){
    if(strcmp(state,s)){strncpy(state,s,sizeof(state));state[sizeof(state)-1]=0;}
#if MINO_ENABLE_BLE
    if(ble&&stateChar&&millis()-lastStatus>=1000){lastStatus=millis();stateChar->setValue(reinterpret_cast<const uint8_t*>(state),strlen(state));if(cfgChar)cfgChar->setValue(reinterpret_cast<const uint8_t*>(settings),strlen(settings));}
#endif
#if MINO_ENABLE_WIFI
    if(wmode==WSTA&&server&&WiFi.status()!=WL_CONNECTED){web.stop();server=false;staStart=millis();}
    if(wmode==WSTA&&!server&&WiFi.status()==WL_CONNECTED){
      addRoutes();web.begin();server=true;Serial.print("Wi-Fi adresi: ");Serial.println(WiFi.localIP());
    }else if(wmode==WSTA&&!server&&millis()-staStart>20000){Serial.println("Wi-Fi baglantisi zaman asimina ugradi");stopWifi();}
    if(server)web.handleClient();
#endif
  }
};

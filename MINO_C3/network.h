#pragma once
#include "net_config.h"
#include "protocol.h"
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
// The callback/task only queues a command; all servos/audio/flash are changed in loop().
struct NetCommand{char text[112];bool viaBle;};
class MinoNetwork {
  QueueHandle_t q=nullptr;
  char settings[96]="MINO|25|35|1|0|-|off|0|0";
  struct Cred{uint8_t ver=1;char ssid[33]={};char pass[64]={};} cred;
  char state[24]="F070B025E080S0G0W000";
  uint32_t lastStatus=0;
  static constexpr uint32_t FLOOR_BLE=65000,FLOOR_WIFI=85000;
#if MINO_ENABLE_BLE
  NimBLECharacteristic* stateChar=nullptr;NimBLECharacteristic* cfgChar=nullptr;
  bool ble=false;
  class RxCallbacks: public NimBLECharacteristicCallbacks{
    MinoNetwork* self;
   public:
    explicit RxCallbacks(MinoNetwork* s):self(s){}
    void onWrite(NimBLECharacteristic* c,NimBLEConnInfo& info) override {
      if(!info.isEncrypted()||!info.isAuthenticated())return;
      auto v=c->getValue();
      self->submit(reinterpret_cast<const char*>(v.data()),v.size());
    }
  };
  class ServerCallbacks: public NimBLEServerCallbacks{
   public:
    uint32_t onPassKeyDisplay() override{return strtoul(MINO_CONTROL_PIN,nullptr,10);}
  };
  RxCallbacks rxcb{this};ServerCallbacks servercb;
#endif
#if MINO_ENABLE_WIFI
  WebServer web{80};
  enum WMode{WOFF,WAP,WSTA} wmode=WOFF;
  bool routes=false,server=false,reported=false;
  uint32_t staStart=0,lastWeb=0;
  void addRoutes(){
    if(routes)return;
    routes=true;
    web.on("/",HTTP_GET,[this](){
      web.send(200,"text/html; charset=utf-8",R"HTML(<!doctype html><html lang="tr"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>MINO</title>
<style>body{background:#0d2026;color:#eaf8f7;font:16px system-ui;margin:0 auto;max-width:440px;padding:20px}main{background:#17343b;border-radius:26px;padding:22px;text-align:center}.eyes{display:flex;justify-content:center;gap:38px;padding:32px 0}.eyes i{width:45px;height:54px;background:#7be6d5;border-radius:15px}button,input{border:0;border-radius:14px;padding:13px;margin:5px;background:#286b70;color:white;font-size:16px}input{background:#203f46;width:135px}button:active{background:#4da6a4}#pet{touch-action:none;cursor:pointer}#read{white-space:pre-wrap;text-align:left}</style>
<h1>MINO C3</h1><p>Yerel Wi-Fi kumandası</p><main><div class="eyes" id="pet" aria-label="Okşa"><i></i><i></i></div><p>Yüzüne dokun ve sev.</p><input id="pin" type="password" inputmode="numeric" maxlength="6" placeholder="Kontrol PIN"><div id="read">Henüz bağlı değil</div><button onclick="send('feed')">Besle</button><button onclick="send('pet')">Sev</button><button onclick="send('game')">Tahmin oyunu</button><div><button onclick="send('g1')">1</button><button onclick="send('g2')">2</button><button onclick="send('g3')">3</button></div><button onclick="send('sleep')">Uyu</button><button onclick="send('wake')">Uyan</button><button onclick="send('dance')">Dans</button><button onclick="send('status')">Durum</button></main>
<script>let busy=false;async function send(cmd){if(busy)return;busy=true;try{let r=await fetch('/cmd',{method:'POST',body:new URLSearchParams({pin:document.querySelector('#pin').value,cmd})});if(!r.ok)throw Error(await r.text());let s=await r.text(),m=s.match(/^F(\d{3})B(\d{3})E(\d{3})S(\d)G(\d)W(\d{3})$/);document.querySelector('#read').textContent=m?'Tokluk '+(+m[1])+' / Bağ '+(+m[2])+' / Enerji '+(+m[3])+'\n'+(m[5]=='3'?'1–3 arasından tahmin et':m[5]=='1'?'Bildin!':m[5]=='2'?'Bir daha dene!':'Hazır')+' / Kazanç '+(+m[6]):s;if(cmd!='status')setTimeout(()=>send('status'),1700)}catch(e){document.querySelector('#read').textContent=e.message}finally{busy=false}}document.querySelector('#pet').addEventListener('pointerup',()=>send('pet'));</script></html>)HTML");
    });
    web.on("/cmd",HTTP_POST,[this](){
      if(!Protocol::pinMatches(web.arg("pin").c_str(),MINO_CONTROL_PIN)){web.send(403,"text/plain","PIN error");return;}
      String cmd=web.arg("cmd");
      if(!Protocol::webAllowed(cmd.c_str())){web.send(403,"text/plain","Command not allowed over HTTP");return;}
      if(cmd!="status"&&millis()-lastWeb<250){web.send(429,"text/plain","Wait before next command");return;}
      if(cmd!="status")lastWeb=millis();
      if(cmd.length()>24){web.send(400,"text/plain","Command too long");return;}
      if(cmd!="status"&&!enqueue(cmd.c_str(),cmd.length())){web.send(503,"text/plain","Busy");return;}
      web.send(200,"text/plain",state); // state before queue drain; client polls again
    });
  }
#endif
  bool enqueue(const char* s,size_t n,bool bleSrc=false){
    NetCommand c{};if(!q||n<1||n>=sizeof(c.text)||memchr(s,0,n))return false;
    c.viaBle=bleSrc;memcpy(c.text,s,n);return xQueueSend(q,&c,0)==pdTRUE;
  }
 public:
  void begin(){q=xQueueCreate(4,sizeof(NetCommand));
    Preferences p;if(p.begin("minonet",true)){Cred x;if(p.getBytesLength("sta")==sizeof(x)&&p.getBytes("sta",&x,sizeof(x))==sizeof(x)&&x.ver==1&&memchr(x.ssid,0,sizeof(x.ssid))&&memchr(x.pass,0,sizeof(x.pass)))cred=x;p.end();}
#if MINO_ENABLE_BLE && MINO_BLE_START
    startBLE();
#endif
  }
  bool submit(const char* s,size_t len){
    const char* cmd=nullptr;size_t n=0;
    if(!Protocol::extractCommand(s,len,MINO_CONTROL_PIN,cmd,n))return false;
    return enqueue(cmd,n,true);
  }
  bool pop(NetCommand& c){return q&&xQueueReceive(q,&c,0)==pdTRUE;}
  void startBLE(){
#if MINO_ENABLE_BLE
    if(ble)return;
    if(!Protocol::pinValid(MINO_CONTROL_PIN)){Serial.println("BLE disabled: configure private net_secrets.h PIN");return;}
    if(ESP.getFreeHeap()<FLOOR_BLE){Serial.println("BLE: low heap; keep offline");return;}
    if(!NimBLEDevice::init(MINO_NET_NAME)){Serial.println("BLE init failed");return;}
    // Passkey authenticated encrypted link; change the demo PIN before deployment.
    NimBLEDevice::setMTU(128);NimBLEDevice::setSecurityAuth(true,true,true);
    NimBLEDevice::setSecurityPasskey(strtoul(MINO_CONTROL_PIN,nullptr,10));
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
    auto* server=NimBLEDevice::createServer();server->setCallbacks(&servercb,false);server->advertiseOnDisconnect(true);
    auto* svc=server->createService(MINO_SVC_UUID);
    auto* cmd=svc->createCharacteristic(MINO_CMD_UUID,NIMBLE_PROPERTY::WRITE|NIMBLE_PROPERTY::WRITE_ENC|NIMBLE_PROPERTY::WRITE_AUTHEN,120);
    cmd->setCallbacks(&rxcb);
    stateChar=svc->createCharacteristic(MINO_STA_UUID,NIMBLE_PROPERTY::READ|NIMBLE_PROPERTY::READ_ENC|NIMBLE_PROPERTY::READ_AUTHEN,24);
    stateChar->setValue(reinterpret_cast<const uint8_t*>(state),strlen(state));
    cfgChar=svc->createCharacteristic(MINO_CFG_UUID,NIMBLE_PROPERTY::READ|NIMBLE_PROPERTY::READ_ENC|NIMBLE_PROPERTY::READ_AUTHEN,96);
    cfgChar->setValue(reinterpret_cast<const uint8_t*>(settings),strlen(settings));svc->start();
    auto* adv=NimBLEDevice::getAdvertising();adv->enableScanResponse(true);adv->addServiceUUID(MINO_SVC_UUID);adv->setName(MINO_NET_NAME);adv->start();ble=true;Serial.println("BLE MINO-C3 advertising");
#else
    Serial.println("BLE excluded at build");
#endif
  }
  void stopBLE(){
#if MINO_ENABLE_BLE
    if(ble){NimBLEDevice::deinit(true);stateChar=nullptr;cfgChar=nullptr;ble=false;Serial.println("BLE off");}
#endif
  }
  void startWifi(bool ap){
#if MINO_ENABLE_WIFI
    if(!Protocol::pinValid(MINO_CONTROL_PIN)){Serial.println("Wi-Fi disabled: configure private PIN");return;}
    if(ap&&(strlen(MINO_AP_PASSWORD)<12||strlen(MINO_AP_PASSWORD)>63)){Serial.println("AP requires a private 12-63 byte password");return;}
    if(!ap&&strlen(cred.ssid)==0){Serial.println("Set STA via BLE settings");return;}
    stopWifi();
    if(ESP.getFreeHeap()<FLOOR_WIFI){Serial.println("Wi-Fi: low heap, try ble off first");return;}
    WiFi.persistent(false);
    if(ap){
      WiFi.mode(WIFI_AP);wmode=WAP;
      if(!WiFi.softAP(MINO_NET_NAME,MINO_AP_PASSWORD,1,0,2)){stopWifi();return;}
      addRoutes();web.begin();server=true;
      Serial.print("AP address: ");Serial.println(WiFi.softAPIP());
    }else{
      WiFi.mode(WIFI_STA);WiFi.begin(cred.ssid,cred.pass);wmode=WSTA;staStart=millis();reported=false;
    }
#else
    Serial.println("Wi-Fi excluded at build");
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
    return false;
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
  void tick(const char* s){
    if(strcmp(state,s)){strncpy(state,s,sizeof(state));state[sizeof(state)-1]=0;}
#if MINO_ENABLE_BLE
    if(ble&&stateChar&&millis()-lastStatus>=1000){lastStatus=millis();stateChar->setValue(reinterpret_cast<const uint8_t*>(state),strlen(state));if(cfgChar)cfgChar->setValue(reinterpret_cast<const uint8_t*>(settings),strlen(settings));}
#endif
#if MINO_ENABLE_WIFI
    if(wmode==WSTA&&server&&WiFi.status()!=WL_CONNECTED){web.stop();server=false;staStart=millis();}
    if(wmode==WSTA&&!server&&WiFi.status()==WL_CONNECTED){
      addRoutes();web.begin();server=true;Serial.print("STA address: ");Serial.println(WiFi.localIP());
    }else if(wmode==WSTA&&!server&&millis()-staStart>20000){Serial.println("STA timeout");stopWifi();}
    if(server)web.handleClient();
#endif
  }
};

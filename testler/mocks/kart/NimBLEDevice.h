#pragma once
// NimBLE-Arduino 2.x taklidi: yalniz mino_net.h'nin kullandigi islevler. Radyo davranisi basitlestirilmistir:
// bildirimler sinirli bir tampona girer, her baglanti araliginda en cok 4 paket havaya cikar, tampon doluysa notify false doner.
#include "Arduino.h"
#include <deque>
inline constexpr uint16_t BLE_HS_CONN_HANDLE_NONE=0xFFFF;
inline constexpr int BLE_HS_IO_DISPLAY_ONLY=0;
namespace NIMBLE_PROPERTY{enum{READ=1,WRITE=2,NOTIFY=4,READ_ENC=8,READ_AUTHEN=16,WRITE_ENC=32,WRITE_AUTHEN=64};}
struct Radio{
  bool on=false,advertising=false,linked=false,paired=true;uint16_t handle=0;int mtu=128,interval=45,buffers=10,refuse=0,refused=0;uint32_t due=0;
  std::deque<std::pair<uint32_t,std::string>> pending,air;   // pending: tamponda; air: telefona varan
  void step(uint32_t now){
    if(!linked){pending.clear();return;}
    if(int32_t(now-due)<0)return;
    due=now+uint32_t(interval);for(int i=0;i<4&&!pending.empty();i++){air.push_back({now,pending.front().second});pending.pop_front();}
  }
};
inline Radio radio;
struct NimBLEConnInfo{uint16_t h=1;bool ok=true;uint16_t getConnHandle()const{return h;}bool isEncrypted()const{return ok;}bool isAuthenticated()const{return ok;}};
struct NimBLEAttValue{std::string v;const uint8_t* data()const{return reinterpret_cast<const uint8_t*>(v.data());}size_t size()const{return v.size();}};
class NimBLECharacteristic;class NimBLEServer;
struct NimBLECharacteristicCallbacks{virtual ~NimBLECharacteristicCallbacks()=default;virtual void onWrite(NimBLECharacteristic*,NimBLEConnInfo&){}virtual void onRead(NimBLECharacteristic*,NimBLEConnInfo&){}};
struct NimBLEServerCallbacks{virtual ~NimBLEServerCallbacks()=default;virtual void onConnect(NimBLEServer*,NimBLEConnInfo&){}virtual void onDisconnect(NimBLEServer*,NimBLEConnInfo&,int){}virtual uint32_t onPassKeyDisplay(){return 0;}};
class NimBLECharacteristic{
 public:
  std::string uuid;NimBLEAttValue value;NimBLECharacteristicCallbacks* cb=nullptr;
  void setCallbacks(NimBLECharacteristicCallbacks* c){cb=c;}
  void setValue(const uint8_t* d,size_t n){value.v.assign(reinterpret_cast<const char*>(d),n);}
  NimBLEAttValue getValue()const{return value;}
  bool notify(const uint8_t* d,size_t n,uint16_t to=BLE_HS_CONN_HANDLE_NONE)const{
    if(!radio.linked||to!=radio.handle||int(n)>radio.mtu-3)return false;
    if(radio.refuse>0){radio.refuse--;radio.refused++;return false;}
    if(int(radio.pending.size())>=radio.buffers){radio.refused++;return false;}
    radio.pending.push_back({board.now,std::string(reinterpret_cast<const char*>(d),n)});return true;
  }
};
class NimBLEService{
 public:
  std::vector<NimBLECharacteristic*> chars;
  NimBLECharacteristic* createCharacteristic(const char* u,uint32_t,uint16_t=512){auto* c=new NimBLECharacteristic;c->uuid=u;chars.push_back(c);return c;}
};
class NimBLEServer{
 public:
  NimBLEServerCallbacks* cb=nullptr;NimBLEService svc;
  void setCallbacks(NimBLEServerCallbacks* c,bool=true){cb=c;}
  void advertiseOnDisconnect(bool){}
  NimBLEService* createService(const char*){return &svc;}
  bool start(){return true;}
  bool disconnect(uint16_t h){if(radio.linked&&radio.handle==h){radio.linked=false;NimBLEConnInfo i{h,true};if(cb)cb->onDisconnect(this,i,0);}return true;}
  uint16_t getPeerMTU(uint16_t)const{return uint16_t(radio.mtu);}
  void updateConnParams(uint16_t,uint16_t lo,uint16_t,uint16_t,uint16_t)const{radio.interval=lo*5/4;}
  NimBLECharacteristic* find(const char* part){for(auto* c:svc.chars)if(c->uuid.find(part)!=std::string::npos)return c;return nullptr;}
};
struct NimBLEAdvertising{void enableScanResponse(bool){}void addServiceUUID(const char*){}void setName(const char*){}bool start(){radio.advertising=true;return true;}};
struct NimBLEDevice{
  static inline NimBLEServer* server=nullptr;static inline NimBLEAdvertising adv;
  static bool init(const char*){radio.on=true;return true;}
  static void deinit(bool){radio.on=radio.linked=radio.advertising=false;delete server;server=nullptr;}
  static void setMTU(uint16_t){}static void setSecurityAuth(bool,bool,bool){}static void setSecurityPasskey(uint32_t){}static void setSecurityIOCap(int){}
  static NimBLEServer* createServer(){server=new NimBLEServer;return server;}
  static NimBLEAdvertising* getAdvertising(){return &adv;}
  static void deleteAllBonds(){}
};

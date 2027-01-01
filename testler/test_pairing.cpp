#define MINO_SECURITY_HOST_TEST 1
#include "../yazilim/MINO_C3/mino_net.h"
#include <cassert>
#include <string>
#include <iostream>
static const char* key1="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
static const char* key2="abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789";
static const char* client="00112233445566778899aabbccddeeff";
static constexpr const char* STATE="F070B025E080S0G0W000";
static uint16_t h=0;
static NimBLECharacteristic* ch(const char* part){assert(NimBLEDevice::server);return NimBLEDevice::server->find(part);}
static void connectPeer(){auto* s=NimBLEDevice::server;assert(s);radio.linked=true;radio.handle=++h;NimBLEConnInfo i{h,true};s->cb->onConnect(s,i);}
static void drop(){auto* s=NimBLEDevice::server;radio.linked=false;NimBLEConnInfo i{h,true};s->cb->onDisconnect(s,i,0);}
static void write(const char* part,const std::string& s,bool encrypted=true){auto* c=ch(part);c->setValue(reinterpret_cast<const uint8_t*>(s.data()),s.size());NimBLEConnInfo i{h,encrypted};c->cb->onWrite(c,i);}
static std::string read(const char* part,bool encrypted=true){auto* c=ch(part);NimBLEConnInfo i{h,encrypted};c->cb->onRead(c,i);return c->value.v;}
static void drain(MinoNetwork& n){NetCommand c;assert(!n.pop(c));}
static std::string currentCode(MinoNetwork& n){char p[7];snprintf(p,sizeof(p),"%06u",unsigned(n.pairCode()));return p;}
static std::string authFrame(const std::string& hello,const char* key){assert(hello.rfind("M1|123456789abc|",0)==0);char proof[65];assert(Pairing::proof(key,"phone","123456789abc",hello.substr(16).c_str(),client,proof));return std::string("A|")+client+"|"+proof;}
int main(){
  Pairing::Window w;uint32_t r=1234;auto random=[&](){return ++r;};
  uint32_t start=0xffff0000u;w.begin(start,random);assert(w.active()&&w.code()==1235&&w.codeSeconds(start)==30);
  assert(w.matches("001235",start+29999));assert(w.matches("001235",start+30000)); // tick gecikse de gecis payi
  w.tick(start+30000,random);assert(w.code()!=1235);assert(w.codeSeconds(start+30000)==30);
  assert(w.matches("001235",start+39999));assert(!w.matches("001235",start+40000));   // eski kod 10 sn gecerli, sonra hata
  char fresh[7];snprintf(fresh,sizeof(fresh),"%06u",unsigned(w.code()));assert(w.matches(fresh,start+40000));
  for(int i=0;i<4;i++)assert(!w.matches("999999",start+40000));                    // toplam 5 hata
  assert(!w.matches(fresh,start+40001));                                              // kilitliw.tick(start+119999,random);assert(w.active());w.tick(start+120000,random);assert(!w.active());
  MinoNetwork n;n.begin();assert(!radio.on);assert(n.beginPair());assert(n.pairing()&&radio.on);
  connectPeer();const std::string hello=read("2206-");assert(hello.rfind("M1|123456789abc|",0)==0);
  assert(read("2203-").empty());write("2201-","feed");drain(n);
  write("2206-",std::string("P|")+currentCode(n)+"|"+key1+"|"+client,false);drain(n);assert(n.pairing());
  write("2206-",std::string("P|")+currentCode(n)+"|"+key1+"|"+client);drain(n);
  assert(!n.pairing());assert(board.flash.count("minonet/owner1"));
  assert(n.join("test-network\nlong-secret"));assert(WiFi.sta);n.startWifi(true);assert(WiFi.sta);n.stopWifi();assert(!WiFi.sta);n.startWifi(false);assert(WiFi.sta);assert(read("2206-").rfind("OK|",0)==0);assert(!read("2203-").empty());
  write("2201-","feed");NetCommand c;assert(n.pop(c)&&!strcmp(c.text,"feed"));drop();
  connectPeer();std::string replay=authFrame(read("2206-"),key1);write("2206-",replay);drain(n);assert(read("2206-").rfind("OK|",0)==0);drop();
  connectPeer();write("2206-",replay);drain(n);assert(read("2206-")=="ERR");write("2201-","off");drain(n);drop();
  assert(n.beginPair());connectPeer();const std::string expired=currentCode(n);board.now+=30000;n.tick(STATE);assert(currentCode(n)!=expired);board.now+=10000;n.tick(STATE);connectPeer();
  write("2206-",std::string("P|")+expired+"|"+key2+"|"+client);drain(n);assert(n.pairing()&&read("2206-")=="ERR");drop();
  connectPeer();write("2206-",std::string("P|")+currentCode(n)+"|"+key2+"|"+client);drain(n);assert(!n.pairing());drop();
  connectPeer();write("2206-",authFrame(read("2206-"),key1));drain(n);assert(read("2206-")=="ERR");drop();
  connectPeer();write("2206-",authFrame(read("2206-"),key2));drain(n);assert(read("2206-").rfind("OK|",0)==0);write("2201-","off");drop();drain(n);
  // Yetkisiz baglanti eslestirme disinda 10 sn sonra kesilir; yetkili baglanti kalir.
  connectPeer();board.now+=9999;n.tick(STATE);assert(radio.linked);board.now+=1;n.tick(STATE);assert(!radio.linked);
  connectPeer();write("2206-",authFrame(read("2206-"),key2));drain(n);board.now+=60000;n.tick(STATE);assert(radio.linked);drop();
  // Wi-Fi bagliyken koparsa hemen degil, 60 sn kopuk kaldiktan sonra yeniden baslatilir.
  assert(n.join("test-network\nlong-secret")&&WiFi.sta);board.now+=3600000;n.tick(STATE);
  WiFi.sta=false;board.now+=59999;n.tick(STATE);assert(!WiFi.sta);board.now+=1;n.tick(STATE);assert(WiFi.sta);
  n.stopWifi();
  n.stopBLE();MinoNetwork reboot;reboot.begin();assert(radio.on);
  connectPeer();write("2206-",authFrame(read("2206-"),key2));drain(reboot);assert(read("2206-").rfind("OK|",0)==0);drop();
  assert(reboot.beginPair());board.now+=120000;reboot.tick(STATE);assert(!reboot.pairing()&&radio.on);
  reboot.resetNetwork();assert(!WiFi.sta);MinoNetwork reset;reset.begin();assert(!radio.on&&!board.flash.count("minonet/owner1"));
  assert(reset.beginPair());board.now+=120000;reset.tick(STATE);assert(!radio.on&&!reset.pairing());
  std::cout<<"GECTI eslestirme: fiziksel pencere, 30/120 sn, tasma, sifir, deneme siniri, BLE sifre, kalici anahtar, kimlik, replay, kod gecis payi, yetkisiz 10 sn kesme, Wi-Fi 60 sn, yeniden eslestirme, reset\n";
}

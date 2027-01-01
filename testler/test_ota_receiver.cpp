#define ARDUINO_ARCH_ESP32 1
#define MINO_ENABLE_BLE 1
#define MINO_OTA_PUBLIC_KEY "MOCK PUBLIC KEY - not a credential"
#include "../yazilim/MINO_C3/ota_receiver.h"
#include <cassert>
#include <cstdio>
#include <string>
using namespace MinoOTA;
static void w32(uint8_t* p,uint32_t v){for(int i=0;i<4;++i)p[i]=uint8_t(v>>(8*i));}
static std::vector<uint8_t> image(65536,0x42);
static std::vector<uint8_t> begin(uint32_t ver=MINO_FW_CODE+1,uint32_t hw=profile(),uint32_t len=65536){
 std::vector<uint8_t>b(54);b[0]=1;w32(b.data()+1,ver);w32(b.data()+5,hw);w32(b.data()+9,len);mbedtls_sha256(image.data(),image.size(),b.data()+13,0);b[45]=8;return b;
}
static char phase(OtaReceiver& r){char s[100];r.status(s,sizeof(s),true);std::string text=s;for(int i=0;i<4;i++)text=text.substr(text.find('|')+1);return text[0];}
static void packet(OtaReceiver& r,std::vector<uint8_t>b,uint32_t time=100){r.packet(b.data(),b.size(),time,true);}
static void writeAll(OtaReceiver& r,bool corrupt=false){for(uint32_t off=0;off<image.size();){size_t count=std::min<size_t>(239,image.size()-off);std::vector<uint8_t> b(5+count);b[0]=2;w32(b.data()+1,off);memcpy(b.data()+5,image.data()+off,count);if(corrupt&&off==0)b[5]^=1;packet(r,b,200+off/239);off+=count;}}
int main(){
 OtaReceiver r;assert(r.capacity()==0x1e0000);assert(phase(r)=='I');mockAvailable=false;assert(!r.capacity());mockAvailable=true;
 packet(r,begin(MINO_FW_CODE));assert(phase(r)=='E'&&!mockBegins);
 packet(r,begin(MINO_FW_CODE+1,profile()+1));assert(phase(r)=='E'&&!mockBegins);
 mockSig=false;packet(r,begin());assert(phase(r)=='E'&&!mockBegins);mockSig=true;
 packet(r,begin());assert(r.waiting()&&!mockBegins);r.tick(45101);assert(phase(r)=='E'&&!mockBegins);
 packet(r,begin());r.approve(101,false);assert(phase(r)=='E'&&!mockBegins);
 packet(r,begin());r.approve(101,true);assert(phase(r)=='R'&&mockBegins==1);packet(r,{2,1,0,0,0,42});assert(phase(r)=='E'&&mockAborts==1&&!mockCommits);
 packet(r,begin());r.approve(101,true);packet(r,{4});assert(phase(r)=='E'&&mockAborts==2);
 packet(r,begin());r.approve(101,true);r.disconnected();assert(phase(r)=='E'&&mockAborts==3);
 packet(r,begin());r.approve(101,true);writeAll(r,true);packet(r,{3},500);assert(phase(r)=='E'&&!mockCommits&&mockAborts==4);
 packet(r,begin());r.approve(101,true);writeAll(r);mockEnd=false;packet(r,{3},500);assert(phase(r)=='V');r.prepareCommit(true);r.tick(1151);assert(phase(r)=='E'&&!mockCommits);mockEnd=true;
 packet(r,begin());r.approve(101,true);writeAll(r);packet(r,{3},500);
 assert(phase(r)=='V'&&!mockCommits);
 r.tick(1151);assert(phase(r)=='V'&&!mockCommits); // digest alone is insufficient
 r.tick(20501);assert(phase(r)=='E'&&!mockCommits); // absent intent times out
 packet(r,begin());r.approve(101,true);writeAll(r);packet(r,{3},500);r.prepareCommit(false);
 assert(phase(r)=='E'&&!mockCommits); // storage failure cannot select the slot
 packet(r,begin());r.approve(101,true);writeAll(r);packet(r,{3},500);r.prepareCommit(true);
 mockSet=false;r.tick(1151);assert(phase(r)=='E'&&!mockCommits);mockSet=true;
 packet(r,begin());r.approve(101,true);writeAll(r);packet(r,{3},500);r.prepareCommit(true);
 r.tick(1151);assert(phase(r)=='C'&&mockCommits==1);r.tick(2952);assert(mockRestarts==1);
 OtaReceiver declined;packet(declined,begin());declined.decline();assert(declined.declined());packet(declined,begin());assert(declined.declined());
 TouchDecision d;d.reset(false,0);assert(d.tick(true,10)==TouchDecision::WAIT);assert(d.tick(true,50)==TouchDecision::WAIT);assert(d.awaitingSecond());assert(d.tick(false,100)==TouchDecision::WAIT);assert(d.tick(false,140)==TouchDecision::WAIT);assert(d.tick(true,2800)==TouchDecision::WAIT);assert(d.tick(true,2840)==TouchDecision::YES);
 d.reset(false,0);d.tick(true,1);d.tick(true,41);assert(d.tick(true,3000)==TouchDecision::WAIT);assert(d.tick(true,3001)==TouchDecision::NO);
 d.reset(true,0);assert(d.tick(true,4000)==TouchDecision::WAIT);d.tick(false,4001);d.tick(false,4041);d.tick(true,4100);d.tick(true,4140);assert(d.tick(false,7100)==TouchDecision::NO);
 d.reset(false,0xfffffff0u);d.tick(true,0xfffffff5u);d.tick(true,30);d.tick(false,100);d.tick(false,140);d.tick(true,1000);assert(d.tick(true,1040)==TouchDecision::YES);
 d.reset(false,0);d.tick(true,10);d.tick(true,50);d.tick(false,90);d.tick(false,130);assert(d.tick(true,3009)==TouchDecision::WAIT);assert(d.tick(true,3049)==TouchDecision::YES);
 d.reset(false,0);d.tick(true,10);d.tick(true,50);d.tick(false,90);d.tick(false,130);assert(d.tick(true,3011)==TouchDecision::NO);
 puts("GECTI OTA receiver: signed metadata gate (mock), profile/version/partition, physical approval, timeout, offset, cancel/disconnect, digest, image validation and durable boot-intent gate");
}

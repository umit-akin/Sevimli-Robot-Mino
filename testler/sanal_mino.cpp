// Sanal Mino: robotun GERCEK yazilimi (app.cpp ve butun basliklari), sahte kart, sahte Bluetooth ve sahte Wi-Fi uzerinde.
// Uygulamanin gercek JavaScript koduyla karsilikli denemek icin kullanilir. Donanimi (servo, ses, radyo menzili) kanitlamaz.
// Iki bicimde derlenir: satir satir komut alan bir program (testler) ve tarayicida calisan WebAssembly (uygulamadaki "Sanal Mino").
//
//   run MS          zamani ilerlet            -> N <t> <hex> (telefona varan bildirim), H <t> <id> <kod> <govde> (Wi-Fi yaniti)
//   conn MTU        telefon baglandi          drop        sinyal koptu          refuse N   sonraki N bildirim gonderilemez
//   write METIN     Bluetooth'tan komut (PIN|komut; %0A satir sonu)
//   read cfg|sta    ayar / durum oku          -> R <metin>
//   http ID YOL k=v&k=v                       wifi        erisim noktasini ac
//   press MS        kafaya basili tut         say LABEL [KAYMA]   kelimeyi mikrofona soyle       know LABEL   kelimeyi onceden ogret
//   serial METIN    USB seri komutu           now MS      saati ileri al (yalniz baslangicta)
//   truth           -> T alan=deger ... ekran=<2048 hex>
// These mock credentials do not exist in the physical firmware or Android networking.
static char simulationPin[7]{};
#define MINO_LOCAL_SIMULATOR 1
#define MINO_ENABLE_WIFI 1
#define MINO_CONTROL_PIN simulationPin
#define MINO_AP_PASSWORD "PUBLIC-MOCK-NETWORK"
#include "../yazilim/MINO_C3/app.cpp"
#include <string>
#include <map>
static_assert(MINO_ENABLE_BLE&&MINO_ENABLE_WIFI,"sanal Mino iki radyoyla derlenir");
namespace Sanal {
static std::string out;static bool ready=false;static uint32_t touchEnd=0,goal=0;static bool clockSet=false;static int nextHandle=0;
static double hz(int label){return 350*pow(1.17,label);}     // her "kelime" ayri bir ton
static void hex(const uint8_t* b,size_t n){static const char H[]="0123456789abcdef";for(size_t i=0;i<n;i++){out+=H[b[i]>>4];out+=H[b[i]&15];}}
static std::string decode(const std::string& s){std::string o;for(size_t i=0;i<s.size();i++){if(s[i]=='%'&&i+2<s.size()){o+=char(strtoul(s.substr(i+1,2).c_str(),nullptr,16));i+=2;}else o+=s[i]=='+'?' ':s[i];}return o;}
static std::string shown;                                    // son sorudan beri ekranda gorunen butun karelerin ozeti
static uint32_t digest(const Oled& o){uint32_t h=2166136261u;for(int p=0;p<8;p++)for(int x=0;x<128;x++){uint8_t b=0;for(int i=0;i<8;i++)b|=uint8_t(o.px[p*8+i][x]<<i);h=(h^b)*16777619u;}return h;}
static void boot(){if(ready)return;ready=true;
  unsigned p=100000u+((seedValue^0x9e3779b9u)%900000u);
  do{snprintf(simulationPin,sizeof(simulationPin),"%06u",p);p=p==999999u?100000u:p+1;}while(!Protocol::pinValid(simulationPin));
  board.onFrame=[]{shown+=","+std::to_string(digest(board.screen));if(shown.size()>4000)shown.erase(0,2000);};setup();}
static void drain(){
  radio.step(board.now);
  while(!radio.air.empty()){out+="N "+std::to_string(radio.air.front().first)+" ";const std::string& p=radio.air.front().second;hex(reinterpret_cast<const uint8_t*>(p.data()),p.size());out+="\n";radio.air.pop_front();}
  while(!webMock.out.empty()){const WebReply& r=webMock.out.front();std::string b=r.body;for(char& c:b)if(c=='\n')c='~';out+="H "+std::to_string(r.at)+" "+std::to_string(r.id)+" "+std::to_string(r.code)+" "+b+"\n";webMock.out.pop_front();}
}
static void run(uint32_t ms){
  boot();if(!clockSet){clockSet=true;goal=board.now;}
  goal+=ms;                                                   // bir tur 16-60 ms surer; tasan sure sonraki istekten duser, saat kaymaz
  while(int32_t(board.now-goal)<0){
    if(touchEnd&&int32_t(board.now-touchEnd)>=0){touchEnd=0;board.touch=LOW;}
    loop();drain();if(board.out.size()>60000)board.out.erase(0,30000);
  }
}
static void drop(){if(!radio.linked)return;radio.linked=false;radio.pending.clear();radio.interval=45;NimBLEConnInfo i{radio.handle,radio.paired};if(NimBLEDevice::server&&NimBLEDevice::server->cb)NimBLEDevice::server->cb->onDisconnect(NimBLEDevice::server,i,8);}
static void know(int l){                                      // ayni mikrofon yolu ve oznitelikler; yalniz bekleme yok
  for(int k=0;k<4;k++){double ph=0;for(int i=0;i<KWS::SAMPLES;i++){ph+=6.283185307*hz(l)*(1+(k-1.5)*.004)/16000;clip[i]=i<500||i>13300?int16_t(int(esp_random()%60)-30):int16_t(1500*sin(ph)+500*sin(ph*2.01)+int(esp_random()%60)-30);}
    features.extract(clip,fv);KWS::learn(proto[l],fv);}
  saveProto(l);
}
// Gercek degerler canli yayindan degil kaynagindan okunur: aci servoya giden darbeden, yuz ekrana cizilenden, gostergeler robotun kendi kaydindan.
static int halfDegrees(int pin,int us10,int trim,bool reverse){
  static std::map<int,int> last;const uint32_t d=board.duty[pin];
  if(d){const double us=d*20000.0/((1<<Config::PWM_BITS)-1);last[pin]=int(lround((us-Config::SERVO_CENTER_US-trim)*20.0/us10*(reverse?-1:1)));}   // darbe kesilince bas oldugu yerde kalir
  return last[pin];
}
static void truth(){
  Live::State s=live.now();char b[384];
  s.mood=visible;s.pan=int8_t(halfDegrees(Config::PAN,Config::PAN_US10_PER_DEG,Config::PAN_TRIM_US,Config::PAN_REVERSE));s.tilt=int8_t(halfDegrees(Config::TILT,Config::TILT_US10_PER_DEG,Config::TILT_TRIM_US,Config::TILT_REVERSE));
  s.food=pet.s.food;s.energy=pet.s.energy;s.bond=profile.bond;s.wins=pet.s.wins;s.level=brain.level;
  const int own=Live::F_SLEEP|Live::F_OFF|Live::F_MUTE|Live::F_STANDBY|Live::F_LINK;
  s.flags=uint8_t((s.flags&~own)|(sleeping?Live::F_SLEEP:0)|(off?Live::F_OFF:0)|(muted?Live::F_MUTE:0)|(standby?Live::F_STANDBY:0)|(phone.on()?Live::F_LINK:0));
  snprintf(b,sizeof(b),"T t=%u mood=%u pan=%d tilt=%d flags=%u activity=%u detail=%u label=%u food=%u bond=%u energy=%u game=%u wins=%u level=%u head=%u frames=%d sleeping=%d standby=%d off=%d linked=%d loud=%ld interval=%d refused=%d age=%u memories=%u peak=%u day=%u daily=%u kareler=",
    unsigned(board.now),s.mood,s.pan,s.tilt,s.flags,s.activity,s.detail,s.label,s.food,s.bond,s.energy,s.game,s.wins,s.level,live.eventSeq(),board.frames,sleeping,standby,off,phone.on(),board.loud,radio.interval,radio.refused,unsigned(brain.activeSeconds),unsigned(brain.memoryFlags),unsigned(brain.peakBond),unsigned(brain.dayOrdinal),unsigned(brain.dailySeconds));
  out+=b;out+=std::to_string(digest(board.screenOn?board.screen:Oled()))+shown+" bilgi=";hex(live.infoBytes(),Live::INFO_LEN);out+=" ekran=";shown.clear();
  if(!board.screenOn)out+=std::string(2048,'0');
  else {Adafruit_SH1106G d(0,0,nullptr,0);static_cast<Oled&>(d)=board.screen;hex(d.getBuffer(),1024);}
  out+="\n";
}
const std::string& command(const std::string& line){
  out.clear();const size_t sp=line.find(' ');const std::string c=line.substr(0,sp),a=sp==std::string::npos?"":line.substr(sp+1);
  if(c=="now"){if(!ready)board.now=uint32_t(strtoul(a.c_str(),nullptr,0));return out;}
  if(c=="seed"){seedValue=uint32_t(strtoul(a.c_str(),nullptr,0));return out;}
  boot();
  if(c=="demo-pin")out=std::string(simulationPin)+"\n"; // mock only; not a robot command
  else if(c=="run")run(uint32_t(atoi(a.c_str())));
  else if(c=="conn"){if(radio.on&&!radio.linked){radio.linked=true;radio.handle=uint16_t(nextHandle++%8);radio.mtu=max(23,atoi(a.c_str()));radio.interval=45;radio.due=board.now;out="ok\n";}else out="yok\n";}
#ifndef __EMSCRIPTEN__
  // Native QA fixture only; never compiled into the shipped simulator, radio or firmware.
  // Exercise the real lifecycle near boundaries without waiting six months.
  else if(c=="test-age"){
    unsigned long age=0,day=0,daily=0;char extra=0;
    const int n=sscanf(a.c_str(),"%lu %lu %lu %c",&age,&day,&daily,&extra);
    if((n!=1&&n!=3)||age>Learn::MAX_ACTIVE_SECONDS||daily>Learn::MAX_DAILY_SECONDS||daily>age||day>60000||(day&&day<20000)||(!day&&daily))out="yok\n";
    else{brain.activeSeconds=uint32_t(age);brain.level=uint8_t(Learn::stageOf(brain.activeSeconds));brain.dayOrdinal=uint32_t(day);brain.dailySeconds=uint16_t(daily);growth.reset();out="ok\n";}
  }
  else if(c=="test-milestones"){
    // Seed completed experiences only for a test of near-boundary transport.
    // No such command exists in embedded WASM, firmware, or radio protocol.
    brain.memoryFlags=63;brain.peakBond=75;brain.lessons=3;brain.confirmed=1;pet.s.rounds=1;
    for(int i=1;i<=5;i++)if(!proto[i].count)know(i);
    out="ok\n";
  }
#endif
  else if(c=="drop")drop();
  else if(c=="refuse")radio.refuse=atoi(a.c_str());
  else if(c=="write"){
    const std::string v=decode(a);NimBLECharacteristic* ch=NimBLEDevice::server?NimBLEDevice::server->find("2201-"):nullptr;
    if(!radio.linked||!ch||int(v.size())>radio.mtu-3)out="yok\n";
    else{ch->setValue(reinterpret_cast<const uint8_t*>(v.data()),v.size());NimBLEConnInfo i{radio.handle,radio.paired};ch->cb->onWrite(ch,i);out="ok\n";}
  }
  // Simulator-only voice model persistence. Never appears on the real BLE profile or Android robot write command.
  else if(c=="models"){hex(reinterpret_cast<const uint8_t*>(proto),sizeof(proto));out+="\n";}
  else if(c=="models-set"){
    if(a.size()!=sizeof(proto)*2){out="yok\n";return out;}
    KWS::Prototype candidate[KWS::CLASSES];uint8_t* raw=reinterpret_cast<uint8_t*>(candidate);
    auto digit=[](char v){return v>='0'&&v<='9'?v-'0':v>='a'&&v<='f'?v-'a'+10:-1;};
    for(size_t i=0;i<sizeof(candidate);i++){int hi=digit(a[2*i]),lo=digit(a[2*i+1]);if(hi<0||lo<0){out="yok\n";return out;}raw[i]=uint8_t((hi<<4)|lo);}
    for(auto& item:candidate)if(item.count>32){out="yok\n";return out;}
    memcpy(proto,candidate,sizeof(proto));out="ok\n";
  }
  else if(c=="profile"){char wire[SyncProfile::TEXT+1];if(SyncProfile::encode(profile,pet.s,brain,wire))out=std::string(wire)+"\n";}
  else if(c=="profile-set"){out=importPortable(a.c_str())?"ok\n":"yok\n";}
  else if(c=="read"){NimBLECharacteristic* ch=NimBLEDevice::server?NimBLEDevice::server->find(a=="profile"?"2205-":a=="cfg"?"2203-":"2202-"):nullptr;out=radio.linked&&ch?"R "+ch->value.v+"\n":"yok\n";}
  else if(c=="wifi"){network.startWifi(true);out=webMock.open?"ok\n":"yok\n";}
  else if(c=="http"){
    if(!webMock.open){out="yok\n";return out;}
    WebCall w{};w.method=HTTP_POST;const size_t p=a.find(' '),q=a.find(' ',p+1);w.id=atoi(a.c_str());w.path=a.substr(p+1,q==std::string::npos?q:q-p-1);
    std::string r=q==std::string::npos?"":a.substr(q+1);
    while(!r.empty()){const size_t e=r.find('&');const std::string kv=r.substr(0,e);const size_t m=kv.find('=');if(m!=std::string::npos)w.args[decode(kv.substr(0,m))]=decode(kv.substr(m+1));r=e==std::string::npos?"":r.substr(e+1);}
    webMock.in.push_back(w);out="ok\n";
  }
  else if(c=="press"){board.touch=HIGH;touchEnd=board.now+uint32_t(atoi(a.c_str()));if(!touchEnd)touchEnd=1;}
  else if(c=="say"){const int l=atoi(a.c_str());const size_t p=a.find(' ');board.heard=hz(l)*(p==std::string::npos?1:atof(a.c_str()+p));board.heardFrom=board.now;board.heardTo=board.now+800;}
  else if(c=="know")know(atoi(a.c_str()));
  else if(c=="serial"){board.in+=a+"\n";}
  else if(c=="log"){out=board.out;board.out.clear();}
  else if(c=="truth")truth();
  else out="bilinmeyen\n";
  return out;
}
}
extern "C" const char* mino_komut(const char* s){return Sanal::command(s).c_str();}
#ifndef __EMSCRIPTEN__
int main(){
  char line[20000];
  while(fgets(line,sizeof(line),stdin)){size_t n=strlen(line);while(n&&(line[n-1]=='\n'||line[n-1]=='\r'))line[--n]=0;fputs(mino_komut(line),stdout);fputs(".\n",stdout);fflush(stdout);}
}
#endif

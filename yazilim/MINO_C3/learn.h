#pragma once
// Ogrenme: ders ve sinav, "bunu mu dedin?" sorusu, dans zevki, gelisim seviyesi.
// Arduino'ya bagli degil, bilgisayarda test edilir. Ses ozelligi ve siniflandirici model.h icinde.
#include <stdint.h>
#include <string.h>
#include "model.h"
#include "dance.h"
namespace Learn {
constexpr uint8_t MIN_KNOWN=3;                               // Config::MIN_EXAMPLES ile ayni olmali (app.cpp denetler)
constexpr uint8_t SOFT=7;                                    // yumusak ogrenme: tek ornek prototipi en cok 1/8 oynatir
constexpr float ASK_SCORE=0.60f,ASK_MARGIN=0.02f,OUTLIER=0.35f;
inline const char* title(int label){                         // ekranda gorunen ad
  static const char* const T[KWS::CLASSES]={"FARKLI SES","MERHABA","KIRP","GÜLÜMSE","ÜZÜL","ŞAŞIR","UYU","UYAN","DANS","KALP","NASILSIN","AFERİN","DUR","ÖZEL 1","ÖZEL 2","HEY MİNO"};
  return label>=0&&label<KWS::CLASSES?T[label]:"";
}

// Gelisim yasi kelime sayisindan bagimsizdir. Toplam 2160 saat, gunluk en cok 6 saat, yalniz etkin iletisim.
constexpr uint32_t STAGE_SECONDS[8]={0,60*3600u,216*3600u,480*3600u,840*3600u,1200*3600u,1800*3600u,2160*3600u};
constexpr uint32_t MAX_ACTIVE_SECONDS=STAGE_SECONDS[7],MAX_DAILY_SECONDS=21600;
inline bool validDay(uint32_t d){return d>=20000&&d<=60000;}
inline uint8_t stageOf(uint32_t seconds){uint8_t stage=1;while(stage<8&&seconds>=STAGE_SECONDS[stage])stage++;return stage;}
inline uint8_t growthProgress(uint32_t seconds){return uint8_t(1+(seconds>=MAX_ACTIVE_SECONDS?100:seconds*100u/MAX_ACTIVE_SECONDS));}
enum Memory:uint8_t { M_TOUCH=1,M_FEED=2,M_GAME=4,M_DANCE=8,M_LESSON=16,M_QUESTION=32 };
// Veritabaninda eski 48 baytlik Brain kaydinin okunabilmesi icin degismez duzen.
struct LegacyBrain {
  uint16_t version=1;
  uint8_t like[Dance::COUNT];
  uint8_t ok[KWS::CLASSES]={},all[KWS::CLASSES]={};
  uint16_t lessons=0,confirmed=0;
  uint8_t level=1,askOn=1;
  LegacyBrain(){for(uint8_t& v:like)v=50;}
  bool valid()const{
    if(version!=1||level<1||level>4||askOn>1)return false;
    for(uint8_t v:like)if(v<10||v>100)return false;
    for(int i=0;i<KWS::CLASSES;i++)if(ok[i]>all[i]||all[i]>31)return false;
    return true;
  }
};
static_assert(sizeof(LegacyBrain)==48,"eski beyin kaydi");
struct Brain {
  uint16_t version=2;
  uint8_t like[Dance::COUNT];
  uint8_t ok[KWS::CLASSES]={},all[KWS::CLASSES]={};
  uint16_t lessons=0,confirmed=0;
  uint8_t level=1,askOn=1;
  uint32_t activeSeconds=0;
  uint8_t memoryFlags=0,peakBond=0;
  uint32_t dayOrdinal=0;
  uint16_t dailySeconds=0;
  Brain(){for(uint8_t& v:like)v=50;}
  bool valid()const{
    if(version!=2||activeSeconds>MAX_ACTIVE_SECONDS||level!=stageOf(activeSeconds)||askOn>1||memoryFlags>63||peakBond>100||dailySeconds>MAX_DAILY_SECONDS||
       (dayOrdinal&&!validDay(dayOrdinal))||(!dayOrdinal&&dailySeconds)||dailySeconds>activeSeconds)return false;
    for(uint8_t v:like)if(v<10||v>100)return false;
    for(int i=0;i<KWS::CLASSES;i++)if(ok[i]>all[i]||all[i]>31)return false;
    return true;
  }
  void migrate(const LegacyBrain& old){
    memcpy(like,old.like,sizeof(like));memcpy(ok,old.ok,sizeof(ok));memcpy(all,old.all,sizeof(all));
    lessons=old.lessons;confirmed=old.confirmed;askOn=old.askOn;
    activeSeconds=0;level=1;memoryFlags=0;peakBond=0;dayOrdinal=0;dailySeconds=0;version=2;
  }
  void quiz(int label,bool right){
    if(label<0||label>=KWS::CLASSES)return;
    if(all[label]>=30){all[label]/=2;ok[label]/=2;}          // eski sonuclar zamanla onemini yitirir
    all[label]++;if(right)ok[label]++;
  }
  int accuracy()const{int o=0,a=0;for(int i=0;i<KWS::CLASSES;i++){o+=ok[i];a+=all[i];}return a?o*100/a:0;}
  void feel(int dance,int delta){if(dance<0||dance>=Dance::COUNT)return;const int v=int(like[dance])+delta;like[dance]=uint8_t(v<10?10:v>100?100:v);}
  // Sevilen dans daha sik secilir; hicbiri tamamen kaybolmaz. Ayni dans art arda gelmez.
  int pick(uint32_t r,int last)const{
    uint32_t sum=0;for(int i=0;i<Dance::COUNT;i++)if(i!=last)sum+=uint32_t(like[i])*like[i];
    uint32_t x=r%sum;
    for(int i=0;i<Dance::COUNT;i++)if(i!=last){const uint32_t w=uint32_t(like[i])*like[i];if(x<w)return i;x-=w;}
    return 0;
  }
  int favourite()const{int b=0;for(int i=1;i<Dance::COUNT;i++)if(like[i]>like[b])b=i;return b;}
};
inline int known(const KWS::Prototype* p){int n=0;for(int i=1;i<KWS::CLASSES;i++)n+=p[i].count>=MIN_KNOWN;return n;}
// Kelimeler/sinavlar egitimi ilerletir, yasi atlatmaz.
inline int levelOf(const KWS::Prototype*,const Brain& b){return stageOf(b.activeSeconds);}
inline const char* levelName(int l){static const char* const N[]={"BEBEK","ÇOCUK","ERGEN","GENÇ","OLGUN","USTA","YAŞLI","ÖLÜMSÜZ ARKADAŞ"};return N[l<1?0:l>8?7:l-1];}
inline bool learns(uint8_t l){return l>=2;}
inline bool asks(uint8_t l){return l>=5;}
inline bool onlineAI(uint8_t l){return l>=6;}
inline bool milestoneReady(const Brain& b,int words,uint16_t games){
  switch(b.level){
    case 1:return (b.memoryFlags&(M_TOUCH|M_FEED))==(M_TOUCH|M_FEED);
    case 2:return (b.memoryFlags&M_LESSON)&&words>=3;
    case 3:return (b.memoryFlags&M_DANCE)&&games>0;
    case 4:return words>=5&&b.lessons>=2;
    case 5:return words>=5&&(b.lessons>=3||b.confirmed>0);
    case 6:return b.peakBond>=40;
    case 7:return b.peakBond>=60&&(b.memoryFlags&31)==31;
    default:return true;
  }
}
// 120 sn etkileşim penceresi. Yalnız gerçek zaman aralıkları; açılış, uzun zaman sıçraması,
// uyku, kapanış ve yeniden başlama süresi birikmez. Milis taşması uint32 ile güvenli.
class GrowthClock {
  uint32_t last=0,at=0,carry=0;
  bool initialized=false,engaged=false,awakeLast=false;
 public:
  static constexpr uint32_t WINDOW_MS=120000,MAX_STEP_MS=2000;
  void reset(){last=at=carry=0;initialized=engaged=awakeLast=false;}
  void pause(){engaged=false;awakeLast=false;}
  void interact(uint32_t now){
    if(!initialized){last=now;initialized=true;}
    // Idle sürenin son dilimi de etkileşim olarak yazılmasın.
    if(!engaged||now-at>=WINDOW_MS){last=now;awakeLast=false;}
    at=now;engaged=true;
  }
  bool tick(uint32_t now,bool awake,Brain& b,bool boundaryAllowed=true){
    if(!initialized){initialized=true;last=now;awakeLast=awake;return false;}
    const uint32_t elapsed=now-last;last=now;
    if(!awake){pause();return false;}
    if(!awakeLast){awakeLast=true;return false;}
    if(!engaged||!elapsed)return false;
    const uint32_t since=now-at;
    if(elapsed>MAX_STEP_MS){engaged=false;return false;}
    // Geçişten önceki pencerede kalan süreyi say, sonrasını sayma.
    const uint32_t validMs=since>WINDOW_MS?(since-WINDOW_MS>=elapsed?0:elapsed-(since-WINDOW_MS)):elapsed;
    if(since>=WINDOW_MS)engaged=false;
    if(!validMs||!validDay(b.dayOrdinal)||b.dailySeconds>=MAX_DAILY_SECONDS||b.activeSeconds>=MAX_ACTIVE_SECONDS)return false;
    carry+=validMs;uint32_t extra=carry/1000;carry%=1000;
    if(!extra)return false;
    if(extra>MAX_ACTIVE_SECONDS-b.activeSeconds)extra=MAX_ACTIVE_SECONDS-b.activeSeconds;
    if(extra>MAX_DAILY_SECONDS-b.dailySeconds)extra=MAX_DAILY_SECONDS-b.dailySeconds;
    if(!boundaryAllowed&&b.level<8){
      const uint32_t limit=STAGE_SECONDS[b.level]-1;
      if(b.activeSeconds>=limit)return false;
      if(extra>limit-b.activeSeconds)extra=limit-b.activeSeconds;
    }
    b.activeSeconds+=extra;b.dailySeconds=uint16_t(b.dailySeconds+extra);b.level=stageOf(b.activeSeconds);return true;
  }
};

// --- "Bunu mu dedin?" ---
// Tanima sinirinin hemen altinda kalan sesi sorar. Yalniz acik bir "evet" ogretir; susmak veya "hayir" ogretmez.
class Ask {
  uint32_t since=0,closedAt=0,gap=0;uint8_t perLabel[KWS::CLASSES]={};int8_t alt=-1;uint8_t ignored=0;
 public:
  static constexpr uint32_t WAIT_MS=6000,GUARD_MS=700,GAP_MS=45000,TIRED_MS=600000;
  static constexpr uint8_t PER_LABEL=5;                      // acilis basina, etiket basina
  int8_t label=-1;int8_t v[KWS::DIM]={};
  bool active()const{return label>=0;}
  bool allowed(int l)const{return l>KWS::UNKNOWN&&l<KWS::CLASSES&&perLabel[l]<PER_LABEL;}
  static bool near(const KWS::Match& m){return m.label<0&&m.best>KWS::UNKNOWN&&m.score>=ASK_SCORE&&m.margin>=ASK_MARGIN;}
  bool begin(uint32_t now,const KWS::Match& m,const int8_t* fv){
    if(active()||!near(m)||!allowed(m.best)||now-closedAt<gap)return false;
    label=int8_t(m.best);alt=m.score-m.margin>=ASK_SCORE&&allowed(m.runner)?int8_t(m.runner):int8_t(-1);
    memcpy(v,fv,KWS::DIM);since=now;return true;
  }
  bool ready(uint32_t now)const{return active()&&now-since>=GUARD_MS;}   // soru gorunur gorunmez gelen dokunma sayilmaz
  int bar(uint32_t now)const{const uint32_t t=now-since;return t>=WAIT_MS?0:100-int(t/60);}
  void close(uint32_t now,uint32_t wait=GAP_MS){label=alt=-1;closedAt=now;gap=wait;}
  int yes(uint32_t now){const int l=label;if(l>=0)perLabel[l]++;ignored=0;close(now);return l;}
  bool no(uint32_t now){ignored=0;if(alt>=0){label=alt;alt=-1;since=now;return true;}close(now);return false;}   // true: ikinci adayi soruyor
  bool tick(uint32_t now){                                   // true: cevapsiz kapandi
    if(!active()||now-since<WAIT_MS)return false;
    if(ignored<3)ignored++;
    close(now,ignored>=2?TIRED_MS:GAP_MS);return true;       // iki kez cevap yoksa 10 dk sormaz
  }
  void resetTimer(){gap=0;ignored=0;}
};

// --- Ders ve sinav ---
class Lesson {
 public:
  enum Phase:uint8_t{IDLE,INTRO,SAY,GOOD,AGAIN,QUIZ,RIGHT,WRONG,REPORT};
  enum Hint:uint8_t{NONE,LOUDER,SOFTER,DIFFERENT};
  struct Result{int learned=-1;bool save=false;Phase phase=IDLE;};   // save: bu kelimenin ornekleri bitti, flasa yaz
  static constexpr uint32_t SAY_MS=12000;
  static constexpr int WORDS=3,EXAMPLES=3,WARMUP=5,QUIZ_MAX=6;
  Phase phase=IDLE;Hint hint=NONE;
  uint8_t got=0,need=0,right=0,asked=0,quizN=0;
 private:
  struct Item{int8_t label;uint8_t need;};
  Item plan[WORDS+1]={};uint8_t planN=0,at=0,silent=0;int8_t quiz[QUIZ_MAX]={};
  bool retried=false,dirty=false;uint32_t since=0,rng=1;
  uint32_t rnd(uint32_t n){rng=rng*1664525u+1013904223u;return (rng>>9)%n;}
  void go(Phase p,uint32_t now){phase=p;since=now;}
  void prompt(uint32_t now){                                 // sirada ne varsa onu iste
    if(at<planN){got=0;need=plan[at].need;retried=false;go(SAY,now);}
    else if(asked<quizN)go(QUIZ,now);
    else go(REPORT,now);
  }
  void planQuiz(const KWS::Prototype* p){
    int8_t pool[KWS::CLASSES];int n=0;
    for(int i=1;i<KWS::CLASSES;i++){bool taught=false;for(int k=0;k<planN;k++)taught|=plan[k].label==i;if(p[i].count>=MIN_KNOWN||taught)pool[n++]=int8_t(i);}
    quizN=0;
    for(int round=0;round<2&&n;round++){                     // once bu derste ogretilenler, sonra eskilerden
      for(int i=n-1;i>0;i--){const int j=int(rnd(uint32_t(i+1)));const int8_t t=pool[i];pool[i]=pool[j];pool[j]=t;}
      int8_t late=-1;
      for(int pass=0;pass<2;pass++)for(int i=0;i<n&&quizN<QUIZ_MAX;i++){
        bool taught=false;for(int k=0;k<planN;k++)taught|=plan[k].label==pool[i];
        if(taught!=(pass==0))continue;
        if(n>1&&quizN&&quiz[quizN-1]==pool[i]){late=pool[i];continue;}   // ayni kelime art arda sorulmaz, tur sonuna kalir
        quiz[quizN++]=pool[i];
      }
      if(late>=0&&quizN<QUIZ_MAX&&quiz[quizN-1]!=late)quiz[quizN++]=late;
    }
  }
 public:
  bool active()const{return phase!=IDLE;}
  bool listening()const{return phase==SAY||phase==QUIZ;}
  int label()const{return phase==QUIZ||phase==RIGHT||phase==WRONG?(asked<quizN?quiz[asked]:-1):at<planN?plan[at].label:-1;}
  int bar(uint32_t now)const{const uint32_t t=now-since;return !listening()||t>=SAY_MS?0:100-int(t*100/SAY_MS);}
  int score()const{return asked?right*100/asked:0;}
  // En cok calisilmasi gereken kelimeler: once hic bilinmeyen, sonra sinavda karistirilan, sonra az ornekli.
  static int needOf(int l,const KWS::Prototype* p,const Brain& b){
    static const uint8_t ORDER[KWS::CLASSES]={0,1,4,5,11,12,6,7,3,8,9,10,2,14,15,13};   // merhaba, dur, dans ile baslar
    if(l==KWS::EXTRA1||l==KWS::EXTRA2){if(!p[l].count)return -1;}
    if(p[l].count<MIN_KNOWN)return 1000-ORDER[l]*10;
    return 600*(b.all[l]-b.ok[l]+1)/(b.all[l]+2)-(p[l].count>20?200:p[l].count*10);
  }
  // only: tek kelime calis (KWS etiketi); quizOnly: yalniz sinav. Sinav icin bilinen kelime yoksa derse doner.
  void start(uint32_t now,uint32_t seed,const KWS::Prototype* p,const Brain& b,int only=-1,bool quizOnly=false){
    planN=at=got=need=right=asked=quizN=silent=0;hint=NONE;retried=dirty=false;rng=seed|1;
    if(quizOnly&&(p[KWS::UNKNOWN].count<MIN_KNOWN||!known(p)))quizOnly=false;
    if(!quizOnly){
      if(only==KWS::UNKNOWN)plan[planN++]={KWS::UNKNOWN,WARMUP};
      else {
        if(p[KWS::UNKNOWN].count<WARMUP)plan[planN++]={KWS::UNKNOWN,uint8_t(WARMUP-p[KWS::UNKNOWN].count)};
        if(only>0&&only<KWS::CLASSES)plan[planN++]={int8_t(only),EXAMPLES};
        else for(int w=0;w<WORDS;w++){
          int best=-1,top=-1;
          for(int l=1;l<KWS::CLASSES;l++){bool used=false;for(int k=0;k<planN;k++)used|=plan[k].label==l;const int s=used?-1:needOf(l,p,b);if(s>top){top=s;best=l;}}
          if(best>0)plan[planN++]={int8_t(best),EXAMPLES};
        }
      }
    }
    if(only!=KWS::UNKNOWN)planQuiz(p);
    go(INTRO,now);
  }
  // Yeni ses ornegi. Prototipi yerinde gunceller; ne oldugunu dondurur.
  Result sample(uint32_t now,const int8_t* fv,KWS::Prototype* p,Brain& b,float minScore,float minMargin){
    Result r;silent=0;hint=NONE;
    if(phase==SAY){
      const int l=plan[at].label;
      if(l!=KWS::UNKNOWN&&got&&!retried&&KWS::cosine(p[l].v,fv)<OUTLIER){   // baska kelime veya gurultu: bir kez daha iste
        retried=true;hint=DIFFERENT;go(AGAIN,now);r.phase=phase;return r;
      }
      KWS::learn(p[l],fv);got++;retried=false;dirty=true;r.learned=l;
      if(got>=need){r.save=true;dirty=false;}
      go(GOOD,now);
    }else if(phase==QUIZ){
      const int l=quiz[asked];const KWS::Match m=KWS::predict(p,fv,minScore,minMargin,MIN_KNOWN);const bool ok=m.label==l;
      b.quiz(l,ok);right=uint8_t(right+ok);
      if(!ok){KWS::learn(p[l],fv,SOFT);r.learned=l;r.save=true;}            // dogru cevap belli: yanlisindan ogrenir
      go(ok?RIGHT:WRONG,now);
    }
    r.phase=phase;return r;
  }
  void reject(uint32_t now,Hint h){if(listening()){hint=h;since=now;}}      // cok kisik veya cok yuksek
  void undone(uint32_t now){if(phase==GOOD||phase==SAY){if(got)got--;go(SAY,now);}}   // son ornek geri alindi
  // Yarida kalan kelimenin etiketi (kaydedilmeli) veya -1
  int skip(uint32_t now){
    const int l=dirty?plan[at].label:-1;dirty=false;
    if(phase==INTRO)prompt(now);
    else if(phase==SAY||phase==GOOD||phase==AGAIN){at++;prompt(now);}
    else if(phase==QUIZ){for(int i=asked;i+1<quizN;i++)quiz[i]=quiz[i+1];quizN--;prompt(now);}
    else if(phase==REPORT)go(IDLE,now);
    return l;
  }
  int finish(uint32_t now){
    const int l=dirty&&at<planN?plan[at].label:-1;dirty=false;
    if(phase==RIGHT||phase==WRONG)asked++;                   // cevaplanan son soru da puana girer
    if(phase!=REPORT&&active())go(REPORT,now);
    return l;
  }
  void abort(){phase=IDLE;dirty=false;}
  // true: evre degisti. saveLabel >= 0 ise o kelime flasa yazilmali.
  bool tick(uint32_t now,int& saveLabel){
    saveLabel=-1;const uint32_t t=now-since;
    switch(phase){
      case INTRO:if(t>=1800){prompt(now);return true;}break;
      case GOOD:if(t>=900){if(got>=need){at++;prompt(now);}else go(SAY,now);return true;}break;
      case AGAIN:if(t>=1300){go(SAY,now);return true;}break;
      case RIGHT:case WRONG:if(t>=1300){asked++;prompt(now);return true;}break;
      case SAY:case QUIZ:if(t>=SAY_MS){if(++silent>=2)saveLabel=finish(now);else since=now;return true;}break;
      case REPORT:if(t>=3200){go(IDLE,now);return true;}break;
      default:break;
    }
    return false;
  }
};
}

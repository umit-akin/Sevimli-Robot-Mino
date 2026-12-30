#pragma once
// Self-contained 8-bit centroid classifier. No network or TensorFlow required.
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string.h>
namespace KWS {
constexpr int N=512, FRAMES=32, BANDS=16, DIM=FRAMES*BANDS, SAMPLES=N*FRAMES;
constexpr int CLASSES=16;
enum Label {UNKNOWN,HELLO,WINK,HAPPY,SAD,SURPRISE,SLEEP,WAKE,DANCE,HEART,STATUS,REWARD,STOP,EXTRA1,EXTRA2,HEY};
static const char* const names[CLASSES]={"unknown","merhaba","gozkirp","gulumse","uzul","sasir","uyu","uyan","dans","kalp","nasilsin","aferin","dur","ozel1","ozel2","hey"};
struct Prototype {
  uint8_t count;
  int8_t v[DIM];
};
struct Match {int label;float score, margin;int best=-1, runner=-1;};   // best/runner: esigi gecemeyen adaylar da gorunur
inline int find(const char* s) { for(int i=0;i<CLASSES;i++)if(!strcmp(s,names[i]))return i;return -1;}
class Features {
  float re[N],im[N],pw[2][N/2+1],window[N],cs[N/2],sn[N/2],bands[BANDS+2],logmel[DIM];
  bool ready=false;
  static float hz(float m){return 700.f*(powf(10.f,m/2595.f)-1.f);}
  void init(){
    if(ready)return;
    constexpr float pi=3.14159265358979323846f;
    for(int i=0;i<N;i++)window[i]=0.5f-0.5f*cosf(2*pi*i/(N-1));
    for(int i=0;i<N/2;i++){cs[i]=cosf(2*pi*i/N);sn[i]=-sinf(2*pi*i/N);}
    const float lo=2595.f*log10f(1+125.f/700),hi=2595.f*log10f(1+7600.f/700);
    for(int i=0;i<BANDS+2;i++)bands[i]=hz(lo+(hi-lo)*i/(BANDS+1))*N/16000.f;
    ready=true;
  }
  void fft(){
    for(unsigned i=1,j=0;i<N;i++){unsigned bit=N>>1;for(;j&bit;bit>>=1)j^=bit;j^=bit;if(i<j){float t=re[i];re[i]=re[j];re[j]=t;t=im[i];im[i]=im[j];im[j]=t;}}
    for(int len=2;len<=N;len*=2){
      const int half=len/2,step=N/len;
      for(int i=0;i<N;i+=len)for(int j=0;j<half;j++){
        int a=i+j,b=a+half,k=j*step;
        float tr=cs[k]*re[b]-sn[k]*im[b],ti=sn[k]*re[b]+cs[k]*im[b];
        re[b]=re[a]-tr;im[b]=im[a]-ti;re[a]+=tr;im[a]+=ti;
      }
    }
  }
 public:
  void extract(const int16_t* pcm,int8_t* out){
    init();
    float sum=0,ss=0;
    static_assert(FRAMES%2==0,"cift cerceve gerekli");
    // Iki gercek cerceve tek karmasik FFT'ye konur (biri re, biri im). C3'te FPU olmadigi icin
    // ozellik cikarma suresinin buyuk kismi FFT'dir; bu yontem FFT sayisini yariya indirir.
    for(int t=0;t<FRAMES;t++){
     if(t%2==0){
      for(int i=0;i<N;i++){const float w=window[i]/32768.f;re[i]=pcm[t*N+i]*w;im[i]=pcm[(t+1)*N+i]*w;}
      fft();
      for(int k=0;k<=N/2;k++){
        const int m=(N-k)%N;const float ar=re[k]+re[m],ai=im[k]-im[m],br=im[k]+im[m],bi=re[m]-re[k];
        pw[0][k]=(ar*ar+ai*ai)*.25f;pw[1][k]=(br*br+bi*bi)*.25f;
      }
     }
     const float* power=pw[t%2];
      for(int b=0;b<BANDS;b++){
        float en=0,weight=0,l=bands[b],c=bands[b+1],r=bands[b+2];
        for(int k=(int)ceilf(l);k<=r&&k<=N/2;k++){
          float w=k<c?(k-l)/(c-l):(r-k)/(r-c);
          if(w>0){en+=power[k]*w;weight+=w;}
        }
        float v=log1pf(en*100.f/(weight>0?weight:1));
        logmel[t*BANDS+b]=v;sum+=v;ss+=v*v;
      }
    }
    float mean=sum/DIM,sd=sqrtf(fmaxf(0.0025f,ss/DIM-mean*mean));
    for(int i=0;i<DIM;i++){
      float q=24.f*(logmel[i]-mean)/sd;
      out[i]=(int8_t)lroundf(fmaxf(-127.f,fminf(127.f,q)));
    }
  }
};
inline float cosine(const int8_t* a,const int8_t* b){
  int32_t ab=0,aa=0,bb=0;
  for(int i=0;i<DIM;i++){ab+=int(a[i])*b[i];aa+=int(a[i])*a[i];bb+=int(b[i])*b[i];}
  if(!aa||!bb)return -1;
  return ab/sqrtf(float(aa)*float(bb));
}
// soft: ornegin agirligini 1/(soft+1) ile sinirlar; emin olunmayan ornek prototipi az kaydirir.
inline void learn(Prototype& p,const int8_t* x,int soft=0){
  if(!p.count){memcpy(p.v,x,DIM);p.count=1;return;}
  int n=p.count<32?p.count:31;if(n<soft)n=soft;
  // Duz yuvarlama, ornek sayisi artinca kucuk farklari hep sifira yuvarliyor ve ogrenme duruyordu.
  // Kalan kismi olasilikla yukari yuvarlamak ortalamayi yansiz tutar.
  static uint32_t seed=0x4D494E4F;
  for(int i=0;i<DIM;i++){
    const int num=n*int(p.v[i])+int(x[i]),den=n+1;
    int q=num/den,r=num%den;if(r<0){r+=den;q--;}
    seed=seed*1664525u+1013904223u;
    p.v[i]=(int8_t)(q+(r>int((seed>>16)%uint32_t(den))?1:0));
  }
  if(p.count<32)p.count++;
}
inline Match predict(const Prototype* p,const int8_t* x,float minScore,float minMargin,uint8_t minCount){
  int best=-1,runner=-1;float hi=-2,second=-2;
  if(p[UNKNOWN].count<minCount)return {-1,-1,0};
  for(int i=0;i<CLASSES;i++)if(p[i].count>=minCount){
    float s=cosine(p[i].v,x);if(s>hi){second=hi;runner=best;hi=s;best=i;}else if(s>second){second=s;runner=i;}
  }
  float margin=hi-second;
  return {best>UNKNOWN&&hi>=minScore&&margin>=minMargin?best:-1,hi,margin,best,runner};
}
}

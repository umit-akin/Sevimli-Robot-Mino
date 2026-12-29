#include "../yazilim/MINO_C3/model.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#define CHECK(x) do{if(!(x)){std::printf("HATA %s:%d  %s\n",__FILE__,__LINE__,#x);std::exit(1);}}while(0)
static KWS::Features f;
static int16_t pcm[KWS::SAMPLES];
static int8_t v[KWS::DIM],w[KWS::DIM],z[KWS::DIM];
static KWS::Prototype p[KWS::CLASSES];
static void tone(double hz,double phase,int8_t* out){
  for(int i=0;i<KWS::SAMPLES;i++)pcm[i]=(int16_t)(12000*sin(6.28318530718*hz*i/16000.0+phase));
  f.extract(pcm,out);
}
// Bagimsiz basvuru: tek tek cerceve, dogrudan DFT, cift duyarlik. Hizlandirilmis FFT bununla karsilastirilir.
static void reference(const int16_t* x,int8_t* out){
  using namespace KWS;const double pi=3.14159265358979323846;
  auto hz=[](double m){return 700.*(pow(10.,m/2595.)-1.);};
  const double lo=2595*log10(1+125./700),hi=2595*log10(1+7600./700);double band[BANDS+2];
  for(int i=0;i<BANDS+2;i++)band[i]=hz(lo+(hi-lo)*i/(BANDS+1))*N/16000.;
  std::vector<double> c(N),s(N),lm(DIM);for(int i=0;i<N;i++){c[i]=cos(2*pi*i/N);s[i]=sin(2*pi*i/N);}
  double sum=0,ss=0;
  for(int t=0;t<FRAMES;t++){
    double pw[N/2+1],fr[N];for(int i=0;i<N;i++)fr[i]=x[t*N+i]/32768.*(0.5-0.5*cos(2*pi*i/(N-1)));
    for(int k=0;k<=N/2;k++){double a=0,b=0;for(int i=0;i<N;i++){a+=fr[i]*c[(i*k)%N];b-=fr[i]*s[(i*k)%N];}pw[k]=a*a+b*b;}
    for(int b=0;b<BANDS;b++){double en=0,wt=0,l=band[b],m=band[b+1],r=band[b+2];
      for(int k=(int)ceil(l);k<=r&&k<=N/2;k++){double q=k<m?(k-l)/(m-l):(r-k)/(r-m);if(q>0){en+=pw[k]*q;wt+=q;}}
      const double e=log1p(en*100/(wt>0?wt:1));lm[t*BANDS+b]=e;sum+=e;ss+=e*e;}
  }
  const double mean=sum/DIM,sd=sqrt(fmax(.0025,ss/DIM-mean*mean));
  for(int i=0;i<DIM;i++)out[i]=(int8_t)lround(fmax(-127.,fmin(127.,24*(lm[i]-mean)/sd)));
}
int main(){
  tone(450,0,v);tone(4800,0,w);tone(450,1,z);
  for(int i=0;i<5;i++){KWS::learn(p[0],w);KWS::learn(p[1],v);}
  CHECK(KWS::predict(p,z,.72f,.055f,3).label==1);
  CHECK(KWS::predict(p,w,.72f,.055f,3).label==-1);
  CHECK(KWS::cosine(v,v)>.999);
  for(int i=0;i<50;i++)KWS::learn(p[1],v);
  CHECK(p[1].count==32&&!memcmp(p[1].v,v,KWS::DIM));           // ayni ornek prototipi kaydirmaz
  memset(p,0,sizeof(p));CHECK(KWS::predict(p,z,.72f,.055f,3).label==-1);

  // Gurultu + degisen tonla cift-cerceve FFT, bagimsiz DFT'ye esit mi?
  uint32_t seed=1;int worst=0,diff=0;
  for(int trial=0;trial<6;trial++){
    for(int i=0;i<KWS::SAMPLES;i++){seed=seed*1664525u+1013904223u;
      const double env=(i/512)%3==0?.02:1.;                    // sessiz ve gur cerceveler yan yana
      pcm[i]=(int16_t)(env*(6000*sin(i*(.05+.02*trial)+3*sin(i*.0007))+int(seed>>18)-8192));}
    f.extract(pcm,v);reference(pcm,w);
    for(int i=0;i<KWS::DIM;i++){const int d=abs(v[i]-w[i]);worst=d>worst?d:worst;diff+=d>0;}
  }
  CHECK(worst<=1&&diff<30);

  // Ogrenmenin donmamasi: kucuk ama surekli bir fark zamanla prototipe gecmeli.
  KWS::Prototype q{};int8_t a[KWS::DIM],b[KWS::DIM];
  for(int i=0;i<KWS::DIM;i++){a[i]=int8_t(i%40-20);b[i]=int8_t(a[i]+10);}
  for(int i=0;i<32;i++)KWS::learn(q,a);
  double oldv=a[0];for(int i=0;i<300;i++)oldv=lroundf((31*float(oldv)+b[0])/32.f);   // eski yontem
  for(int i=0;i<300;i++)KWS::learn(q,b);
  double err=0;for(int i=0;i<KWS::DIM;i++)err+=fabs(double(q.v[i])-b[i])/KWS::DIM;
  CHECK(oldv==a[0]);                                            // eski yontem gercekten takiliyordu
  CHECK(err<1.0);
  std::printf("GECTI model: FFT basvuruyla ayni (en buyuk fark %d, %d/3072), red/kabul, ogrenme donmuyor (ort. hata %.2f)\n",worst,diff,err);
}

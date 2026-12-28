#include "../MINO_C3/model.h"
#include <cassert>
#include <cstdio>
static KWS::Features f;
static int16_t pcm[KWS::SAMPLES];
static int8_t v[KWS::DIM],w[KWS::DIM],z[KWS::DIM];
static KWS::Prototype p[KWS::CLASSES];
void tone(double hz,int phase,int8_t* out) {
  for(int i=0;i<KWS::SAMPLES;i++)pcm[i]=(int16_t)(12000*sin(6.28318530718*hz*i/16000.0+phase));
  f.extract(pcm,out);
}
int main(){
  tone(450,0,v);tone(4800,0,w);tone(450,1,z);
  for(int i=0;i<5;i++){KWS::learn(p[0],w);KWS::learn(p[1],v);}
  assert(KWS::predict(p,z,.72,.055,3).label==1);
  assert(KWS::predict(p,w,.72,.055,3).label==-1);
  assert(KWS::cosine(v,v)>.999);
  for(int i=0;i<50;i++)KWS::learn(p[1],v);
  assert(p[1].count==32);
  memset(p,0,sizeof(p));
  assert(KWS::predict(p,z,.72,.055,3).label==-1);
  printf("PASS: FFT/DSP, prototype updates, known/unknown rejection, count cap, empty model. Synthetic tones only.\n");
}

// Host utility: exactly the same C++ feature extractor as the device.
#include "../yazilim/MINO_C3/model.h"
#include <cstdio>
static KWS::Features features;
static int16_t pcm[KWS::SAMPLES];
int main(int argc,char** argv){
  if(argc!=2){fprintf(stderr,"Usage: feature_cli input.pcm\n");return 2;}
  FILE* f=fopen(argv[1],"rb");if(!f){perror("input");return 1;}
  size_t n=fread(pcm,sizeof(int16_t),KWS::SAMPLES,f);fclose(f);
  if(n!=KWS::SAMPLES){fprintf(stderr,"Expected %d PCM samples\n",KWS::SAMPLES);return 1;}
  int8_t v[KWS::DIM];features.extract(pcm,v);
  for(int i=0;i<KWS::DIM;i++)printf("%d%c",(int)v[i],i+1==KWS::DIM?'\n':' ');
}
